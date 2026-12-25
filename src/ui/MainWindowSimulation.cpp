#include "ui/MainWindow.h"

#include "core/Circuit.h"
#include "core/Language.h"
#include "core/Netlist.h"
#include "core/Units.h"
#include "ui/ComponentItem.h"
#include "ui/SchematicScene.h"
#include "ui/WaveformWindow.h"

#include <QHash>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVector>

#include <algorithm>
#include <cmath>

namespace csm
{

void MainWindow::applyProbeReadouts(const SimulationResult & result)
{
  if(!m_scene)
    return;

  // 只有瞬态分析的波形是「电压随时间」，才能算峰峰值 / 有效值 / 频率。
  // 交流扫频的纵轴是 dB 增益，工作点分析没有时间序列 —— 这两种情况不显示面板，
  // 否则算出来是些看着像电压的假数字。
  if(result.kind != AnalysisKind::Transient) {
    // 交流扫频的纵轴是 dB、工作点没有时间序列：显示横杠，但框要留着
    for(ComponentItem * item : m_scene->componentItems()) {
      if(item->component().type == ComponentType::MeasureProbe)
        item->setProbeReadout(ComponentItem::placeholderProbeReadout());
    }
    return;
  }

  // 探针显示的是「这个节点上的电压」的统计量；节点号要从网表里查
  const Circuit circuit = m_scene->toCircuit();
  const Netlist net = circuit.buildNetlist();

  // 探针贴在哪根线、读哪个元件的电流，由场景算好（见 updateProbeAttachments）
  for(ComponentItem * item : m_scene->componentItems()) {
    if(item->component().type != ComponentType::MeasureProbe)
      continue;
    const int node = net.nodeOf(item->component().id, 0);
    const Signal * voltage = node > 0
                             ? result.signal(QStringLiteral("V(%1)").arg(node))
                             : nullptr;
    if(!voltage || voltage->y.isEmpty()) {
      item->setProbeReadout(ComponentItem::placeholderProbeReadout());
      continue;
    }


    const QVector<double> & y = voltage->y;
    double lo = y.first();
    double hi = y.first();
    double sum = 0.0;
    double sumSquares = 0.0;
    for(double v : y) {
      lo = std::min(lo, v);
      hi = std::max(hi, v);
      sum += v;
      sumSquares += v * v;
    }
    const double dc = sum / y.size();
    const double rms = std::sqrt(sumSquares / y.size());

    // 频率：用自相关找周期，而不是数过零点 —— 整流后的波形、占空比不为 50%
    // 的方波，过零间隔是交替不等的，数出来会是错的。自相关在周期性波形上
    // 会在一个整周期处出现明显峰值；RC 充放电这类非周期波形没有峰，就不显示。
    double frequency = 0.0;
    if(y.size() >= 32 && voltage->x.size() == y.size()) {
      QVector<double> centered(y.size());
      for(int i = 0; i < y.size(); ++i)
        centered[i] = y.at(i) - dc;

      const int maxLag = y.size() / 2;
      QVector<double> correlation(maxLag, 0.0);
      double energy = 0.0;
      for(double v : centered)
        energy += v * v;
      if(energy > 1e-18) {
        for(int lag = 2; lag < maxLag; ++lag) {
          double sum = 0.0;
          for(int i = 0; i + lag < centered.size(); ++i)
            sum += centered.at(i) * centered.at(i + lag);
          correlation[lag] = sum / energy;
        }
        // 先找一个「明显的谷」：自相关必须先掉到 0.2 以下，再回升到 0.5 以上，
        // 才算真的在振荡。RC 充电这类波形自相关一直很高、不掉下去，
        // 若只看「第一个极大值」会挑到一个很短的滞后，算出几十 kHz 的假频率。
        int trough = -1;
        for(int lag = 2; lag < maxLag; ++lag) {
          if(correlation.at(lag) < 0.2) {
            trough = lag;
            break;
          }
        }
        if(trough > 0) {
          for(int lag = trough + 1; lag + 1 < maxLag; ++lag) {
            if(correlation.at(lag) > 0.5
               && correlation.at(lag) >= correlation.at(lag - 1)
               && correlation.at(lag) >= correlation.at(lag + 1)) {
              const double period = (voltage->x.last() - voltage->x.first())
                                    * lag / double(y.size() - 1);
              if(period > 0.0)
                frequency = 1.0 / period;
              break;
            }
          }
        }
      }
    }

    // formatEng 自己会带工程前缀与单位（"3.42 V"、"600 mV"），不要再拼一个 V
    auto volts = [](double value) {
      return formatEng(value, QStringLiteral("V"), 3);
    };

    QStringList lines;
    lines << CSM_TR("Probe V(pp): %1").arg(volts(hi - lo));
    lines << CSM_TR("Probe V(rms): %1").arg(volts(rms));
    lines << CSM_TR("Probe V(dc): %1").arg(volts(dc));
    // 频率：只在估得出周期时才显示
    if(frequency > 0.0)
      lines << CSM_TR("Probe f: %1").arg(formatEng(frequency, QStringLiteral("Hz"), 3));

    // 电流：把探针处「切开」后这一侧注入的元件电流加起来 ——
    // 一根导线上如果有 T 型分支，分支前后的电流是不同的，单个元件代表不了。
    // 权重由场景算好（probeCurrentWeights），这里只做加权求和。
    QStringList tags;
    QVector<const Signal *> currentWaves;
    QVector<double> currentWeights;
    for(const auto & entry : item->probeCurrentWeights()) {
      QString refdes;
      for(ComponentItem * other : m_scene->componentItems()) {
        if(other->component().id == entry.first) {
          refdes = other->component().refdes;
          break;
        }
      }
      if(refdes.isEmpty())
        continue;
      const Signal * wave = result.signal(QStringLiteral("I(%1)").arg(refdes));
      if(!wave || wave->y.isEmpty())
        continue;
      currentWaves.append(wave);
      currentWeights.append(entry.second);
      tags << refdes;
    }

    if(currentWaves.isEmpty()) {
      const QString dash = QStringLiteral("--");
      lines << CSM_TR("Probe I(pp): %1").arg(dash);
      lines << CSM_TR("Probe I(rms): %1").arg(dash);
      lines << CSM_TR("Probe I(dc): %1").arg(dash);
    }
    else {
      // 逐点加权求和后再统计：峰峰值/有效值对和不能分开算
      const int count = currentWaves.first()->y.size();
      QVector<double> sum(count, 0.0);
      for(int w = 0; w < currentWaves.size(); ++w) {
        const QVector<double> & y = currentWaves.at(w)->y;
        const int n = std::min(count, int(y.size()));
        for(int i = 0; i < n; ++i)
          sum[i] += currentWeights.at(w) * y.at(i);
      }
      double iLo = sum.first();
      double iHi = sum.first();
      double iSum = 0.0;
      double iSquares = 0.0;
      for(double i : sum) {
        iLo = std::min(iLo, i);
        iHi = std::max(iHi, i);
        iSum += i;
        iSquares += i * i;
      }
      auto amps = [](double value) {
        return formatEng(value, QStringLiteral("A"), 3);
      };
      // 只有一个元件贡献时才标出来源：多个元件合成时标一个反而误导
      const QString tag = (tags.size() == 1) ? QStringLiteral(" [%1]").arg(tags.first())
                          : QString();
      lines << CSM_TR("Probe I(pp): %1").arg(amps(iHi - iLo)) + tag;
      lines << CSM_TR("Probe I(rms): %1")
            .arg(amps(std::sqrt(iSquares / sum.size()))) + tag;
      lines << CSM_TR("Probe I(dc): %1").arg(amps(iSum / sum.size())) + tag;
    }

    item->setProbeReadout(lines);
  }
}

void MainWindow::resetLiveProbeStats()
{
  m_probeStats.clear();
}

void MainWindow::refreshLiveProbes()
{
  if(!m_scene || !m_waveLive || !m_waveLive->isLive())
    return;

  // 滑动窗口的样本数：约 120 拍（33 ms 一拍 ≈ 4 秒）。
  // 不用「从开始累计」——那样拨一下开关之后，平均值要很久才追上，
  // 看起来就像电压在慢慢漂，而纯电阻电路本该是瞬间跳变。
  constexpr int kWindow = 120;

  // 先看有没有测量探针：没有的话整个场景的 toCircuit()/buildNetlist()
  // 以及每拍的扫描都是白做（示波器每 33 ms 就会调一次这里）。
  const QVector<ComponentItem *> items = m_scene->componentItems();
  bool hasMeasureProbe = false;
  for(ComponentItem * item : items) {
    if(item->component().type == ComponentType::MeasureProbe) {
      hasMeasureProbe = true;
      break;
    }
  }
  if(!hasMeasureProbe) {
    m_probeStats.clear();
    return;
  }

  const Circuit circuit = m_scene->toCircuit();
  const Netlist net = circuit.buildNetlist();
  QSet<int> alive;

  for(ComponentItem * item : items) {
    if(item->component().type != ComponentType::MeasureProbe)
      continue;
    const int id = item->component().id;
    alive.insert(id);

    LiveProbeStats & stats = m_probeStats[id];

    // 电压：探头所在节点
    const int node = net.nodeOf(id, 0);
    if(node > 0) {
      stats.lastVolts = m_waveLive->liveValue(QStringLiteral("V(%1)").arg(node));
      stats.hasVoltage = true;
      stats.volts.append(stats.lastVolts);
      if(stats.volts.size() > kWindow)
        stats.volts.remove(0, stats.volts.size() - kWindow);
    }

    // 电流：按场景给出的权重，把几个元件的电流加权求和
    stats.hasCurrent = false;
    double amps = 0.0;
    int contributors = 0;
    for(const auto & entry : item->probeCurrentWeights()) {
      QString refdes;
      for(ComponentItem * other : items) {
        if(other->component().id == entry.first) {
          refdes = other->component().refdes;
          break;
        }
      }
      if(refdes.isEmpty())
        continue;
      amps += entry.second * m_waveLive->liveValue(QStringLiteral("I(%1)").arg(refdes));
      ++contributors;
    }
    if(contributors > 0) {
      stats.hasCurrent = true;
      stats.lastAmps = amps;
      stats.amps.append(amps);
      if(stats.amps.size() > kWindow)
        stats.amps.remove(0, stats.amps.size() - kWindow);
    }
    if(!stats.hasCurrent)
      stats.amps.clear();

    // 窗口里还没攒够样本时不动：避免数字乱跳，也不把静态仿真的值盖掉
    if(stats.volts.size() < 8 && stats.amps.size() < 8)
      continue;

    const QString dash = QStringLiteral("--");
    auto range = [](const QVector<double> & values) {
      double lo = values.first();
      double hi = values.first();
      for(double v : values) {
        lo = std::min(lo, v);
        hi = std::max(hi, v);
      }
      return std::pair<double, double>(lo, hi);
    };
    auto rms = [](const QVector<double> & values) {
      double squares = 0.0;
      for(double v : values)
        squares += v * v;
      return std::sqrt(squares / values.size());
    };

    QStringList lines;
    if(stats.volts.size() >= 8) {
      const auto [lo, hi] = range(stats.volts);
      lines << CSM_TR("Probe V(pp): %1").arg(formatEng(hi - lo, QStringLiteral("V"), 3));
      lines << CSM_TR("Probe V(rms): %1").arg(formatEng(rms(stats.volts), QStringLiteral("V"), 3));
      // 直流取瞬时值：纯电阻电路拨开关之后应当立刻变
      lines << CSM_TR("Probe V(dc): %1").arg(formatEng(stats.lastVolts, QStringLiteral("V"), 3));
    }
    else {
      lines << CSM_TR("Probe V(pp): %1").arg(dash);
      lines << CSM_TR("Probe V(rms): %1").arg(dash);
      lines << CSM_TR("Probe V(dc): %1").arg(dash);
    }
    if(stats.amps.size() >= 8) {
      const auto [lo, hi] = range(stats.amps);
      lines << CSM_TR("Probe I(pp): %1").arg(formatEng(hi - lo, QStringLiteral("A"), 3));
      lines << CSM_TR("Probe I(rms): %1").arg(formatEng(rms(stats.amps), QStringLiteral("A"), 3));
      lines << CSM_TR("Probe I(dc): %1")
            .arg(formatEng(stats.lastAmps, QStringLiteral("A"), 3));
    }
    else {
      lines << CSM_TR("Probe I(pp): %1").arg(dash);
      lines << CSM_TR("Probe I(rms): %1").arg(dash);
      lines << CSM_TR("Probe I(dc): %1").arg(dash);
    }
    item->setProbeReadout(lines);
  }

  // 已经删掉的探针，把统计也清掉
  for(auto it = m_probeStats.begin(); it != m_probeStats.end();) {
    if(alive.contains(it.key()))
      ++it;
    else
      it = m_probeStats.erase(it);
  }
}

void MainWindow::applyLedStates(const SimulationResult & result)
{
  // 频域结果（交流 / 傅里叶）的 y 轴是 dB，不是瞬时电流，不能拿来点亮 LED
  if(result.kind == AnalysisKind::AC || result.kind == AnalysisKind::Fourier) {
    clearLedStates();
    return;
  }

  // 正向电流越大越亮：0.1 mA 起亮，10 mA 到最亮
  const auto brightnessFor = [](double amps) {
    const double i = std::abs(amps);
    if(i < 1e-4)
      return 0.0;
    return std::min(1.0, std::log10(i / 1e-4) / 2.0);
  };

  for(ComponentItem * item : m_scene->componentItems()) {
    const ComponentType t = item->component().type;
    if(t != ComponentType::Led && t != ComponentType::Relay)
      continue;
    const QString name = QStringLiteral("I(%1)").arg(item->component().refdes);
    double current = 0.0;
    if(const Signal * wave = result.signal(name)) {
      if(!wave->y.isEmpty())
        current = wave->y.last();
    }
    else {
      current = result.elementCurrents.value(name, 0.0);
    }
    if(t == ComponentType::Led) {
      item->setLedBrightness(brightnessFor(current));
    }
    else {
      // 继电器静态结果显示在稳态吸合位置（与动态首帧一致）
      const Component & c = item->component();
      const double ratedI = c.coilVoltage / std::max(c.coilResistance, 1e-6);
      const double iMag = std::abs(current);
      const bool on = iMag >= 0.6 * ratedI || (item->relayPull() > 0.5 && iMag >= 0.15 * ratedI);
      item->setRelayEnergizedNow(on);
    }
  }
}

void MainWindow::applyBlownCapacitors(const QHash<int, double> & blown)
{
  if(blown.isEmpty())
    return;

  for(auto it = blown.constBegin(); it != blown.constEnd(); ++it) {
    const int id = it.key();
    m_blownIds.insert(id);
    const double reverse = it.value();
    QString refdes = QStringLiteral("#%1").arg(id);
    for(ComponentItem * item : m_scene->componentItems()) {
      if(item->component().id != id)
        continue;
      refdes = item->component().refdes;
      item->setBlown(true);
      item->setBlastProgress(0.0);
    }
    appendLog(CSM_TR("💥 %1 electrolytic capacitor broke down: reverse voltage %2")
              .arg(refdes, formatEng(reverse, QStringLiteral("V"), 3)));
  }
  appendLog(
    CSM_TR("Tip: the positive terminal of an electrolytic capacitor is on pin 1; reversing it will break it down."));
  startBlastAnimation();
}

void MainWindow::applyOvervoltedCapacitors(const QHash<int, double> & overvolted)
{
  if(overvolted.isEmpty())
    return;

  bool any = false;
  for(auto it = overvolted.constBegin(); it != overvolted.constEnd(); ++it) {
    const int id = it.key();
    if(m_blownIds.contains(id))
      continue;
    any = true;
    m_blownIds.insert(id);
    const double voltage = it.value();
    QString refdes = QStringLiteral("#%1").arg(id);
    double rating = 0.0;
    for(ComponentItem * item : m_scene->componentItems()) {
      if(item->component().id != id)
        continue;
      refdes = item->component().refdes;
      rating = item->component().ratedVoltage;
      item->setBlown(true);
      item->setBlastProgress(0.0);
    }
    appendLog(CSM_TR("💥 %1 capacitor broke down: %2 exceeds its rated voltage %3")
              .arg(refdes, formatEng(voltage, QStringLiteral("V"), 3),
                   formatEng(rating, QStringLiteral("V"), 3)));
  }
  if(!any)
    return;
  appendLog(
    CSM_TR("Tip: a capacitor breaks down when the voltage across it exceeds its rated voltage."));
  startBlastAnimation();
}

void MainWindow::startBlastAnimation()
{
  // 600ms 的爆炸动画
  if(!m_blastTimer) {
    m_blastTimer = new QTimer(this);
    m_blastTimer->setInterval(16);
    connect(m_blastTimer, &QTimer::timeout, this, [this] {
      m_blastProgress += 0.025; // 约 40 帧、640ms：先红温再炸
      for(ComponentItem * item : m_scene->componentItems())
      {
        if(m_blownIds.contains(item->component().id))
          item->setBlastProgress(m_blastProgress);
      }
      if(m_blastProgress >= 1.0)
        m_blastTimer->stop();
    });
  }
  if(!m_blastTimer->isActive()) {
    m_blastProgress = 0.0;
    m_blastTimer->start();
  }
}

void MainWindow::clearBlast()
{
  if(m_blastTimer)
    m_blastTimer->stop();
  m_blastProgress = 0.0;
  m_blownIds.clear();
  if(!m_scene)
    return;
  for(ComponentItem * item : m_scene->componentItems()) {
    if(item->isBlown())
      item->setBlown(false);
  }
}

void MainWindow::clearLedStates()
{
  if(!m_scene)
    return;
  for(ComponentItem * item : m_scene->componentItems()) {
    if(item->component().type == ComponentType::Led && item->ledBrightness() > 0.0)
      item->setLedBrightness(0.0);
    else if(item->component().type == ComponentType::Relay)
      item->resetRelayVisual();
  }
}

} // namespace csm
