// FFT_pffft — pffft 后端（x86 SSE / ARM NEON / 通用 scalar）
#ifdef PITCHSHIFTER_FFT_PFFFT

#include "pitchshifter/IFFT.h"
#include "pffft.h"
#include <cstdlib>
#include <cstring>

namespace pitchshifter {

class FFT_pffft : public IFFT {
public:
    explicit FFT_pffft(int frame_size)
        : frame_size_(frame_size), setup_(nullptr),
          aligned_in_(nullptr), aligned_out_(nullptr), work_(nullptr) {
        setup_ = pffft_new_setup(frame_size, PFFFT_REAL);
        if (!setup_) return;
        aligned_in_  = (float*)pffft_aligned_malloc(frame_size * sizeof(float));
        aligned_out_ = (float*)pffft_aligned_malloc(frame_size * sizeof(float));
        work_        = (float*)pffft_aligned_malloc(frame_size * sizeof(float));
    }

    ~FFT_pffft() override {
        pffft_destroy_setup(setup_);
        pffft_aligned_free(aligned_in_);
        pffft_aligned_free(aligned_out_);
        pffft_aligned_free(work_);
    }

    void forward(const float* in, std::complex<float>* out) override {
        int N = frame_size_;
        // 拷到对齐缓冲区，再执行正向 FFT（ordered 输出）
        std::memcpy(aligned_in_, in, N * sizeof(float));
        pffft_transform_ordered(setup_, aligned_in_, aligned_out_, work_, PFFFT_FORWARD);

        // 转换 pffft ordered 格式 → 我们的 (N/2+1) 复数格式
        // pffft[0]=DC, pffft[1]=Nyq, pffft[2k][2k+1]=bin_k
        out[0]     = std::complex<float>(aligned_out_[0], 0.0f);      // DC
        out[N / 2] = std::complex<float>(aligned_out_[1], 0.0f);      // Nyquist
        for (int k = 1; k < N / 2; ++k) {
            out[k] = std::complex<float>(aligned_out_[2 * k], aligned_out_[2 * k + 1]);
        }
    }

    void inverse(const std::complex<float>* in, float* out) override {
        int N = frame_size_;
        // 我们的 (N/2+1) 复数格式 → pffft ordered 格式
        aligned_in_[0] = in[0].real();        // DC
        aligned_in_[1] = in[N / 2].real();    // Nyquist
        for (int k = 1; k < N / 2; ++k) {
            aligned_in_[2 * k]     = in[k].real();
            aligned_in_[2 * k + 1] = in[k].imag();
        }
        // 逆向 FFT
        pffft_transform_ordered(setup_, aligned_in_, aligned_out_, work_, PFFFT_BACKWARD);
        // 拷贝输出
        std::memcpy(out, aligned_out_, N * sizeof(float));
    }

    int frame_size() const override { return frame_size_; }

private:
    int frame_size_;
    PFFFT_Setup* setup_;
    float* aligned_in_;
    float* aligned_out_;
    float* work_;
};

IFFT* create_fft(int frame_size) {
    return new FFT_pffft(frame_size);
}

} // namespace pitchshifter

#endif // PITCHSHIFTER_FFT_PFFFT
