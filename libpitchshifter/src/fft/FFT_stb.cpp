#include "pitchshifter/IFFT.h"
#define STB_FFT_IMPLEMENTAION
#include "stb_fft.h"
#include <cstdlib>
#include <cstring>
#include <new>

namespace pitchshifter {

class FFT_stb : public IFFT {
public:
    explicit FFT_stb(int frame_size)
        : frame_size_(frame_size), plan_mem_(nullptr), plan_(nullptr) {
        if (frame_size <= 0) return;

        // stb_fft 两阶段分配: 先查询内存大小, 再初始化
        int mem_needed = stb_fft_real_plan_dft_1d(frame_size, nullptr);
        if (mem_needed <= 0) return;

        plan_mem_ = malloc(mem_needed);
        if (!plan_mem_) return;

        plan_ = new(plan_mem_) stb_fft_real_plan;
        stb_fft_real_plan_dft_1d(frame_size, plan_);
    }

    ~FFT_stb() override {
        plan_ = nullptr;
        free(plan_mem_);
    }

    void forward(const float* in, std::complex<float>* out) override {
        stb_fft_r2c_exec(plan_, in, reinterpret_cast<cmplx*>(out));
    }

    void inverse(const std::complex<float>* in, float* out) override {
        stb_fft_c2r_exec(plan_, reinterpret_cast<const cmplx*>(in), out);
    }

    int frame_size() const override { return frame_size_; }

private:
    int frame_size_;
    void* plan_mem_;
    stb_fft_real_plan* plan_;
};

IFFT* create_fft(int frame_size) {
    return new FFT_stb(frame_size);
}

} // namespace pitchshifter
