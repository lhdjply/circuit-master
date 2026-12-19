#include "sim/DeviceModels.h"

#include <algorithm>
#include <cmath>

namespace csm
{

/// 发光二极管模型：由「额定电流下的正向压降」反推饱和电流。
/// 取 n = 2（LED 的典型发射系数），20 mA 时压降正好等于 Vf。
constexpr double kLedRatedCurrent = 0.02;
constexpr double kLedEmission = 2.0;
/// 普通二极管：按 20 mA 时的压降标定，发射系数取 1N4148 的典型值
constexpr double kDiodeRatedCurrent = 0.02;
constexpr double kPnEmission = 1.752;

DiodeModel ledModel(double vf, double vt)
{
  DiodeModel dm;
  dm.emission = kLedEmission;
  dm.vt = vt;
  dm.vmax = std::max(4.0, vf + 1.5); // 给指数项留够余量
  const double nvt = dm.nvt();
  const double target = std::max(vf, 0.8);
  dm.is = kLedRatedCurrent / (std::exp(target / nvt) - 1.0);
  return dm;
}

/// 普通二极管模型：同样由「额定电流下的正向压降」反推饱和电流。
/// 发射系数沿用 1N4148 的 1.752，所以只改压降时 I-V 斜率不变、只是整条曲线平移。
/// vmax 只比 vf 高 0.2 V：指数项要留余量让牛顿迭代有落点，但放太宽
/// （比如 4 V）会让它在振荡时算出天文数字的电流。
DiodeModel pnModel(double vf, double vt)
{
  DiodeModel dm;
  dm.emission = kPnEmission;
  dm.vt = vt;
  const double target = std::clamp(vf, 0.05, 100.0);
  dm.vmax = std::max(0.9, target + 0.2);
  const double nvt = dm.nvt();
  dm.is = kDiodeRatedCurrent / (std::exp(target / nvt) - 1.0);
  return dm;
}

ZenerModel zenerModel(const Component & comp, double vt)
{
  ZenerModel m;
  m.fwd = pnModel(comp.vf, vt);
  m.rev = pnModel(std::max(comp.value, 0.5), vt);
  return m;
}

DiodeModel diodeModelFor(const Component & comp, double vt)
{
  if(comp.type == ComponentType::Diode)
    return pnModel(comp.vf, vt);
  return ledModel(comp.vf, vt);
}

/// NPN 的 Ebers-Moll 方程与线性化系数
BjtOp bjtOperating(double vbe, double vbc, double beta, double vt)
{
  BjtOp op;
  const double safeBeta = std::max(beta, 1.0);
  op.alphaF = safeBeta / (1.0 + safeBeta);
  op.alphaR = 0.5;

  // 结电压限幅：和二极管一样，避免 exp 溢出
  const double vbeL = std::max(-5.0, std::min(vbe, 0.9));
  const double vbcL = std::max(-5.0, std::min(vbc, 0.9));

  op.if0 = kBjtIs * (std::exp(vbeL / vt) - 1.0);
  op.ir0 = kBjtIs * (std::exp(vbcL / vt) - 1.0);
  op.gf = kBjtIs * std::exp(vbeL / vt) / vt;
  op.gr = kBjtIs * std::exp(vbcL / vt) / vt;

  op.ic = op.alphaF * op.if0 - op.ir0;
  op.ib = (1.0 - op.alphaF) * op.if0 + (1.0 - op.alphaR) * op.ir0;
  return op;
}

/// 增强型 N 沟道 MOSFET 的 level-1（平方律）模型
MosOp mosOperating(double vgs, double vds, double vth, double k)
{
  MosOp op;
  const double vov = vgs - vth; // 过驱动电压

  if(vov <= 0.0) {
    // 截止区：只留一点点漏电导，帮牛顿迭代收敛
    op.id = 0.0;
    op.gm = 0.0;
    op.gds = kMosGmin;
    return op;
  }

  if(vds < vov) {
    // 线性区
    op.id = k * (vov * vds - 0.5 * vds * vds);
    op.gm = k * vds;
    op.gds = k * (vov - vds);
  }
  else {
    // 饱和区
    op.id = 0.5 * k * vov * vov;
    op.gm = k * vov;
    op.gds = 0.0;
  }
  op.gds += kMosGmin;
  return op;
}

/// 功率 MOSFET 的开关模型：栅极过驱动后按 Rds(on) 导通。
/// 栅极电压在 Vth 附近用 smoothstep 平滑过渡，避免硬开关在牛顿迭代里跳变。
MosOp mosSwitchOperating(double vgs, double vds, double vth, double rdsOn)
{
  MosOp op;
  const double vov = vgs - vth;
  const double gOff = kMosGmin;
  const double gOn = 1.0 / std::max(rdsOn, 1e-9);
  const double vOn = 0.5; // 栅极过驱动过渡宽度 (V)

  double s = 0.0;
  double ds = 0.0;
  if(vov >= vOn) {
    s = 1.0;
  }
  else if(vov > 0.0) {
    const double t = vov / vOn;
    s = t * t * (3.0 - 2.0 * t);
    ds = 6.0 * t * (1.0 - t) / vOn;
  }

  const double g = gOff + (gOn - gOff) * s;
  op.id = g * vds;
  op.gds = g;
  op.gm = (gOn - gOff) * ds * vds;
  return op;
}

/// 结电压限幅。vmax 是最终允许的上限：硅二极管约 0.9 V，
/// LED 的正向压降能到 2~3 V，必须放宽，否则状态永远上不去、迭代不收敛。
double pnjlim(double vnew, double vold, double vt, double vcrit, double vmax)
{
  if(!std::isfinite(vnew))
    return vold;
  if(vnew > vcrit && std::abs(vnew - vold) > 2.0 * vt) {
    if(vold > 0.0) {
      const double arg = 1.0 + (vnew - vold) / vt;
      vnew = arg > 0.0 ? vold + vt * std::log(arg) : vcrit;
    }
    else {
      vnew = vt * std::log(std::max(vnew / vt, 1e-12));
    }
  }
  return std::max(-5.0, std::min(vnew, vmax));
}


} // namespace csm
