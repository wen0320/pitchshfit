#ifndef PITCHSHIFTER_IFFT_H
#define PITCHSHIFTER_IFFT_H

#include <complex>

namespace pitchshifter {

// FFT 抽象接口 — 编译期通过宏选择后端
// 所有实现必须是无 heap 分配的（构造时预分配所有内存）
class IFFT {
public:
    virtual ~IFFT() = default;

    // 实部 → 复数频谱（正向 FFT）
    // in:  size = frame_size，实信号
    // out: size = frame_size/2 + 1，复数频谱
    virtual void forward(const float* in, std::complex<float>* out) = 0;

    // 复数频谱 → 实部（逆向 FFT）
    // in:  size = frame_size/2 + 1，复数频谱
    // out: size = frame_size，实信号
    virtual void inverse(const std::complex<float>* in, float* out) = 0;

    virtual int frame_size() const = 0;
};

// 工厂函数 — 根据编译宏创建对应后端
IFFT* create_fft(int frame_size);

} // namespace pitchshifter

#endif // PITCHSHIFTER_IFFT_H
