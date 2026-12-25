#pragma once

#include "sim/DeviceModels.h"
#include "sim/Matrix.h"
#include "sim/Simulator.h"

#include "core/Circuit.h"
#include "core/Netlist.h"

#include <QHash>
#include <QPair>
#include <QString>
#include <QVector>

#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>
#include <utility>
#include <vector>

namespace csm
{

// ---------------------------------------------------------------- 求解器内部结构
constexpr double kBoltzmann = 1.380649e-23;
constexpr double kElectron = 1.602176634e-19;
constexpr double kPi = 3.14159265358979323846;
constexpr int kMaxPoints = 200000;

/// 逻辑门输出级的内阻：输出按「理想电平 + 串一个电阻」等效
constexpr double kGateRout = 100.0;
/// 逻辑门的输入回差（相对输出高电平）：高于 0.55·VOH 判 1，低于 0.45·VOH 判 0。
/// 回差是必需的 —— 没有它，输入恰好压在阈值上时牛顿迭代会在两个状态之间来回跳
constexpr double kGateHysteresis = 0.05;

using Cx = std::complex<double>;

/// 极性电容的反向耐压：超过这个反向电压就当作击穿（界面放爆炸特效）
constexpr double kCapReverseLimit = -1.0;

/// 变压器的绕组：每个绕组是一对引脚（按局部引脚编号）
QVector<QPair<int, int>> transformerWindings(const Component & comp);
QVector<double> transformerPolarities(const Component & comp);
QVector<double> transformerInductances(const Component & comp);

struct Problem {
  const Circuit * circuit = nullptr;
  const Netlist * net = nullptr;
  int nNodes = 0;
  int nBranches = 0;
  QHash<int, int> branchOf;
  QHash<int, QVector<int>> windingBranches;  // 变压器：各绕组的支路编号
  QHash<int, int> senseBranch;               // 电流控制型受控源：取样支路的编号
  QHash<int, int> referenceNode;             // GroundKind → 该地网络的节点号
  QVector<QPair<int, int>> branchNodes;
  QVector<const Component *> elements; // 除接地符号外的所有元件

  /// 每个元件预先算好的引脚节点号与主支路号（按 elements 的顺序）。
  /// 装配/采样每步要查几十次网表，QHash<int, QVector<int>> 的查找成本不低。
  struct ElementNodes {
    int node[6] = {0, 0, 0, 0, 0, 0};
    int branch = -1;
  };
  QVector<ElementNodes> elementNodes;
  QHash<int, int> elementIndex;
  /// 元件 id 通常很小且连续：用数组直接定位，省掉每步几十次 QHash 查找。
  /// id 过大（手工编辑出来的离谱编号）时退回 elementIndex。
  QVector<int> elementIdMap;

  // 按器件类型分好的索引：牛顿迭代里每一类非线性器件都要更新一次状态，
  // 逐类遍历整个 elements 会让小电路也付出 7 倍的扫描成本（每步还要再扫几遍）。
  QVector<const Component *> diodes;       // D / Zener / LED / 光耦输入
  QVector<const Component *> bjts;
  QVector<const Component *> opamps;
  QVector<const Component *> tl431s;
  QVector<const Component *> optocouplers;
  QVector<const Component *> mosfets;      // NMOS / PMOS / IGBT
  QVector<const Component *> gates;
  QVector<const Component *> capacitors;
  QVector<const Component *> inductors;
  QVector<const Component *> transformers;
  QVector<const Component *> obControllers;
  QVector<const Component *> relays;
  QVector<const Component *> acMeters;
  QVector<const Component *> multimeters;
  QVector<const Component *> diffProbes;
  QVector<const Component *> voltageTaps;

  int nodeOf(int compId, int pin) const
  {
    if(pin >= 0 && pin < 6) {
      int index = -1;
      if(compId >= 0 && compId < elementIdMap.size())
        index = elementIdMap.at(compId);
      else {
        const auto it = elementIndex.constFind(compId);
        if(it != elementIndex.constEnd())
          index = it.value();
      }
      if(index >= 0)
        return elementNodes.at(index).node[pin];
    }
    const int n = net ? net->nodeOf(compId, pin) : -1;
    return n < 0 ? 0 : n;
  }

  /// 元件的主支路号（电压源/电感/运放输出…）。取样支路用负数 id，仍走 branchOf。
  int branchOfComponent(int compId) const
  {
    int index = -1;
    if(compId >= 0 && compId < elementIdMap.size())
      index = elementIdMap.at(compId);
    else {
      const auto it = elementIndex.constFind(compId);
      if(it != elementIndex.constEnd())
        index = it.value();
    }
    if(index >= 0)
      return elementNodes.at(index).branch;
    return branchOf.value(compId, -1);
  }

  double voltage(const std::vector<double> & x, int node) const
  {
    return node <= 0 ? 0.0 : x[size_t(node - 1)];
  }
};


struct ElementState {
  QHash<int, double> capV;    // 上一步电容电压
  QHash<int, double> indI;    // 上一步电感电流（变压器：初级）
  QHash<int, double> relayCoilI; // 继电器：上一步线圈支路电流（用于线圈电感的伴随源）
  QHash<int, bool> relayOn;      // 继电器：线圈是否已吸合（决定触点导通/断开）
  QHash<int, QVector<double>> windingI;  // 变压器：各绕组上一步电流
  QHash<int, double> diodeV;  // 上一次牛顿迭代的二极管电压
  QHash<int, double> bjtVbe;  // 三极管：上一次迭代的 vbe
  QHash<int, double> bjtVbc;  // 三极管：上一次迭代的 vbc
  QHash<int, double> mosVgs;  // MOSFET / IGBT：上一次迭代的 vgs(或 vge)
  QHash<int, double> mosVds;  // MOSFET / IGBT：上一次迭代的 vds(或 vce)
  QHash<int, double> optoVce; // 光耦输出侧：上一次迭代的 Vce
  QHash<int, double> tlVref;  // TL431：上一次迭代的参考端电压（相对阳极）
  QHash<int, double> obFb;     // OB2362：上一步的 FB 电压
  QHash<int, double> obCs;     // OB2362：上一步的 CS 电压
  QHash<int, double> obVcc;    // OB2362：上一步的 VCC 电压
  QHash<int, double> obUvloOn; // OB2362：UVLO 锁存状态（0 关 / 1 开）
  /// 逻辑门：上一轮迭代决定的输出电平（0 或 logicHigh）。
  /// 输入按阈值 + 回差判定，输出用戴维南等效（源内阻 kGateRout）打进矩阵。
  QHash<int, double> gateLevel;
  /// 运放：内部（未饱和）输出状态，一步结束时提交。一阶极点以它为初值，
  /// 压摆率也按它限速。
  QHash<int, double> opampY;
  /// 运放：本轮牛顿迭代的线性化点。饱和的斜率与常数项都取自它 ——
  /// 与 opampY 分开是必须的：若迭代里直接改 opampY，极点的不动点会退化成
  /// 直流解（y = A0·vd），带宽就不起作用了。
  QHash<int, double> opampYIter;
  /// 运放：本步被压摆率限住的，值为这一步允许到达的内部输出（固定值）。
  /// 受限时支路方程退化成「恒压源」，见装配处。
  QHash<int, double> opampSlew;

  /// 万用表交流档的滑动窗口：存「正好一个周期」的采样，算交流有效值。
  /// 窗口样本数 = round(period / (decim·h))，所以窗口跨度正好是一个整周期，
  /// 正弦的有效值就是 A/√2，不会有「窗口差一点点」带来的偏差。
  /// 采样过密（h 很小、周期很长）时按 decim 抽稀，保证样本数有上界。
  struct AcWindow {
    QVector<double> samples;
    int index = 0;   // 下一个写入位置
    int filled = 0;  // 已填样本数
    int decim = 1;   // 每 decim 个采样存一个
    int skip = 0;    // 抽稀计数器
  };
  QHash<int, AcWindow> meterAc;
  QHash<int, double> meterAcRms; // 最近一次算出的交流有效值

  /// 把一次采样喂进交流窗口，返回整窗的交流有效值（窗口没满时返回 NaN）
  double feedAcWindow(int id, double value, double h, double period)
  {
    constexpr int kMaxSamples = 20000;
    AcWindow & w = meterAc[id];

    if(w.samples.isEmpty()) {
      // 首次调用：按 period/h 定窗口大小，样本过多就抽稀
      const double raw = std::max(period / std::max(h, 1e-15), 2.0);
      w.decim = std::max(1, int(std::ceil(raw / kMaxSamples)));
      // 用 fill 而不是 assign：QList::assign 要 Qt 6.6，Debian 12 上是 6.4
      w.samples.fill(0.0, std::max(2, int(std::lround(period / (w.decim * h)))));
      w.index = 0;
      w.filled = 0;
      w.skip = 0;
    }

    if(++w.skip < w.decim)
      return std::numeric_limits<double>::quiet_NaN();
    w.skip = 0;

    w.samples[w.index] = value;
    w.index = (w.index + 1) % w.samples.size();
    if(w.filled < w.samples.size())
      ++w.filled;

    // 还没攒够一个整周期：返回 NaN，界面显示一排横杠。
    // 真实万用表在低频档也要等几个周期才稳住，这里不假装已经量到了。
    if(w.filled < w.samples.size())
      return std::numeric_limits<double>::quiet_NaN();

    double total = 0.0, totalSq = 0.0;
    for(double v : w.samples) {
      total += v;
      totalSq += v * v;
    }
    const double n = double(w.samples.size());
    const double mean = total / n;
    return std::sqrt(std::max(totalSq / n - mean * mean, 0.0));
  }
};


// ---------------------------------------------------------------- 装配工具
template <typename T>
void addG(Matrix<T> & a, int n1, int n2, T g)
{
  const int i1 = n1 - 1;
  const int i2 = n2 - 1;
  if(i1 >= 0)
    a(i1, i1) += g;
  if(i2 >= 0)
    a(i2, i2) += g;
  if(i1 >= 0 && i2 >= 0) {
    a(i1, i2) -= g;
    a(i2, i1) -= g;
  }
}

/// 注入电流源：电流自 n1 经电源流向 n2（离开 n1）。
template <typename T>
void addI(std::vector<T> & b, int n1, int n2, T current)
{
  if(n1 > 0)
    b[size_t(n1 - 1)] -= current;
  if(n2 > 0)
    b[size_t(n2 - 1)] += current;
}

/// 受控电流源：电流 g·(VctlP − VctlN) 从 outP 流向 outN。
template <typename T>
void addVccs(Matrix<T> & a, int outP, int outN, int ctlP, int ctlN, T g)
{
  const int op = outP - 1;
  const int on = outN - 1;
  const int cp = ctlP - 1;
  const int cn = ctlN - 1;
  if(op >= 0 && cp >= 0)
    a(op, cp) += g;
  if(op >= 0 && cn >= 0)
    a(op, cn) -= g;
  if(on >= 0 && cp >= 0)
    a(on, cp) -= g;
  if(on >= 0 && cn >= 0)
    a(on, cn) += g;
}

/// 电流控制型受控源的取样支路没有自己的元件 id，借一个不冲突的负数当键，
/// 这样 addBranch 能按同一个接口查 branchOf / branchNodes。
inline int senseKey(const Component & comp)
{
  return -comp.id;
}

/// 支路元件（电压源 / 电感）：增加一个支路电流未知量，并写入 v1 - v2 - R*i = V。
template <typename T>
void addBranch(Matrix<T> & a, std::vector<T> & b, const Problem & p, int compId, T r, T v)
{
  const int br = p.branchOf.value(compId, -1);
  if(br < 0)
    return;
  const int n1 = p.branchNodes.at(br).first;
  const int n2 = p.branchNodes.at(br).second;
  const int ib = p.nNodes + br;

  if(n1 > 0) {
    a(n1 - 1, ib) += T(1);
    a(ib, n1 - 1) += T(1);
  }
  if(n2 > 0) {
    a(n2 - 1, ib) -= T(1);
    a(ib, n2 - 1) -= T(1);
  }
  a(ib, ib) -= r;
  b[size_t(ib)] = v;
}

/// 四种受控源共用的装配逻辑，实数和复数矩阵都能用。
/// 返回 false 表示这个元件不是受控源，调用方继续走自己的 switch。
template <typename T>
bool stampControlledSource(const Problem & p, const Component & comp, Matrix<T> & a,
                           std::vector<T> & b)
{
  switch(comp.type) {
    case ComponentType::Vcvs:
    case ComponentType::Ccvs: {
        // 输出电压 = 增益 × 控制量；支路方程里再加控制量那一项。
        // VCVS 的控制量是另一对节点的电压差，CCVS 是控制元件的支路电流
        addBranch(a, b, p, comp.id, T(0), T(0));
        const int row = p.nNodes + p.branchOf.value(comp.id, -1);
        if(row < p.nNodes)
          return true;
        if(comp.type == ComponentType::Vcvs) {
          const int cp = p.nodeOf(comp.id, 2);
          const int cn = p.nodeOf(comp.id, 3);
          if(cp > 0)
            a(row, cp - 1) -= T(comp.value);
          if(cn > 0)
            a(row, cn - 1) += T(comp.value);
        }
        else {
          // 取样支路是控制端那对引脚上的 0 V 支路，先把它建出来
          addBranch(a, b, p, senseKey(comp), T(0), T(0));
          const int sense = p.senseBranch.value(comp.id, -1);
          if(sense >= 0)
            a(row, p.nNodes + sense) -= T(comp.value);
        }
        return true;
      }

    case ComponentType::Vccs: {
        // 电流从输出 + 流向输出 −（与独立电流源、VCCS 辅助函数同一约定）
        const int n1o = p.nodeOf(comp.id, 0);
        const int n2o = p.nodeOf(comp.id, 1);
        const int cp = p.nodeOf(comp.id, 2);
        const int cn = p.nodeOf(comp.id, 3);
        addVccs(a, n1o, n2o, cp, cn, T(comp.value));
        return true;
      }

    case ComponentType::Cccs: {
        // 取样支路（控制端 0 V 支路）的电流 × 增益，注入到输出端
        addBranch(a, b, p, senseKey(comp), T(0), T(0));
        const int n1o = p.nodeOf(comp.id, 0);
        const int n2o = p.nodeOf(comp.id, 1);
        const int sense = p.senseBranch.value(comp.id, -1);
        if(sense >= 0) {
          const int column = p.nNodes + sense;
          if(n1o > 0)
            a(n1o - 1, column) += T(comp.value);
          if(n2o > 0)
            a(n2o - 1, column) -= T(comp.value);
        }
        return true;
      }

    default:
      return false;
  }
}


Problem buildProblem(const Circuit & circuit, const Netlist & net);
void opampSatRange(const Component & comp, double * mid, double * half);
double opampSat(const Component & comp, double y);
int currentSlotCount(const Problem & p, const Component & comp);
QString currentLabel(const Component & comp, int slot);
QString currentSignalName(const Component & comp, int slot);
double gateLevelFor(const Problem & p, const Component & comp, const std::vector<double> & x,
                    const ElementState & st);
void trackCapStresses(const Problem & p, const std::vector<double> & x,
                      QHash<int, double> & worstReverse, QHash<int, double> & worstOver);
QHash<int, double> overvoltedCaps(const Problem & p, const QHash<int, double> & worstOver);

void assembleReal(const Problem & p, const ElementState & st, bool transient, double h, double t,
                  Matrix<double> & a, std::vector<double> & b, const DiodeModel & dm,
                  const std::vector<double> & x);
void assembleAc(const Problem & p, const ElementState & st, double omega, Matrix<Cx> & a,
                std::vector<Cx> & b, const DiodeModel & dm);
bool newtonSolve(const Problem & p, ElementState & st, bool transient, double h, double t,
                 std::vector<double> & x, const DiodeModel & dm, QString * error);
void sample(const Problem & p, const std::vector<double> & x, const ElementState & st,
            bool transient, double h, double t, const DiodeModel & dm, QVector<double> & out);
QVector<Signal> makeSignals(const Problem & p);
void updateAcMeters(const Problem & p, ElementState & st, const std::vector<double> & x, double h);
bool applySlewLimit(const Problem & p, ElementState & st, const std::vector<double> & x,
                    bool transient, double h);
void updateState(const Problem & p, ElementState & st, const std::vector<double> & x,
                 bool transient = false, double h = 0.0);
QString nodeLabel(const Circuit & circuit, const Netlist & net, int node);
QString buildReport(const Circuit & circuit, const Problem & p, const Netlist & net,
                    const std::vector<double> & x, const ElementState & st, const DiodeModel & dm,
                    double t);

} // namespace csm
