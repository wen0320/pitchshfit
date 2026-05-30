// FFT_vDSP — Apple Accelerate 后端（仅 macOS/iOS）
#ifdef PITCHSHIFTER_FFT_VDSP

#include "pitchshifter/IFFT.h"
#include <Accelerate/Accelerate.h>
#include <cstring>

namespace pitchshifter {

class FFT_vDSP : public IFFT {
public:
    explicit FFT_vDSP(int frame_size)
        : frame_size_(frame_size), setup_(nullptr) {
        int log2n = 0;
        int n = frame_size;
        while (n > 1) { n >>= 1; ++log2n; }
        setup_ = vDSP_create_fftsetup(log2n, kFFTRadix2);
        split_.realp = nullptr;
        split_.imagp = nullptr;
        if (setup_) {
            real_buf_ = new float[frame_size_];
            imag_buf_ = new float[frame_size_];
            split_.realp = real_buf_;
            split_.imagp = imag_buf_;
        }
    }

    ~FFT_vDSP() override {
        if (setup_) vDSP_destroy_fftsetup(setup_);
        delete[] real_buf_;
        delete[] imag_buf_;
    }

    void forward(const float* in, std::complex<float>* out) override {
        // 将实数输入转为 DSPSplitComplex
        std::memcpy(real_buf_, in, frame_size_ * sizeof(float));
        vDSP_ctoz(reinterpret_cast<const DSPComplex*>(in), 2, &split_, 1, frame_size_ / 2);
        // 执行正向 FFT
        vDSP_fft_zrip(setup_, &split_, 1, frame_size_ / 2, kFFTDirection_Forward);
        // 转换为复数输出 (N/2+1 bins)
        out[0] = std::complex<float>(split_.realp[0], 0.0f);
        for (int i = 1; i < frame_size_ / 2; ++i) {
            out[i] = std::complex<float>(split_.realp[i], split_.imagp[i]);
        }
        out[frame_size_ / 2] = std::complex<float>(split_.realp[frame_size_ / 2], 0.0f);
    }

    void inverse(const std::complex<float>* in, float* out) override {
        // 复数输入 转 DSPSplitComplex
        split_.realp[0] = in[0].real();
        split_.imagp[0] = 0.0f;
        for (int i = 1; i < frame_size_ / 2; ++i) {
            split_.realp[i] = in[i].real();
            split_.imagp[i] = in[i].imag();
        }
        split_.realp[frame_size_ / 2] = in[frame_size_ / 2].real();
        split_.imagp[frame_size_ / 2] = 0.0f;
        // 执行逆向 FFT
        vDSP_fft_zrip(setup_, &split_, 1, frame_size_ / 2, kFFTDirection_Inverse);
        // 交错输出
        vDSP_ztoc(&split_, 1, reinterpret_cast<DSPComplex*>(out), 2, frame_size_ / 2);
    }

    int frame_size() const override { return frame_size_; }

private:
    int frame_size_;
    FFTSetup setup_;
    DSPSplitComplex split_;
    float* real_buf_ = nullptr;
    float* imag_buf_ = nullptr;
};

IFFT* create_fft(int frame_size) {
    return new FFT_vDSP(frame_size);
}

} // namespace pitchshifter

#endif // PITCHSHIFTER_FFT_VDSP
