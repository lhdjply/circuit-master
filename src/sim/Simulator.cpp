#include "sim/Simulator.h"
#include "sim/Fourier.h"
#include "sim/SimulatorCore.h"

#include "core/Language.h"
#include "core/Units.h"

#include <QElapsedTimer>
#include <QHash>
#include <QStringList>
#include <QVector>

#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>

namespace csm
{

QString fftWindowName(FftWindow window)
{
  switch(window) {
    case FftWindow::Rectangular:
      return CSM_TR("Rectangular");
    case FftWindow::Hann:
      return CSM_TR("Hann");
    case FftWindow::Hamming:
      return CSM_TR("Hamming");
    case FftWindow::Blackman:
      return CSM_TR("Blackman");
  }
  return QString();
}

SimulationResult Simulator::run(const Circuit & circuit, const SimulationOptions & options)
{
  QElapsedTimer timer;
  timer.start();

  SimulationResult result;
  result.kind = options.kind;

  const Netlist net = circuit.buildNetlist();
  result.log = net.warnings;
  if(!net.valid) {
    result.error = net.error;
    return result;
  }
  if(net.nodeCount == 0) {
    result.error = CSM_TR("The circuit has no solvable nodes. Place parts and wire them together.");
    return result;
  }

  const Problem p = buildProblem(circuit, net);
  DiodeModel dm;
  dm.vt = kBoltzmann * (273.15 + 27.0) / kElectron;

  for(int i = 1; i <= net.nodeCount; ++i)
    result.nodeLabels << nodeLabel(circuit, net, i);

  result.log << CSM_TR("Nodes %1, branch unknowns %2, components %3")
             .arg(net.nodeCount)
             .arg(p.nBranches)
             .arg(p.elements.size());

  ElementState st;
  std::vector<double> x(size_t(p.nNodes + p.nBranches), 0.0);
  QString error;

  // 统一先求直流工作点，作为瞬态初值与交流线性化点
  if(!newtonSolve(p, st, false, 0.0, 0.0, x, dm, &error)) {
    result.error = CSM_TR("DC operating point failed: ") + error;
    return result;
  }

  if(options.kind == AnalysisKind::OperatingPoint) {
    result.ok = true;
    QHash<int, double> worst;
    QHash<int, double> worstOver;
    trackCapStresses(p, x, worst, worstOver);
    for(auto it = worst.constBegin(); it != worst.constEnd(); ++it) {
      if(it.value() < kCapReverseLimit)
        result.blownCapacitors.insert(it.key(), it.value());
    }
    result.overvoltedCapacitors = overvoltedCaps(p, worstOver);

    QVector<double> currents;
    sample(p, x, st, false, 0.0, 0.0, dm, currents);
    int idx = p.nNodes;
    for(const Component * cp : p.elements) {
      const int count = currentSlotCount(p, *cp);
      for(int slot = 0; slot < count; ++slot) {
        if(idx + slot < currents.size())
          result.elementCurrents.insert(currentSignalName(*cp, slot),
                                        currents.at(idx + slot));
      }
      idx += count;
    }
    result.report = buildReport(circuit, p, net, x, st, dm, 0.0);
    result.elapsedMs = double(timer.nsecsElapsed()) / 1e6;
    return result;
  }

  // 用工作点初始化动态元件状态（电容电压、电感电流）
  updateState(p, st, x);

  const bool fourier = options.kind == AnalysisKind::Fourier;
  if(options.kind == AnalysisKind::Transient || fourier) {
    double tStop = options.tStop > 0.0 ? options.tStop : 0.01;
    double h = options.tStep > 0.0 ? options.tStep : tStop / 1000.0;
    // 只提示、不擅自改步长：改步长会改变结果（老工程与测试都按给定步长算）
    const double suggested = circuit.suggestedMaxStep();
    if(suggested > 0.0 && h > suggested) {
      result.log << CSM_TR("Tip: the max step %1 is coarser than the switching dynamics (suggest ≤ %2), "
                           "the waveforms will be distorted and the output may not resolve.")
                 .arg(formatEng(h, QStringLiteral("s"), 3),
                      formatEng(suggested, QStringLiteral("s"), 3));
    }

    double steps = std::ceil(tStop / h);
    if(steps > kMaxPoints) {
      h = tStop / kMaxPoints;
      steps = kMaxPoints;
      result.log << CSM_TR("Too many steps; adjusted to %1 steps (step %2).")
                 .arg(kMaxPoints)
                 .arg(formatEng(h, QStringLiteral("s"), 3));
      if(suggested > 0.0 && h > suggested) {
        result.log << CSM_TR("Note: limited by the point cap, the step is still coarser than the "
                             "circuit dynamics, so switching waveforms will be distorted. "
                             "Consider a stop time below %1.")
                   .arg(formatEng(suggested * kMaxPoints, QStringLiteral("s"), 2));
      }
    }
    const int stepCount = std::max(1, int(steps));

    result.waves = makeSignals(p);
    for(Signal & s : result.waves)
      s.x.reserve(stepCount + 1), s.y.reserve(stepCount + 1);

    QVector<double> values;
    sample(p, x, st, false, h, 0.0, dm, values);

    QHash<int, double> worstReverse;
    QHash<int, double> worstOvervoltage;

    auto appendPoint = [&](double time) {
      for(int i = 0; i < result.waves.size(); ++i) {
        result.waves[i].x.append(time);
        result.waves[i].y.append(values.at(i));
      }
    };
    appendPoint(0.0);

    for(int k = 1; k <= stepCount; ++k) {
      const double t = h * k;
      if(!newtonSolve(p, st, true, h, t, x, dm, &error)) {
        result.error = CSM_TR("Transient failed at t = %1: %2")
                       .arg(formatEng(t, QStringLiteral("s"), 4), error);
        result.waves.clear();
        return result;
      }
      // 有运放这一步走得太快就按恒压源重解一次（压摆率限制）
      if(applySlewLimit(p, st, x, true, h)
         && !newtonSolve(p, st, true, h, t, x, dm, &error)) {
        result.error = CSM_TR("Transient failed at t = %1: %2")
                       .arg(formatEng(t, QStringLiteral("s"), 4), error);
        result.waves.clear();
        return result;
      }
      updateAcMeters(p, st, x, h);
      sample(p, x, st, true, h, t, dm, values);
      appendPoint(t);
      updateState(p, st, x, true, h);
      trackCapStresses(p, x, worstReverse, worstOvervoltage);
    }

    // 反向电压超过耐压的极性电容：记录下来，界面据此放爆炸特效
    for(auto it = worstReverse.constBegin(); it != worstReverse.constEnd(); ++it) {
      if(it.value() < kCapReverseLimit)
        result.blownCapacitors.insert(it.key(), it.value());
    }
    // 端电压超过额定电压的电容同样击穿
    result.overvoltedCapacitors = overvoltedCaps(p, worstOvervoltage);

    result.ok = true;
    // 交流万用表要攒满一个整周期才有读数：停止时间比一个周期还短时
    // 读数会一直显示横杠，这里明确告诉用户该把停止时间放长到多少
    for(const Component & comp : circuit.components) {
      if(comp.type != ComponentType::Multimeter || !isAcMeterMode(comp.enumRef<MultimeterMode>("multimeterMode")))
        continue;
      const double freq = comp.acMeterFrequency();
      const double period = 1.0 / freq;
      if(tStop < period) {
        result.log << CSM_TR("Tip: %1 is an AC range and needs one full period (%2 Hz → %3) "
                             "before it reads; the current stop time %4 is too short, "
                             "readings will show dashes.")
                   .arg(comp.text("refdes"))
                   .arg(freq, 0, 'g', 4)
                   .arg(formatEng(period, QStringLiteral("s"), 3),
                        formatEng(tStop, QStringLiteral("s"), 3));
      }
    }

    if(fourier) {
      const int sampleCount = stepCount + 1;
      const int segments = fourierSegmentCount(sampleCount, options.fftSegments);
      const int segmentLength = sampleCount / segments;
      result.waves = fourierSpectrum(result.waves, h, options.fftWindow, segments);
      if(result.waves.isEmpty()) {
        result.ok = false;
        result.error = CSM_TR("Fourier analysis produced no spectrum; check the stop time and step.");
        return result;
      }
      const double resolution = 1.0 / (double(segmentLength) * h);
      result.log << CSM_TR("Fourier analysis done: %1 samples, %2 segment(s), step %3, resolution %4 (%5 window, DC removed)")
                 .arg(sampleCount)
                 .arg(segments)
                 .arg(formatEng(h, QStringLiteral("s"), 3))
                 .arg(formatEng(resolution, QStringLiteral("Hz"), 3))
                 .arg(fftWindowName(options.fftWindow));
    }
    else {
      result.log << CSM_TR("Transient analysis done: %1 steps, step %2, ended at %3")
                 .arg(stepCount)
                 .arg(formatEng(h, QStringLiteral("s"), 3),
                      formatEng(tStop, QStringLiteral("s"), 3));
    }
    result.elapsedMs = double(timer.nsecsElapsed()) / 1e6;
    return result;
  }

  // ------------------------------------------------------------ 交流扫频
  double fStart = options.fStart > 0.0 ? options.fStart : 10.0;
  double fStop = options.fStop > fStart ? options.fStop : fStart * 100.0;
  const int points = std::max(2, options.acPoints);

  result.waves.reserve(p.nNodes);
  for(int i = 1; i <= p.nNodes; ++i) {
    Signal s;
    s.name = QStringLiteral("V(%1)").arg(i);
    s.unit = QStringLiteral("dB");
    s.x.reserve(points);
    s.y.reserve(points);
    result.waves.append(s);
  }

  // 电流测试点：交流下输出支路电流幅值（dB）
  QVector<int> currentProbeBranches;
  for(const Component & comp : circuit.components) {
    if(comp.type != ComponentType::CurrentProbe)
      continue;
    const int br = p.branchOf.value(comp.id, -1);
    if(br < 0)
      continue;
    Signal s;
    s.name = QStringLiteral("I(%1)").arg(comp.text("refdes"));
    s.unit = QStringLiteral("dB");
    s.x.reserve(points);
    s.y.reserve(points);
    result.waves.append(s);
    currentProbeBranches.append(br);
  }

  // 万用表：与 makeSignals 末尾的顺序一致，信号排在电流测试点之后
  QVector<int> meterBranches;
  QVector<const Component *> meterComps;
  int acMeterBase = -1;
  for(const Component & comp : circuit.components) {
    if(comp.type != ComponentType::Multimeter)
      continue;
    Signal s;
    s.name = comp.text("refdes");
    s.unit = QStringLiteral("dB");
    s.x.reserve(points);
    s.y.reserve(points);
    if(acMeterBase < 0)
      acMeterBase = result.waves.size();
    result.waves.append(s);
    meterComps.append(&comp);
    meterBranches.append(p.branchOf.value(comp.id, -1));
  }

  const int n = p.nNodes + p.nBranches;
  Matrix<Cx> a(n);
  std::vector<Cx> b(size_t(n), Cx(0.0, 0.0));
  std::vector<Cx> xc;

  for(int i = 0; i < points; ++i) {
    const double ratio = points > 1 ? double(i) / double(points - 1) : 0.0;
    const double f = fStart * std::pow(fStop / fStart, ratio);
    const double omega = 2.0 * kPi * f;

    a.zero();
    std::fill(b.begin(), b.end(), Cx(0.0, 0.0));
    assembleAc(p, st, omega, a, b, dm);
    if(!a.solve(b, xc, &error)) {
      result.error = CSM_TR("AC analysis failed at %1: %2")
                     .arg(formatEng(f, QStringLiteral("Hz"), 4), error);
      result.waves.clear();
      return result;
    }

    for(int node = 1; node <= p.nNodes; ++node) {
      const double mag = std::abs(xc[size_t(node - 1)]);
      const double db = 20.0 * std::log10(std::max(mag, 1e-30));
      result.waves[node - 1].x.append(f);
      result.waves[node - 1].y.append(db);
    }

    for(int k = 0; k < currentProbeBranches.size(); ++k) {
      const double mag = std::abs(xc[size_t(p.nNodes + currentProbeBranches.at(k))]);
      const double db = 20.0 * std::log10(std::max(mag, 1e-30));
      result.waves[p.nNodes + k].x.append(f);
      result.waves[p.nNodes + k].y.append(db);
    }

    // 万用表：电压/电阻档输出跨端电压幅值（电阻档即 20·log10|Z|），
    // 电流档输出支路电流幅值
    for(int k = 0; k < meterBranches.size(); ++k) {
      const Component & comp = *meterComps.at(k);
      double mag = 0.0;
      if(comp.enumRef<MultimeterMode>("multimeterMode") == MultimeterMode::Current) {
        const int br = meterBranches.at(k);
        mag = br >= 0 ? std::abs(xc[size_t(p.nNodes + br)]) : 0.0;
      }
      else {
        const int na = p.nodeOf(comp.id, 0);
        const int nb = p.nodeOf(comp.id, 1);
        const Cx va = na > 0 ? xc[size_t(na - 1)] : Cx(0.0, 0.0);
        const Cx vb = nb > 0 ? xc[size_t(nb - 1)] : Cx(0.0, 0.0);
        mag = std::abs(va - vb);
      }
      const double db = 20.0 * std::log10(std::max(mag, 1e-30));
      result.waves[acMeterBase + k].x.append(f);
      result.waves[acMeterBase + k].y.append(db);
    }
  }

  result.ok = true;
  result.log << CSM_TR("AC analysis done: %1 points (%2 ~ %3)")
             .arg(points)
             .arg(formatEng(fStart, QStringLiteral("Hz"), 3),
                  formatEng(fStop, QStringLiteral("Hz"), 3));
  result.elapsedMs = double(timer.nsecsElapsed()) / 1e6;
  return result;
}

} // namespace csm
