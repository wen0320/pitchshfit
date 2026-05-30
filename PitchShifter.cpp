#include "PitchShifter.h"
#include "stb_fft.h"
#include <cmath>
#include <cstring>
#include <algorithm>

#define PI 3.14159265358979323846f

PitchShifter::PitchShifter(int sample_rate, int frame_size, float overlap)
    : sample_rate_(sample_rate), frame_size_(frame_size), overlap_(overlap) {
    hop_size_ = static_cast<int>(frame_size * (1.0f - overlap));
    
    // 初始化所有缓冲区
    input_ringbuf_.resize(frame_size_ + hop_size_, 0.0f);
    output_ringbuf_.resize(frame_size_ + hop_size_, 0.0f);
    phase_prev_.resize(frame_size_ / 2 + 1, 0.0f);
    phase_accum_.resize(frame_size_ / 2 + 1, 0.0f);
    
    init_window();
    init_fft();
}

PitchShifter::~PitchShifter() {
    stb_fft_free(fft_plan_forward_);
    stb_fft_free(fft_plan_inverse_);
}

void PitchShifter::init_window() {
    // 汉宁窗（减少频谱泄漏）
    window_.resize(frame_size_);
    for (int i = 0; i < frame_size_; ++i) {
        window_[i] = 0.5f * (1.0f - cosf(2.0f * PI * i / (frame_size_ - 1)));
    }
}

void PitchShifter::init_fft() {
    fft_in_.resize(frame_size_);
    fft_out_.resize(frame_size_ / 2 + 1);
    fft_plan_forward_ = stb_fft_alloc_real(frame_size_, 0, 0);
    fft_plan_inverse_ = stb_fft_alloc_real(frame_size_, 1, 0);
}

void PitchShifter::reset() {
    std::fill(input_ringbuf_.begin(), input_ringbuf_.end(), 0.0f);
    std::fill(output_ringbuf_.begin(), output_ringbuf_.end(), 0.0f);
    std::fill(phase_prev_.begin(), phase_prev_.end(), 0.0f);
    std::fill(phase_accum_.begin(), phase_accum_.end(), 0.0f);
}

void PitchShifter::process_frame(const float* frame, float* output_frame, float pitch_ratio) {
    // 1. 加窗
    for (int i = 0; i < frame_size_; ++i) {
        fft_in_[i] = frame[i] * window_[i];
    }

    // 2. 正向FFT
    stb_fft_execute(fft_plan_forward_, fft_in_.data(), fft_out_.data());

    // 3. 频域变调 + 相位修正（核心）
    std::vector<std::complex<float>> shifted_spectrum(frame_size_ / 2 + 1, 0.0f);
    float bin_width = static_cast<float>(sample_rate_) / frame_size_;

    for (int i = 0; i <= frame_size_ / 2; ++i) {
        // 计算目标频率bin
        float target_bin = i * pitch_ratio;
        int target_bin_int = static_cast<int>(target_bin);
        
        if (target_bin_int > frame_size_ / 2) continue;

        // 幅度保持不变
        float mag = std::abs(fft_out_[i]);
        
        // 相位修正：保证帧间相位连续
        float phase = std::arg(fft_out_[i]);
        float delta_phase = phase - phase_prev_[i];
        phase_prev_[i] = phase;

        // 解缠绕相位
        delta_phase -= 2.0f * PI * roundf(delta_phase / (2.0f * PI));
        
        // 计算真实频率
        float true_freq = i * bin_width + delta_phase * bin_width / (2.0f * PI * (1.0f - overlap_));
        
        // 累加相位
        phase_accum_[target_bin_int] += 2.0f * PI * true_freq * hop_size_ / sample_rate_;
        
        // 构造新的频谱
        shifted_spectrum[target_bin_int] += std::polar(mag, phase_accum_[target_bin_int]);
    }

    // 4. 反向FFT
    stb_fft_execute(fft_plan_inverse_, shifted_spectrum.data(), output_frame);

    // 5. 归一化 + 加窗
    float norm_factor = 1.0f / (frame_size_ * (1.0f - overlap_) / 2.0f);
    for (int i = 0; i < frame_size_; ++i) {
        output_frame[i] *= window_[i] * norm_factor;
    }
}

void PitchShifter::process_non_streaming(const float* input, float* output, int num_samples, float pitch_ratio) {
    reset();
    std::fill(output, output + num_samples, 0.0f);

    // 逐帧处理
    for (int i = 0; i < num_samples; i += hop_size_) {
        int frame_start = i;
        int frame_end = std::min(frame_start + frame_size_, num_samples);
        
        // 填充帧（不足部分补0）
        std::vector<float> frame(frame_size_, 0.0f);
        for (int j = frame_start; j < frame_end; ++j) {
            frame[j - frame_start] = input[j];
        }

        // 处理帧
        std::vector<float> output_frame(frame_size_);
        process_frame(frame.data(), output_frame.data(), pitch_ratio);

        // 重叠相加
        for (int j = 0; j < frame_size_ && (i + j) < num_samples; ++j) {
            output[i + j] += output_frame[j];
        }
    }
}

void PitchShifter::process_streaming(const float* input, float* output, int block_size, float pitch_ratio) {
    // 1. 将输入块写入环形缓冲区
    std::memmove(input_ringbuf_.data(), input_ringbuf_.data() + block_size, (frame_size_) * sizeof(float));
    std::memcpy(input_ringbuf_.data() + frame_size_, input, block_size * sizeof(float));

    // 2. 处理一帧
    std::vector<float> output_frame(frame_size_);
    process_frame(input_ringbuf_.data(), output_frame.data(), pitch_ratio);

    // 3. 将输出帧写入输出环形缓冲区
    for (int i = 0; i < frame_size_; ++i) {
        output_ringbuf_[i] += output_frame[i];
    }

    // 4. 取出输出块
    std::memcpy(output, output_ringbuf_.data(), block_size * sizeof(float));

    // 5. 滑动输出缓冲区
    std::memmove(output_ringbuf_.data(), output_ringbuf_.data() + block_size, frame_size_ * sizeof(float));
    std::fill(output_ringbuf_.data() + frame_size_, output_ringbuf_.end(), 0.0f);
}