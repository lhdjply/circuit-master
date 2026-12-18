#include "sim/Fourier.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>

namespace csm
{

namespace
{

constexpr double kPi = 3.14159265358979323846;

/// 原地基 2 FFT（补零到 2 的幂后调用）
void fft(std::vector<std::complex<double>> & a)
{
  const size_t n = a.size();
  for(size_t i = 1, j = 0; i < n; ++i) {
    size_t bit = n >> 1;
    for(; j & bit; bit >>= 1)
      j ^= bit;
    j ^= bit;
    if(i < j)
      std::swap(a[i], a[j]);
  }
  for(size_t len = 2; len <= n; len <<= 1) {
    const double angle = -2.0 * kPi / double(len);
    const std::complex<double> wLen(std::cos(angle), std::sin(angle));
    for(size_t start = 0; start < n; start += len) {
      std::complex<double> w(1.0, 0.0);
      for(size_t j = 0; j < len / 2; ++j) {
        const std::complex<double> u = a[start + j];
        const std::complex<double> v = a[start + j + len / 2] * w;
        a[start + j] = u + v;
        a[start + j + len / 2] = u - v;
        w *= wLen;
      }
    }
  }
}

/// 周期型窗函数：分母用 length 而不是 length-1，与按整周期做 FFT 的假设一致
double windowCoefficient(FftWindow window, int index, int length)
{
  const double phase = 2.0 * kPi * double(index) / double(length);
  switch(window) {
    case FftWindow::Rectangular:
      return 1.0;
    case FftWindow::Hann:
      return 0.5 - 0.5 * std::cos(phase);
    case FftWindow::Hamming:
      return 0.54 - 0.46 * std::cos(phase);
    case FftWindow::Blackman:
      return 0.42 - 0.5 * std::cos(phase) + 0.08 * std::cos(2.0 * phase);
  }
  return 1.0;
}

int nextPowerOfTwo(int n)
{
  int result = 1;
  while(result < n)
    result <<= 1;
  return result;
}

} // namespace

int fourierSegmentCount(int samples, int requested)
{
  if(samples < 4)
    return 1;
  return std::clamp(requested, 1, samples / 2);
}

QVector<Signal> fourierSpectrum(const QVector<Signal> & timeSignals, double step,
                                FftWindow windowType, int segments)
{
  QVector<Signal> spectra;
  if(timeSignals.isEmpty() || step <= 0.0)
    return spectra;

  int samples = timeSignals.first().y.size();
  for(const Signal & s : timeSignals)
    samples = std::min(samples, int(s.y.size()));
  if(samples < 2)
    return spectra;

  const int segmentCount = fourierSegmentCount(samples, segments);
  const int segmentLength = samples / segmentCount;
  if(segmentLength < 2)
    return spectra;
  const int nfft = nextPowerOfTwo(segmentLength);
  const int half = nfft / 2;

  // 窗与相干增益每段都一样，只算一次
  std::vector<double> window(static_cast<size_t>(segmentLength));
  double windowSum = 0.0;
  for(int i = 0; i < segmentLength; ++i) {
    window[size_t(i)] = windowCoefficient(windowType, i, segmentLength);
    windowSum += window[size_t(i)];
  }
  if(!(windowSum > 0.0))
    return spectra;

  const double binHz = 1.0 / (double(nfft) * step);

  spectra.reserve(timeSignals.size());
  for(const Signal & input : timeSignals) {
    Signal out;
    out.name = input.name;
    out.unit = QStringLiteral("dB");
    out.x.reserve(half);
    out.y.reserve(half);
    std::vector<double> power(size_t(half + 1), 0.0);
    std::vector<std::complex<double>> buf(static_cast<size_t>(nfft));

    for(int seg = 0; seg < segmentCount; ++seg) {
      const int offset = seg * segmentLength;
      // 先算这一段的直流均值（跳过非有限值，比如交流万用表还没攒满窗口时的 NaN）
      double mean = 0.0;
      int finite = 0;
      for(int i = 0; i < segmentLength; ++i) {
        const double value = input.y.at(offset + i);
        if(std::isfinite(value)) {
          mean += value;
          ++finite;
        }
      }
      if(finite > 0)
        mean /= double(finite);

      std::fill(buf.begin(), buf.end(), std::complex<double>(0.0, 0.0));
      for(int i = 0; i < segmentLength; ++i) {
        const double value = input.y.at(offset + i);
        if(std::isfinite(value))
          buf[size_t(i)] = std::complex<double>((value - mean) * window[size_t(i)], 0.0);
      }

      fft(buf);
      for(int k = 1; k <= half; ++k) {
        // 单边谱：除 Nyquist 外幅值要乘 2；窗的相干增益是 windowSum / segmentLength
        const double factor = (k == half) ? 1.0 : 2.0;
        const double amplitude = factor * std::abs(buf[size_t(k)]) / windowSum;
        power[size_t(k)] += amplitude * amplitude;
      }
    }

    for(int k = 1; k <= half; ++k) {
      const double amplitude = std::sqrt(power[size_t(k)] / double(segmentCount));
      out.x.append(double(k) * binHz);
      // 数值底噪按 -180 dB 截断：空白频点若按 1e-30 算会到 -600 dB，
      // 把整张图的 Y 轴拉得太开，谐波反而看不清。
      out.y.append(20.0 * std::log10(std::max(amplitude, 1e-9)));
    }
    spectra.append(out);
  }
  return spectra;
}

} // namespace csm
