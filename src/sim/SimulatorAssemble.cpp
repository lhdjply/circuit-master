#include "sim/SimulatorCore.h"

#include "core/Language.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>

namespace csm
{

// ---------------------------------------------------------------- 直流 / 瞬态装配
void assembleReal(const Problem & p, const ElementState & st, bool transient, double h, double t,
                  Matrix<double> & a, std::vector<double> & b, const DiodeModel & dm,
                  const std::vector<double> & x)
{
  for(const Component * cp : p.elements) {
    const Component & comp = *cp;
    const int n1 = p.nodeOf(comp.id, 0);
    const int n2 = p.nodeOf(comp.id, 1);

    switch(comp.type) {
      case ComponentType::LogicGate: {
          // 输出端：戴维南等效「电平源 + 100 Ω 内阻」，输入引脚是高阻（不贡献矩阵）
          const int outPin = gateInputCount(comp.gateKind);
          const int nout = p.nodeOf(comp.id, outPin);
          const double g = 1.0 / kGateRout;
          const double level = st.gateLevel.value(comp.id, 0.0);
          addG(a, nout, 0, g);
          addI(b, nout, 0, -g * level);
          break;
        }
      case ComponentType::Resistor: {
          const double r = std::max(comp.value, 1e-9);
          addG(a, n1, n2, 1.0 / r);
          break;
        }
      case ComponentType::Capacitor: {
          if(!transient)
            break; // 直流下电容开路
          const double c = std::max(comp.value, 1e-15);
          const double g = c / h;
          addG(a, n1, n2, g);
          // 后向欧拉伴随电流源：等效为自 n2 向 n1 注入 g*v(t-h)
          addI(b, n1, n2, -g * st.capV.value(comp.id, 0.0));
          break;
        }
      case ComponentType::Relay: {
          // 触点状态在一个时间步内固定（由 st.relayOn 决定），对牛顿迭代只是线性电导，
          // 不会和非线性限幅抢收敛。吸合 = 常开闭合、常闭断开。
          const bool on = st.relayOn.value(comp.id, false);
          const double rOn = comp.effectiveSwitchOnResistance();
          const double rOff = comp.effectiveSwitchOffResistance();
          for(const RelayContactGroup & g : relayContactGroups(comp.relayKind)) {
            if(g.isSpdt) {
              const int com = p.nodeOf(comp.id, g.com);
              const int no = p.nodeOf(comp.id, g.no);
              const int nc = p.nodeOf(comp.id, g.nc);
              const int active = on ? no : nc;
              const int idle = on ? nc : no;
              addG(a, com, active, 1.0 / rOn);
              addG(a, com, idle, 1.0 / rOff);
            }
            else {
              const bool closedNow = g.noContact ? on : !on;
              addG(a, p.nodeOf(comp.id, g.pinA), p.nodeOf(comp.id, g.pinB),
                   1.0 / (closedNow ? rOn : rOff));
            }
          }
          // 线圈：R_coil + L_coil 串联支路，电流从引脚 0 流向引脚 1。
          // 后向欧拉：V0 − V1 = R·i + (L/h)·(i − i_prev) = (R + L/h)·i − (L/h)·i_prev
          const double r = std::max(comp.coilResistance, 1e-6);
          const double l = std::max(comp.coilInductance, 0.0);
          const double rEq = r + (transient ? l / h : 0.0);
          const double vRhs = transient ? -(l / h) * st.relayCoilI.value(comp.id, 0.0) : 0.0;
          addBranch(a, b, p, comp.id, rEq, vRhs);
          break;
        }
      case ComponentType::Inductor: {
          const double l = std::max(comp.value, 1e-12);
          const double r = transient ? l / h : 0.0;
          const double v = transient ? -r * st.indI.value(comp.id, 0.0) : 0.0;
          addBranch(a, b, p, comp.id, r, v);
          break;
        }
      case ComponentType::Transformer: {
          // 耦合电感模型（耦合系数取 1）：每个绕组一条支路，任意两个绕组之间
          //   M_ij = √(L_i·L_j)
          // 后向欧拉离散后，第 i 条支路方程是
          //   V(a_i) − V(b_i) − Σ_j (L_ij/h)·i_j = −Σ_j (L_ij/h)·i_j^prev
          // 直流稳态下所有绕组都是短路，次级输出 0 V —— 和真实变压器一致。
          const QVector<int> branches = p.windingBranches.value(comp.id);
          const QVector<double> inds = transformerInductances(comp);
          if(branches.size() != inds.size())
            break;
          const QVector<double> prev = st.windingI.value(comp.id);
          const QVector<double> polarities = transformerPolarities(comp);
          const int count = inds.size();

          // 绕组电阻：理想电感在直流下是短路，直接并在理想电压源上会让矩阵奇异
          for(int i = 0; i < count; ++i) {
            const int row = p.nNodes + branches.at(i);
            const int a1 = p.branchNodes.at(branches.at(i)).first;
            const int a2 = p.branchNodes.at(branches.at(i)).second;

            // KCL：本绕组电流流进 a1、流出 a2
            if(a1 > 0)
              a(a1 - 1, row) += 1.0;
            if(a2 > 0)
              a(a2 - 1, row) -= 1.0;

            // 支路方程：V(a1) − V(a2) − Σ_j (L_ij/h)·i_j = −Σ_j (L_ij/h)·i_j^prev
            if(a1 > 0)
              a(row, a1 - 1) += 1.0;
            if(a2 > 0)
              a(row, a2 - 1) -= 1.0;

            double rhs = 0.0;
            for(int j = 0; j < count; ++j) {
              const double mij = polarities.at(i) * polarities.at(j)
                                 * std::sqrt(inds.at(i) * inds.at(j));
              const double coef = transient ? mij / h : 0.0;
              a(row, p.nNodes + branches.at(j)) -= coef;
              if(transient)
                rhs -= coef * prev.value(j, 0.0);
            }
            const double rs = 0.1 * inds.at(i) / inds.first();
            a(row, row) -= rs;
            b[size_t(row)] = rhs;
          }
          break;
        }

      case ComponentType::CurrentTransformer: {
          // 电流互感器：耦合系数为 1 的双绕组电感模型，value = 变比 K = N2/N1 = I1/I2。
          // 次级自感 L2 = 次级励磁电感 lpri，初级自感 L1 = L2/K²，互感 M = L2/K。
          // 后向欧拉方程：V(a_i) − V(b_i) − rs_i·i_i − Σ_j (M_ij/h)(i_j − i_j^prev) = 0。
          // 直流稳态下电感压降为 0，次级绕组电流被外接负载闭合约束为 0（直流传不到次级），
          // 初级只表现几毫欧的直流铜阻。
          const QVector<int> branches = p.windingBranches.value(comp.id);
          const QVector<double> inds = transformerInductances(comp);
          if(branches.size() != 2 || inds.size() != 2)
            break;
          const QVector<double> prev = st.windingI.value(comp.id);
          const double pol = comp.secondaryInverted ? -1.0 : 1.0;
          const double rs[2] = {0.01, 0.5}; // 初级 10 mΩ、次级 0.5 Ω 铜阻
          const double mutual = pol * std::sqrt(inds.at(0) * inds.at(1));
          for(int i = 0; i < 2; ++i) {
            const int row = p.nNodes + branches.at(i);
            const int a1 = p.branchNodes.at(branches.at(i)).first;
            const int a2 = p.branchNodes.at(branches.at(i)).second;
            if(a1 > 0) {
              a(a1 - 1, row) += 1.0;
              a(row, a1 - 1) += 1.0;
            }
            if(a2 > 0) {
              a(a2 - 1, row) -= 1.0;
              a(row, a2 - 1) -= 1.0;
            }
            a(row, row) -= rs[i];
            double rhs = 0.0;
            if(transient) {
              const double self = inds.at(i) / h;
              const double m = mutual / h;
              const int other = 1 - i;
              a(row, p.nNodes + branches.at(i)) -= self;
              a(row, p.nNodes + branches.at(other)) -= m;
              rhs -= self * prev.value(i, 0.0) + m * prev.value(other, 0.0);
            }
            b[size_t(row)] = rhs;
          }
          break;
        }

      case ComponentType::VoltageSource:
        addBranch(a, b, p, comp.id, 0.0, comp.sourceValueAt(t));
        break;

      case ComponentType::Vcvs:
      case ComponentType::Ccvs:
      case ComponentType::Vccs:
      case ComponentType::Cccs:
        stampControlledSource(p, comp, a, b);
        break;

      case ComponentType::SignalGenerator:
        // 和电压源一样是理想电压支路，只是波形由 waveform 决定
        addBranch(a, b, p, comp.id, 0.0, comp.signalValueAt(t));
        break;

      case ComponentType::CurrentProbe:
        addBranch(a, b, p, comp.id, 0.0, 0.0);
        break;

      case ComponentType::Multimeter:
        // 直流/交流电压档：10 MΩ 内阻并联（真实 DMM 的量级，对电路的扰动可忽略）
        // 直流/交流电流档：串入一条 0 V 支路（安培计），电流从支路未知量里读
        // 电阻档：注入 1 A 测试电流（从引脚 0 流向外部、经被测网络回到引脚 1），
        //         读 V(0) − V(1) 即 R（Ω）；1 A 是为了让常见阻值直接读出欧姆数
        //
        // 交流档不做真正的隔直电容：仿真里串一个 20 ms 级的电容会拖慢收敛，
        // 隔直放到读数环节做（扣掉窗口均值），效果与真表一致。
        switch(comp.multimeterMode) {
          case MultimeterMode::Voltage:
          case MultimeterMode::AcVoltage:
            addG(a, n1, n2, 1.0 / 10e6);
            break;
          case MultimeterMode::Current:
          case MultimeterMode::AcCurrent:
            addBranch(a, b, p, comp.id, 0.0, 0.0);
            break;
          case MultimeterMode::Resistance:
            addI(b, n2, n1, 1.0);
            break;
        }
        break;

      case ComponentType::CurrentSource:
        addI(b, n1, n2, comp.sourceValueAt(t));
        break;

      case ComponentType::Diode:
      case ComponentType::Led: {
          // 两者方程相同，模型参数都由「额定电流下的正向压降」反推
          const DiodeModel model = diodeModelFor(comp, dm.vt);
          const double vd = st.diodeV.value(comp.id, 0.0);
          const double g = model.conductance(vd);
          const double id = model.current(vd);
          addG(a, n1, n2, g);
          addI(b, n1, n2, id - g * vd);
          break;
        }
      case ComponentType::Zener: {
          const ZenerModel model = zenerModel(comp, dm.vt);
          const double vd = st.diodeV.value(comp.id, 0.0);
          const double g = model.conductance(vd);
          const double id = model.current(vd);
          addG(a, n1, n2, g);
          addI(b, n1, n2, id - g * vd);
          break;
        }
      case ComponentType::Tl431: {
          // 引脚：0 = REF，1 = 阳极 A，2 = 阴极 K
          const int nr = n1;
          const int na = n2;
          const int nk = p.nodeOf(comp.id, 2);
          const double vref0 = comp.value > 0.5 ? comp.value : 2.495;

          // 参考端电压（相对阳极）驱动一只「分流管」：Vref 高于基准时阴极开始吸电流，
          // 指数特性让电流随过驱动电压快速上升，宏观上就是 Vka 被稳在设定值附近
          const double vref = st.tlVref.value(comp.id, 0.0);
          // 分流管：Vref 超过基准后开始吸电流，跨导取 100 S。
          // 指数特性在这里不可用 —— 参考端与阴极短接时增益过高，迭代会发散
          constexpr double kTlGain = 100.0;
          const double overdrive = std::max(vref - vref0, 0.0);
          const double ik = kTlGain * overdrive;
          const double g = vref > vref0 ? kTlGain : 0.0;

          // 分流电流 K→A，受 (REF, A) 控制。
          // 线性化在「当前工作点 vref」处展开：Ik ≈ g·vref + (Ik0 − g·vref_current)，
          // 用阈值 vref0 当展开点会多算一截电流，迭代永远收敛不了
          addVccs(a, nk, na, nr, na, g);
          addI(b, nk, na, ik - g * vref);

          // 阳极→阴极的正向通路（相当于内部那只反偏保护二极管），
          // 只在 V(A) > V(K) 时导通，正常稳压时几乎不流电流
          const double vd = st.diodeV.value(comp.id, 0.0);
          const double gd = dm.conductance(vd);
          const double id = dm.current(vd);
          addG(a, na, nk, gd);
          addI(b, na, nk, id - gd * vd);
          break;
        }

      case ComponentType::Optocoupler: {
          // 引脚：0/1 = 输入 LED 的阳极/阴极，2/3 = 输出三极管的集电极/发射极
          const int na = n1;
          const int nk = n2;
          const int nc = p.nodeOf(comp.id, 2);
          const int ne = p.nodeOf(comp.id, 3);
          const DiodeModel model = ledModel(comp.vf, dm.vt);
          const double vd = st.diodeV.value(comp.id, 0.0);
          const double g = model.conductance(vd);
          const double if0 = model.current(vd);
          const double ctr = std::max(comp.ctr, 0.0);
          const double vceSat = std::max(comp.vceSat, 1e-3);

          // 输入 LED
          addG(a, na, nk, g);
          addI(b, na, nk, if0 - g * vd);

          // 输出侧 Ic = CTR·If·f(Vce)：Vce 低于饱和压降时 f 线性收窄到 0，
          // 这样光敏管不会把发射极顶得比集电极还高（否则高 CTR 会算出 10 V）
          const double vce = st.optoVce.value(comp.id, 0.0);
          // 输出特性：Ic = CTR·If · x/(1+x)，x = Vce/VceSat。
          // 单调、处处可导：Vce=0 时输出为 0，Vce 远大于 VceSat 时接近 CTR·If，
          // 于是光敏管在饱和区表现为有限电阻，发射极不会跑到集电极之上。
          // （恒流源会算出 10 V；分段折线在边界来回跳，牛顿迭代不收敛）
          const double vcePos = std::max(vce, 0.0); // 模型在 Vce<0 时按 0 处理
          const double x = vcePos / vceSat;
          const double f = x / (1.0 + x);
          // 导数在 Vce=0 处取右侧值（不是 0）：否则从 0 出发的那一步没有电导，
          // 迭代会在「全电流」和「零电流」之间来回跳
          const double df = 1.0 / ((1.0 + x) * (1.0 + x) * vceSat);
          const double ieqIf = if0 - g * vd;

          addVccs(a, nc, ne, na, nk, ctr * f * g);
          addG(a, nc, ne, ctr * if0 * df + 1e-9);
          // 常数项也用钳到 0 的 Vce：否则 Vce 一旦为负，这一项会变成几安培的注入，
          // 迭代直接发散（CTR 较大时尤其明显）
          addI(b, nc, ne, ctr * f * ieqIf - ctr * if0 * df * vcePos);
          break;
        }

      case ComponentType::Npn:
      case ComponentType::Pnp: {
          // 引脚：0 = 集电极 C，1 = 基极 B，2 = 发射极 E
          // PNP 与 NPN 是镜像：结电压取反后方程相同，端电流再乘回符号
          const double sign = isPType(comp.type) ? -1.0 : 1.0;
          const int nc = n1;
          const int nb = n2;
          const int ne = p.nodeOf(comp.id, 2);
          const double vbe = st.bjtVbe.value(comp.id, 0.0); // 已按 sign 归一化
          const double vbc = st.bjtVbc.value(comp.id, 0.0);
          const BjtOp op = bjtOperating(vbe, vbc, comp.beta, dm.vt);

          // 集电极电流 C→E = alphaF·If(vbe) − Ir(vbc)
          addVccs(a, nc, ne, nb, ne, op.alphaF * op.gf);
          addVccs(a, nc, ne, nb, nc, -op.gr);
          addI(b, nc, ne, sign * (op.alphaF * (op.if0 - op.gf * vbe)
                                  - (op.ir0 - op.gr * vbc)));

          // 基极电流 B→E = (1−alphaF)·If(vbe) + (1−alphaR)·Ir(vbc)
          addVccs(a, nb, ne, nb, ne, (1.0 - op.alphaF) * op.gf);
          addVccs(a, nb, ne, nb, nc, (1.0 - op.alphaR) * op.gr);
          addI(b, nb, ne, sign * ((1.0 - op.alphaF) * (op.if0 - op.gf * vbe)
                                  + (1.0 - op.alphaR) * (op.ir0 - op.gr * vbc)));
          break;
        }

      case ComponentType::Nmos:
      case ComponentType::Pmos: {
          // 引脚：0 = 漏极 D，1 = 栅极 G，2 = 源极 S（栅极电流为 0）
          const int nd = n1;
          const int ng = n2;
          const int ns = p.nodeOf(comp.id, 2);
          const double vgs = st.mosVgs.value(comp.id, 0.0);
          const double vds = st.mosVds.value(comp.id, 0.0);
          const MosOp op = mosSwitchOperating(vgs, vds, comp.vth, comp.rdsOn);

          const double sign = isPType(comp.type) ? -1.0 : 1.0;
          addVccs(a, nd, ns, ng, ns, op.gm);  // 控制 vgs = Vg − Vs
          addVccs(a, nd, ns, nd, ns, op.gds); // 控制 vds = Vd − Vs
          addI(b, nd, ns, sign * (op.id - op.gm * vgs - op.gds * vds));
          break;
        }

      case ComponentType::Igbt: {
          // IGBT 用「栅极像 MOSFET、输出侧带 Vf 压降」的简化模型
          const int nc = n1;
          const int ng = n2;
          const int ne = p.nodeOf(comp.id, 2);
          const double vge = st.mosVgs.value(comp.id, 0.0);
          const double vce = st.mosVds.value(comp.id, 0.0);
          const double vf = std::max(comp.vf, 0.0);
          const MosOp op = mosOperating(vge, vce - vf, comp.vth, comp.k);

          addVccs(a, nc, ne, ng, ne, op.gm);
          addVccs(a, nc, ne, nc, ne, op.gds);
          addI(b, nc, ne, op.id - op.gm * vge - op.gds * (vce - vf));
          break;
        }

      case ComponentType::Ob2362: {
          // 行为级模型（按 OB2362A 数据手册）：
          //   · 内部 65 kHz 振荡器，GATE 每周期按 FB 决定的占空比拉高到约 11 V
          //   · 峰值电流模式：CS 达到限流阈值就关断
          //   · FB 脚：内部 30 kΩ 输入阻抗 + 约 150 µA 偏置电流，开路时约 4.5 V
          //     （对应手册的开环 OLP 阈值 4.4 V），这样没有光耦拉低时能满占空比起机
          //   · VCC 脚：UVLO 17 V 开 / 7.3 V 关（带回差）、工作电流 2.5 mA、
          //     28 V 过压钳位
          const int br = p.branchOfComponent(comp.id);
          if(br < 0)
            break;

          const int nfb = p.nodeOf(comp.id, 1);
          const int ncs = p.nodeOf(comp.id, 3);
          const int nvcc = p.nodeOf(comp.id, 4);

          const double vfb = st.obFb.value(comp.id, 0.0);
          const double vcs = st.obCs.value(comp.id, 0.0);
          const double vcc = st.obVcc.value(comp.id, 0.0);
          const bool uvloOn = st.obUvloOn.value(comp.id, 0.0) > 0.5;

          // FB 脚：30 kΩ 输入阻抗 + 150 µA 偏置
          addG(a, nfb, 0, 1.0 / 30000.0);
          addI(b, 0, nfb, 150e-6);

          // VCC 脚：工作电流 + 28 V 钳位
          addI(b, nvcc, 0, uvloOn ? 2.5e-3 : 0.0);
          if(vcc > 28.0) {
            // I(V) = g·(V − 28) 线性化：I ≈ g·V − g·28
            const double gClamp = 5.0;
            addG(a, nvcc, 0, gClamp);
            addI(b, nvcc, 0, -gClamp * 28.0);
          }

          // GATE：FB 决定占空比，CS 达阈值则提前关断
          const double fsw = comp.frequency > 1.0 ? comp.frequency : 65000.0;
          const double period = 1.0 / fsw;
          const double phase = period > 0.0 ? std::fmod(t, period) / period : 0.0;
          const double dutyMax = std::clamp((vfb - 0.8) / 2.0, 0.0, 0.8);
          const double vlimit = comp.value > 0.01 ? comp.value : 0.72;
          const bool cycleOn = phase < dutyMax && vcs < vlimit;
          const double gate = (uvloOn && cycleOn) ? 11.0 : 0.0;
          addBranch(a, b, p, comp.id, 0.0, gate);
          (void)ncs;
          break;
        }

      case ComponentType::OpAmp: {
          // 三端运放：v_out − Rout·i_out = sat(y)
          //   y 是「内部」输出：一阶极点与压摆率作用在它上面，饱和只发生在它之后。
          //   直流：  y = A0·vd
          //   瞬态：  y = (y_prev + (h/τ)·A0·vd) / (1 + h/τ)，τ = A0/(2π·GBW)
          //   饱和：  sat(y) = mid + half·tanh((y−mid)/half)，处处可导、单调
          const int br = p.branchOfComponent(comp.id);
          if(br < 0)
            break;
          const double a0 = comp.value > 1.0 ? comp.value : 1e5;
          addBranch(a, b, p, comp.id, comp.rout > 0.0 ? comp.rout : 0.0, 0.0);
          const int ib = p.nNodes + br;
          const int inP = p.nodeOf(comp.id, 0);
          const int inM = p.nodeOf(comp.id, 1);

          // 输入电阻：每个输入端对地各一个。跟随器里 +IN 与 −IN 几乎等电位，
          // 差模电阻根本不取电流，只有共模（对地）电阻才会真正加载信号源
          if(comp.rin > 0.0) {
            addG(a, inP, 0, 1.0 / comp.rin);
            addG(a, inM, 0, 1.0 / comp.rin);
          }

          // 压摆率受限：本步输出被钉在「上一步 ± SR·h」上，与 vd 无关
          if(st.opampSlew.contains(comp.id)) {
            // opampSlew 存的就是「输出电压」（已经限速、已经饱和），直接写
            b[size_t(ib)] += st.opampSlew.value(comp.id);
            if(comp.ibias != 0.0) {
              addI(b, inP, 0, comp.ibias);
              addI(b, inM, 0, comp.ibias);
            }
            break;
          }

          // 一阶极点：把 y 写成 vd 的线性函数 y = α·A0·vd + β
          double alpha = 1.0;
          double beta = 0.0;
          if(transient && comp.gbw > 0.0) {
            const double tau = a0 / (2.0 * kPi * comp.gbw);
            const double hOverTau = h / std::max(tau, 1e-18);
            alpha = hOverTau / (1.0 + hOverTau);
            beta = st.opampY.value(comp.id, 0.0) / (1.0 + hOverTau);   // 上一步提交值
          }

          // 电源引脚：输出摆幅由实际电源轨决定，比 vSatHigh/vSatLow 更贴近现实
          // （同一个运放换 ±5 V 供电，摆幅自然变小，不用手改参数）。
          // 轨距用当前迭代解算，第一次迭代还是上一时刻的值，牛顿会收敛过去。
          double vHi = std::max(comp.vSatHigh, comp.vSatLow);
          double vLo = std::min(comp.vSatHigh, comp.vSatLow);
          if(comp.opampPowerPins) {
            const int nVp = p.nodeOf(comp.id, 3);
            const int nVn = p.nodeOf(comp.id, 4);
            // 注意 V− 接地时节点号就是 0，不能拿 "> 0" 当「引脚存在」用
            const double railHi = p.voltage(x, nVp);
            const double railLo = p.voltage(x, nVn);
            const double head = Component::kOpampRailHeadroom;
            if(railHi - railLo > 2.0 * head) {
              vHi = railHi - head;
              vLo = railLo + head;
            }
            // 静态电流：电源轨之间接一条等效电阻（1 mA @15 V ≈ 15 kΩ）。
            // 没有它的话，只接电源、不接负载时 V+ 是浮空节点。
            if(nVp != nVn)
              addG(a, nVp, nVn, 1.0 / 15000.0);
          }

          // 饱和：在上一次迭代的 y 处线性化
          const double mid = 0.5 * (vHi + vLo);
          const double half = std::max(0.5 * (vHi - vLo), 1e-6);
          // 线性化点取「本轮迭代值」与「上一步提交值」的中点：撞轨那一刻
          // 两者可能相差很大，直接取迭代值会让牛顿在两个轨之间反复跳，
          // 各取一半相当于对迭代做阻尼
          // 第一次求解时还没有内部状态：**从摆幅中点起步**，别从 0 起。
          // 模型的约定是「内部 y = 0 对应中点」，若中点不在 0（例如 V+ = 5 V、
          // V− = 0 时中点是 2.5 V），从 0 起步等于一上来就深饱和 —— 斜率趋于 0，
          // 方程退化成「输出跟着输入」，牛顿会在错误解上收敛（实测 4 V 输入
          // 打 5 V 供电的跟随器，输出停在 4 V 而不是 3.5 V）。
          const double yIter = st.opampYIter.value(comp.id, st.opampY.value(comp.id, mid));
          const double yCommit = st.opampY.value(comp.id, mid);
          const double yPrev = 0.5 * (yIter + yCommit);
          const double th = std::tanh((yPrev - mid) / half);
          const double slope = 1.0 - th * th;              // d sat / dy
          const double offset = mid + half * th - slope * yPrev;

          // 支路方程：V(out) − Rout·i − K·(V+ − V−) = slope·β + offset − K·vos
          const double k = slope * alpha * a0;
          if(inP > 0)
            a(ib, inP - 1) -= k;
          if(inM > 0)
            a(ib, inM - 1) += k;
          b[size_t(ib)] += slope * beta + offset - k * comp.vos;

          // 输入偏置电流：两个输入端各自流进器件
          if(comp.ibias != 0.0) {
            addI(b, inP, 0, comp.ibias);
            addI(b, inM, 0, comp.ibias);
          }
          break;
        }
      case ComponentType::Switch:
      case ComponentType::PushButton: {
          const double r = comp.closed ? comp.effectiveSwitchOnResistance()
                           : comp.effectiveSwitchOffResistance();
          addG(a, n1, n2, 1.0 / r);
          break;
        }
      case ComponentType::SpdtSwitch: {
          const int common = p.nodeOf(comp.id, 0);
          const int active = p.nodeOf(comp.id, comp.closed ? 1 : 2);
          const int idle = p.nodeOf(comp.id, comp.closed ? 2 : 1);
          addG(a, common, active, 1.0 / comp.effectiveSwitchOnResistance());
          addG(a, common, idle, 1.0 / comp.effectiveSwitchOffResistance());
          break;
        }
      case ComponentType::DpdtSwitch: {
          // 两刀联动：两组都是闭合时接第 1 掷，否则接第 2 掷
          for(const int base : {0, 3}) {
            const int common = p.nodeOf(comp.id, base);
            const int active = p.nodeOf(comp.id, base + (comp.closed ? 1 : 2));
            const int idle = p.nodeOf(comp.id, base + (comp.closed ? 2 : 1));
            addG(a, common, active, 1.0 / comp.effectiveSwitchOnResistance());
            addG(a, common, idle, 1.0 / comp.effectiveSwitchOffResistance());
          }
          break;
        }
      case ComponentType::Potentiometer: {
          // 三端：左端—滑臂、右端—滑臂各一段，两段之和等于总阻值。
          // 滑到端点时那一段是 0 Ω，用 1 mΩ 兜住（和开关的默认导通电阻一致），
          // 否则矩阵会奇异
          const int wiper = p.nodeOf(comp.id, 2);
          const double total = std::max(comp.value, 1e-3);
          const double left = std::max(total * comp.wiper, 1e-3);
          const double right = std::max(total * (1.0 - comp.wiper), 1e-3);
          addG(a, n1, wiper, 1.0 / left);
          addG(a, n2, wiper, 1.0 / right);
          break;
        }
      case ComponentType::Ground: {
          // 各种地之间默认是**隔离**的：GND 是参考节点，AGND/DGND/PGND/EARTH
          // 各自成网，只通过 1 MΩ 漏电阻接到主地（数值上保证矩阵不奇异，
          // 物理上相当于断路：300 V 下漏电也只有 0.3 mA）。
          // 需要把它们连起来时，直接在画布上拉一根线即可。
          if(comp.groundKind != GroundKind::Gnd)
            addG(a, n1, 0, 1e-6);
          break;
        }
      case ComponentType::MeasureProbe:
      case ComponentType::Probe:
      case ComponentType::DiffProbe:   // 高阻测量：不进矩阵
      case ComponentType::NetLabel:
        break;
    }
  }

  // gmin：每个节点对地加极小电导，避免纯浮空节点导致矩阵奇异
  for(int i = 1; i <= p.nNodes; ++i)
    a(i - 1, i - 1) += 1e-12;
}


// ---------------------------------------------------------------- 交流装配
void assembleAc(const Problem & p, const ElementState & st, double omega, Matrix<Cx> & a,
                std::vector<Cx> & b, const DiodeModel & dm)
{
  for(const Component * cp : p.elements) {
    const Component & comp = *cp;
    const int n1 = p.nodeOf(comp.id, 0);
    const int n2 = p.nodeOf(comp.id, 1);

    switch(comp.type) {
      case ComponentType::LogicGate: {
          // 小信号下门的输出电平是固定的（对交流就是地），只有内阻在矩阵里
          const int outPin = gateInputCount(comp.gateKind);
          const int nout = p.nodeOf(comp.id, outPin);
          addG(a, nout, 0, Cx(1.0 / kGateRout, 0.0));
          break;
        }
      case ComponentType::Resistor:
        addG(a, n1, n2, Cx(1.0 / std::max(comp.value, 1e-9), 0.0));
        break;

      case ComponentType::Vcvs:
      case ComponentType::Ccvs:
      case ComponentType::Vccs:
      case ComponentType::Cccs:
        stampControlledSource(p, comp, a, b);
        break;
      case ComponentType::Capacitor:
        addG(a, n1, n2, Cx(0.0, omega * std::max(comp.value, 1e-15)));
        break;
      case ComponentType::Inductor:
        addBranch(a, b, p, comp.id, Cx(0.0, omega * std::max(comp.value, 1e-12)), Cx(0.0, 0.0));
        break;
      case ComponentType::Relay: {
          // 交流小信号：触点按直流工作点确定的通断状态当电阻，线圈是 R + jωL 串联
          const bool on = st.relayOn.value(comp.id, false);
          const Cx gOn = Cx(1.0 / comp.effectiveSwitchOnResistance(), 0.0);
          const Cx gOff = Cx(1.0 / comp.effectiveSwitchOffResistance(), 0.0);
          for(const RelayContactGroup & g : relayContactGroups(comp.relayKind)) {
            if(g.isSpdt) {
              addG(a, p.nodeOf(comp.id, g.com), p.nodeOf(comp.id, g.no), on ? gOn : gOff);
              addG(a, p.nodeOf(comp.id, g.com), p.nodeOf(comp.id, g.nc), on ? gOff : gOn);
            }
            else {
              const bool closedNow = g.noContact ? on : !on;
              addG(a, p.nodeOf(comp.id, g.pinA), p.nodeOf(comp.id, g.pinB), closedNow ? gOn : gOff);
            }
          }
          const double r = std::max(comp.coilResistance, 1e-6);
          const double wL = omega * std::max(comp.coilInductance, 0.0);
          addBranch(a, b, p, comp.id, Cx(r, wL), Cx(0.0, 0.0));
          break;
        }
      case ComponentType::Transformer: {
          const QVector<int> branches = p.windingBranches.value(comp.id);
          const QVector<double> inds = transformerInductances(comp);
          if(branches.size() != inds.size())
            break;
          const QVector<double> polarities = transformerPolarities(comp);
          const int count = inds.size();
          for(int i = 0; i < count; ++i) {
            const int row = p.nNodes + branches.at(i);
            const int a1 = p.branchNodes.at(branches.at(i)).first;
            const int a2 = p.branchNodes.at(branches.at(i)).second;
            if(a1 > 0) a(a1 - 1, row) += Cx(1.0, 0.0);
            if(a2 > 0) a(a2 - 1, row) -= Cx(1.0, 0.0);
            if(a1 > 0) a(row, a1 - 1) += Cx(1.0, 0.0);
            if(a2 > 0) a(row, a2 - 1) -= Cx(1.0, 0.0);
            for(int j = 0; j < count; ++j) {
              const double mij = polarities.at(i) * polarities.at(j)
                                 * std::sqrt(inds.at(i) * inds.at(j));
              a(row, p.nNodes + branches.at(j)) -= Cx(0.0, omega * mij);
            }
            a(row, row) -= Cx(0.1 * inds.at(i) / inds.first(), 0.0);
          }
          break;
        }
      case ComponentType::CurrentTransformer: {
          const QVector<int> branches = p.windingBranches.value(comp.id);
          const QVector<double> inds = transformerInductances(comp);
          if(branches.size() != 2 || inds.size() != 2)
            break;
          const double pol = comp.secondaryInverted ? -1.0 : 1.0;
          const double rs[2] = {0.01, 0.5};
          const double mutual = pol * std::sqrt(inds.at(0) * inds.at(1));
          for(int i = 0; i < 2; ++i) {
            const int row = p.nNodes + branches.at(i);
            const int a1 = p.branchNodes.at(branches.at(i)).first;
            const int a2 = p.branchNodes.at(branches.at(i)).second;
            if(a1 > 0) {
              a(a1 - 1, row) += Cx(1.0, 0.0);
              a(row, a1 - 1) += Cx(1.0, 0.0);
            }
            if(a2 > 0) {
              a(a2 - 1, row) -= Cx(1.0, 0.0);
              a(row, a2 - 1) -= Cx(1.0, 0.0);
            }
            a(row, row) -= Cx(rs[i], 0.0);
            for(int j = 0; j < 2; ++j) {
              const double lij = (i == j) ? inds.at(i) : mutual;
              a(row, p.nNodes + branches.at(j)) -= Cx(0.0, omega * lij);
            }
          }
          break;
        }

      case ComponentType::Ob2362:
        addBranch(a, b, p, comp.id, Cx(0.0, 0.0), Cx(0.0, 0.0));
        break;
      case ComponentType::VoltageSource:
      case ComponentType::SignalGenerator:
        addBranch(a, b, p, comp.id, Cx(0.0, 0.0), Cx(1.0, 0.0));
        break;
      case ComponentType::CurrentProbe:
        addBranch(a, b, p, comp.id, Cx(0.0, 0.0), Cx(0.0, 0.0));
        break;
      case ComponentType::Multimeter:
        // 电压档：10 MΩ 并联；电流档：0 V 支路；电阻档：1 A 测试电流源
        // （交流下源幅度按 1 处理，V/I 的比值即阻抗，dB 读数是 20·log10|Z|）
        switch(comp.multimeterMode) {
          case MultimeterMode::Voltage:
          case MultimeterMode::AcVoltage:
            addG(a, n1, n2, Cx(1.0 / 10e6, 0.0));
            break;
          case MultimeterMode::Current:
          case MultimeterMode::AcCurrent:
            addBranch(a, b, p, comp.id, Cx(0.0, 0.0), Cx(0.0, 0.0));
            break;
          case MultimeterMode::Resistance:
            addI(b, n2, n1, Cx(1.0, 0.0));
            break;
        }
        break;
      case ComponentType::CurrentSource:
        addI(b, n1, n2, Cx(1.0, 0.0));
        break;
      case ComponentType::Diode:
      case ComponentType::Led: {
          const DiodeModel model = diodeModelFor(comp, dm.vt);
          addG(a, n1, n2, Cx(model.conductance(st.diodeV.value(comp.id, 0.6)), 0.0));
          break;
        }
      case ComponentType::Zener: {
          const ZenerModel model = zenerModel(comp, dm.vt);
          addG(a, n1, n2, Cx(model.conductance(st.diodeV.value(comp.id, 0.0)), 0.0));
          break;
        }

      case ComponentType::Tl431: {
          const int nr = n1;
          const int na = n2;
          const int nk = p.nodeOf(comp.id, 2);
          const double vref0 = comp.value > 0.5 ? comp.value : 2.495;
          const double vref = st.tlVref.value(comp.id, 0.0);
          constexpr double kTlGain = 100.0;
          const double g = vref > vref0 ? kTlGain : 0.0;
          addVccs(a, nk, na, nr, na, Cx(g, 0.0));
          addG(a, na, nk, Cx(dm.conductance(st.diodeV.value(comp.id, 0.0)), 0.0));
          break;
        }

      case ComponentType::Optocoupler: {
          const DiodeModel model = ledModel(comp.vf, dm.vt);
          const double vd = st.diodeV.value(comp.id, 0.6);
          const double g = model.conductance(vd);
          const double if0 = model.current(vd);
          const int nc = p.nodeOf(comp.id, 2);
          const int ne = p.nodeOf(comp.id, 3);
          const double ctr = std::max(comp.ctr, 0.0);
          const double vceSat = std::max(comp.vceSat, 1e-3);
          // 饱和收窄必须与瞬态/工作点用同一个函数：Ic = CTR·If·x/(1+x)，
          // x = Vce/VceSat。原来这里用的是 1−exp(−x)，在 x≈1…10 的区间与小信号
          // 增益都差 10–30%（反激环路里就是几十个百分点的幅值偏差），
          // 两边各算一套等于同一个器件有两个模型。
          const double vce = st.optoVce.value(comp.id, 0.0);
          const double vcePos = std::max(vce, 0.0);
          const double x = vcePos / vceSat;
          const double fSmall = x / (1.0 + x);
          const double df = 1.0 / ((1.0 + x) * (1.0 + x) * vceSat);

          addG(a, n1, n2, Cx(g, 0.0));
          addVccs(a, nc, ne, n1, n2, Cx(ctr * fSmall * g, 0.0));
          addG(a, nc, ne, Cx(ctr * if0 * df + 1e-9, 0.0));
          break;
        }
        break;
      case ComponentType::Npn:
      case ComponentType::Pnp: {
          const int nc = n1;
          const int nb = n2;
          const int ne = p.nodeOf(comp.id, 2);
          const double vbe = st.bjtVbe.value(comp.id, 0.0);
          const double vbc = st.bjtVbc.value(comp.id, 0.0);
          const BjtOp op = bjtOperating(vbe, vbc, comp.beta, dm.vt);

          // 交流分析只保留工作点处的小信号跨导
          addVccs(a, nc, ne, nb, ne, Cx(op.alphaF * op.gf, 0.0));
          addVccs(a, nc, ne, nb, nc, Cx(-op.gr, 0.0));
          addVccs(a, nb, ne, nb, ne, Cx((1.0 - op.alphaF) * op.gf, 0.0));
          addVccs(a, nb, ne, nb, nc, Cx((1.0 - op.alphaR) * op.gr, 0.0));
          break;
        }

      case ComponentType::Nmos:
      case ComponentType::Pmos: {
          const int nd = n1;
          const int ng = n2;
          const int ns = p.nodeOf(comp.id, 2);
          const double vgs = st.mosVgs.value(comp.id, 0.0);
          const double vds = st.mosVds.value(comp.id, 0.0);
          const MosOp op = mosSwitchOperating(vgs, vds, comp.vth, comp.rdsOn);

          addVccs(a, nd, ns, ng, ns, Cx(op.gm, 0.0));
          addVccs(a, nd, ns, nd, ns, Cx(op.gds, 0.0));
          break;
        }

      case ComponentType::Igbt: {
          const int nc = n1;
          const int ng = n2;
          const int ne = p.nodeOf(comp.id, 2);
          const double vge = st.mosVgs.value(comp.id, 0.0);
          const double vce = st.mosVds.value(comp.id, 0.0);
          const double vf = std::max(comp.vf, 0.0);
          const MosOp op = mosOperating(vge, vce - vf, comp.vth, comp.k);

          addVccs(a, nc, ne, ng, ne, Cx(op.gm, 0.0));
          addVccs(a, nc, ne, nc, ne, Cx(op.gds, 0.0));
          break;
        }

      case ComponentType::OpAmp: {
          const int br = p.branchOfComponent(comp.id);
          if(br < 0)
            break;
          const double a0 = comp.value > 1.0 ? comp.value : 1e5;
          // 主极点：A(jω) = A0 / (1 + jω/ωp)，ωp = 2π·GBW / A0。
          // 与瞬态那条一阶极点用的是同一个 τ，两边滚降点一致。
          Cx gain(a0, 0.0);
          if(comp.gbw > 0.0) {
            const double wp = 2.0 * kPi * comp.gbw / a0;
            gain = Cx(a0, 0.0) / (Cx(1.0, 0.0) + Cx(0.0, omega / wp));
          }
          addBranch(a, b, p, comp.id,
                    Cx(comp.rout > 0.0 ? comp.rout : 0.0, 0.0), Cx(0.0, 0.0));
          const int ib = p.nNodes + br;
          const int inP = p.nodeOf(comp.id, 0);
          const int inM = p.nodeOf(comp.id, 1);
          if(comp.rin > 0.0) {
            addG(a, inP, 0, Cx(1.0 / comp.rin, 0.0));
            addG(a, inM, 0, Cx(1.0 / comp.rin, 0.0));
          }
          if(inP > 0)
            a(ib, inP - 1) -= gain;
          if(inM > 0)
            a(ib, inM - 1) += gain;
          break;
        }
      case ComponentType::Switch:
      case ComponentType::PushButton:
        addG(a, n1, n2, Cx(1.0 / (comp.closed ? comp.effectiveSwitchOnResistance()
                                  : comp.effectiveSwitchOffResistance()), 0.0));
        break;
      case ComponentType::SpdtSwitch: {
          const int common = p.nodeOf(comp.id, 0);
          const int active = p.nodeOf(comp.id, comp.closed ? 1 : 2);
          const int idle = p.nodeOf(comp.id, comp.closed ? 2 : 1);
          addG(a, common, active, Cx(1.0 / comp.effectiveSwitchOnResistance(), 0.0));
          addG(a, common, idle, Cx(1.0 / comp.effectiveSwitchOffResistance(), 0.0));
          break;
        }
      case ComponentType::DpdtSwitch: {
          for(const int base : {0, 3}) {
            const int common = p.nodeOf(comp.id, base);
            const int active = p.nodeOf(comp.id, base + (comp.closed ? 1 : 2));
            const int idle = p.nodeOf(comp.id, base + (comp.closed ? 2 : 1));
            addG(a, common, active, Cx(1.0 / comp.effectiveSwitchOnResistance(), 0.0));
            addG(a, common, idle, Cx(1.0 / comp.effectiveSwitchOffResistance(), 0.0));
          }
          break;
        }
      case ComponentType::Potentiometer: {
          const int wiper = p.nodeOf(comp.id, 2);
          const double total = std::max(comp.value, 1e-3);
          const double left = std::max(total * comp.wiper, 1e-3);
          const double right = std::max(total * (1.0 - comp.wiper), 1e-3);
          addG(a, n1, wiper, Cx(1.0 / left, 0.0));
          addG(a, n2, wiper, Cx(1.0 / right, 0.0));
          break;
        }
      case ComponentType::Ground: {
          // 非主地只通过 1 MΩ 漏电阻接主地（相当于隔离）
          if(comp.groundKind != GroundKind::Gnd)
            addG(a, n1, 0, Cx(1e-6, 0.0));
          break;
        }
      case ComponentType::MeasureProbe:
      case ComponentType::Probe:
      case ComponentType::DiffProbe:
      case ComponentType::NetLabel:
        break;
    }
  }
  for(int i = 1; i <= p.nNodes; ++i)
    a(i - 1, i - 1) += Cx(1e-12, 0.0);
}


} // namespace csm
