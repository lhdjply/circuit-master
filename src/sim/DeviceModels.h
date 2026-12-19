#pragma once

#include "core/Component.h"

#include <algorithm>
#include <cmath>

namespace csm
{

constexpr double kBjtIs = 1e-14;   // 三极管饱和电流
constexpr double kMosGmin = 1e-9;  // MOSFET 输出电导下限，避免矩阵奇异

struct DiodeModel {
  double is = 2.52e-9; // 1N4148
  double emission = 1.752; // 发射系数 n
  double vt = 0.025865;   // 热电压
  double vmax = 0.9;      // 指数项的电压上限（LED 要放宽）

  double nvt() const
  {
    return emission * vt;
  }
  double vcrit() const
  {
    return nvt() * std::log(nvt() / (std::sqrt(2.0) * is));
  }

  double current(double v) const
  {
    const double vv = std::max(-5.0, std::min(v, vmax));
    return is * (std::exp(vv / nvt()) - 1.0);
  }

  double conductance(double v) const
  {
    const double vv = std::max(-5.0, std::min(v, vmax));
    return is * std::exp(vv / nvt()) / nvt();
  }
};

/// 稳压二极管：正向是普通 PN 结（压降 vf），反向在 Vz 处击穿。
/// 反向量用一个「从阴极指向阳极、压降恰好是 Vz」的 PN 结来等效 ——
/// 于是 v = −Vz 时它刚开始导通，再往负走电流指数上升。
/// 拐点比真实稳压管软一些（发射系数 1.752），但和二极管共用一套限幅逻辑，
/// 牛顿迭代稳。
struct ZenerModel {
  DiodeModel fwd;   // 正向（阳极 → 阴极）
  DiodeModel rev;   // 反向击穿（阴极 → 阳极），forward drop = Vz

  double current(double v) const
  {
    return fwd.current(v) - rev.current(-v);
  }
  double conductance(double v) const
  {
    return fwd.conductance(v) + rev.conductance(-v);
  }
};

/// 三极管 / MOSFET / IGBT 的工作点：电流 + 线性化后的跨导
struct BjtOp {
  double ic = 0.0;   // 集电极电流（C→E）
  double ib = 0.0;   // 基极电流（B→E）
  double if0 = 0.0;  // 正偏结电流
  double ir0 = 0.0;  // 反偏结电流
  double gf = 0.0;   // dIf/dVbe
  double gr = 0.0;   // dIr/dVbc
  double alphaF = 0.99;
  double alphaR = 0.5;
};

struct MosOp {
  double id = 0.0;  // 漏极电流（D→S）
  double gm = 0.0;  // dId/dVgs
  double gds = 0.0; // dId/dVds
};


/// 发光二极管模型：由「额定电流下的正向压降」反推饱和电流。
/// 取 n = 2（LED 的典型发射系数），20 mA 时压降正好等于 Vf。
DiodeModel ledModel(double vf, double vt);
/// 普通二极管模型：按「额定电流下的正向压降」反推饱和电流。
DiodeModel pnModel(double vf, double vt);
ZenerModel zenerModel(const Component & comp, double vt);
/// 取某个元件的二极管模型：普通二极管按 vf 反推，LED / 光耦用 LED 参数
DiodeModel diodeModelFor(const Component & comp, double vt);
/// NPN 的 Ebers-Moll 方程与线性化系数
BjtOp bjtOperating(double vbe, double vbc, double beta, double vt);
/// 增强型 N 沟道 MOSFET 的 level-1（平方律）模型
MosOp mosOperating(double vgs, double vds, double vth, double k);
/// 功率 MOSFET 的开关模型：按导通电阻 Rds(on) 计算导通电流
MosOp mosSwitchOperating(double vgs, double vds, double vth, double rdsOn);
/// 结电压限幅。vmax 是最终允许的上限：硅二极管约 0.9 V，
/// LED 的正向压降能到 2~3 V，必须放宽，否则状态永远上不去、迭代不收敛。
double pnjlim(double vnew, double vold, double vt, double vcrit, double vmax = 1.0);

} // namespace csm
