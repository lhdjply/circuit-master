#pragma once

#include "sim/Simulator.h"

namespace csm
{

/// 分段平均时实际可用的段数：每段至少保留 2 个采样点
int fourierSegmentCount(int samples, int requested);

/// 把等间隔采样的时域波形转换成单边幅值谱。
/// 每个输入信号返回一条同名频谱：x = 频率 (Hz)（不含 0 Hz），
/// y = 峰值幅值 (dB，相对 1 V / 1 A)，unit = "dB"。
///
/// 每一段先去直流、乘选定的窗并按相干增益归一化，补零到 2 的幂后做基 2 FFT。
/// 分段数 > 1 时按非重叠方式切段，对各段的功率谱取平均后再开方（Welch 平均），
/// 用于压低随机噪声 / 泄漏对频谱的干扰。
QVector<Signal> fourierSpectrum(const QVector<Signal> & timeSignals, double step,
                                FftWindow window = FftWindow::Hann, int segments = 1);

} // namespace csm
