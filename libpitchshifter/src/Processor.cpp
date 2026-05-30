#include "pitchshifter/Processor.h"
#include "pitchshifter/IFFT.h"
#include <cmath>
#include <cstring>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

namespace pitchshifter {

// ============================================================================
// Internal implementation (PIMPL — 隐藏所有细节)
// ============================================================================

class Processor::Impl {
public:
    explicit Impl(const Config& cfg);
    ~Impl();

    void set_pitch_ratio(float r);
    float pitch_ratio() const;
    void process(const float* input, float* output, int num_frames);
    void reset();
    int latency_samples() const;
    void process_offline(const float* input, float* output, int num_frames);

private:
    // ---- 配置 ----
    const Config config_;
    const int num_bins_;          // frame_size/2 + 1

    // ---- FFT ----
    IFFT* fft_;

    // ---- 预分配缓冲区（全部在构造时分配，audio callback 零 heap）----
    // 窗口
    float* window_;
    // 频谱工作区
    std::complex<float>* spectrum_in_;   // num_bins_
    std::complex<float>* spectrum_out_;  // num_bins_
    std::complex<float>* spectrum_tmp_;  // num_bins_ (用于包络分离等)
    // 时域缓冲区
    float* frame_in_;     // frame_size_
    float* frame_out_;    // frame_size_
    // 流式处理环形缓冲区
    float* input_ring_;   // frame_size_ + hop_size_
    float* output_ring_;  // frame_size_ + hop_size_
    // 相位声码器状态
    float* phase_prev_;   // num_bins_
    float* phase_accum_;  // num_bins_
    // 峰值检测（相位锁定）
    int* peak_idx_;       // num_bins_ (峰值归属)
    // 瞬态检测
    float* energy_prev_;  // 上一帧各子带能量
    float* energy_curr_;  // 当前帧各子带能量
    // 抗混叠滤波器状态
    // 4阶 Butterworth = 2级 cascaded biquad (TDF-II)
    // 每级: b0, b1, b2, a1, a2  (a0 归一化 = 1)
    float* aa_b0_;        // 第1级 b0[ch]
    float* aa_b1_;        // 第1级 b1[ch]
    float* aa_b2_;        // 第1级 b2[ch]
    float* aa_b3_;        // 第2级 b0[ch]
    float* aa_b4_;        // 第2级 b1[ch]
    float* aa_b5_;        // 第2级 b2[ch] (新增)
    float* aa_a1_;        // 第1级 a1[ch]
    float* aa_a2_;        // 第1级 a2[ch]
    float* aa_a3_;        // 第2级 a1[ch]
    float* aa_a4_;        // 第2级 a2[ch]
    float* aa_state1_;     // 第1级 TDF-II 状态 (channels * 2: s1, s2)
    float* aa_state2_;     // 第2级 TDF-II 状态 (channels * 2: s1, s2)

    // ---- 归一化 ----
    float norm_factor_;  // per-frame normalization for OLA unity gain

    // ---- 平滑变调 ----
    std::atomic<float> target_ratio_;
    float current_ratio_;
    static constexpr float kRatioSmoothTime = 0.05f; // 50ms

    // ---- 内部方法 ----
    void init_window();
    void init_anti_alias();
    void process_frame(const float* frame, float* output_frame);
    void detect_peaks(const std::complex<float>* spectrum);
    void apply_anti_alias(float* buffer, int len);
    float compute_energy(const float* buf, int len);
    bool detect_transient(const float* frame);
};

// ============================================================================
// 构造 / 析构
// ============================================================================

Processor::Impl::Impl(const Config& cfg)
    : config_(cfg)
    , num_bins_(cfg.frame_size / 2 + 1)
    , target_ratio_(1.0f)
    , current_ratio_(1.0f)
{
    const int N = config_.frame_size;
    const int H = static_cast<int>(N * (1.0f - config_.overlap));
    const int ch = config_.channels;

    // FFT
    fft_ = create_fft(N);

    // 窗口
    window_ = new float[N];
    init_window();

    // 预计算 Hann² COLA 增益 (用于 OLA 归一化)
    // cola_gain = ∑ hann²(i + k*hop) at steady state (position where all frames overlap)
    // 取第一个 hop 区间内任意位置即可，严格 COLA 条件下为常数
    float cola_gain = 0.0f;
    int test_pos = H / 2;  // 取第一个 hop 中点，保证所有重叠帧都贡献
    for (int k = 0; k * H < N; ++k) {
        int idx = test_pos + k * H;
        if (idx < N) cola_gain += window_[idx] * window_[idx];
    }
    // stb_fft roundtrip: r2c→c2r = N/2 → total gain = N/2 * cola_gain
    // → norm_factor = 2 / (N * cola_gain)
    norm_factor_ = 2.0f / (N * cola_gain);

    // 频谱缓冲区
    spectrum_in_  = new std::complex<float>[num_bins_];
    spectrum_out_ = new std::complex<float>[num_bins_];
    spectrum_tmp_ = new std::complex<float>[num_bins_];

    // 时域缓冲区
    frame_in_  = new float[N];
    frame_out_ = new float[N];

    // 环形缓冲区（每个通道）
    input_ring_  = new float[N + H]{};
    output_ring_ = new float[N + H]{};

    // 相位状态
    phase_prev_  = new float[num_bins_]{};
    phase_accum_ = new float[num_bins_]{};

    // 峰值索引
    peak_idx_ = new int[num_bins_]{};

    // 瞬态检测（4 个子带）
    energy_prev_ = new float[4]{};
    energy_curr_ = new float[4]{};

    // 抗混叠滤波器系数（4 阶 Butterworth, 2级 cascaded biquad）
    aa_b0_ = new float[ch];
    aa_b1_ = new float[ch];
    aa_b2_ = new float[ch];
    aa_b3_ = new float[ch];
    aa_b4_ = new float[ch];
    aa_b5_ = new float[ch];
    aa_a1_ = new float[ch];
    aa_a2_ = new float[ch];
    aa_a3_ = new float[ch];
    aa_a4_ = new float[ch];
    aa_state1_ = new float[ch * 2]{};  // 每级2个TDF-II状态
    aa_state2_ = new float[ch * 2]{};
    init_anti_alias();
}

Processor::Impl::~Impl() {
    delete fft_;
    delete[] window_;
    delete[] spectrum_in_;
    delete[] spectrum_out_;
    delete[] spectrum_tmp_;
    delete[] frame_in_;
    delete[] frame_out_;
    delete[] input_ring_;
    delete[] output_ring_;
    delete[] phase_prev_;
    delete[] phase_accum_;
    delete[] peak_idx_;
    delete[] energy_prev_;
    delete[] energy_curr_;
    delete[] aa_b0_;
    delete[] aa_b1_;
    delete[] aa_b2_;
    delete[] aa_b3_;
    delete[] aa_b4_;
    delete[] aa_b5_;
    delete[] aa_a1_;
    delete[] aa_a2_;
    delete[] aa_a3_;
    delete[] aa_a4_;
    delete[] aa_state1_;
    delete[] aa_state2_;
}

// ============================================================================
// 窗口生成
// ============================================================================

void Processor::Impl::init_window() {
    const int N = config_.frame_size;
    for (int i = 0; i < N; ++i) {
        window_[i] = 0.5f * (1.0f - std::cos(2.0f * M_PI * i / (N - 1)));
    }
}

// ============================================================================
// 4 阶 Butterworth 低通滤波器设计（抗混叠用）
// ============================================================================

void Processor::Impl::init_anti_alias() {
    // 4阶 Butterworth LPF = 2级 cascaded 2nd-order biquad (TDF-II)
    // Q values: Q1 = 1/(2*sin(pi/8)) = 0.541196, Q2 = 1/(2*sin(3*pi/8)) = 1.306563
    // Biquad coefficients (RBJ):
    //   b0 = (1-cos)/(2*(1+alpha)), b1 = (1-cos)/(1+alpha), b2 = b0
    //   a1 = -2*cos/(1+alpha), a2 = (1-alpha)/(1+alpha)
    //   where alpha = sin(omega)/(2*Q), omega = 2*pi*fc/fs
    const float fs = static_cast<float>(config_.sample_rate);
    const float fc = fs * 0.45f;
    const float omega = 2.0f * M_PI * fc / fs;
    const float s = std::sin(omega);
    const float c = std::cos(omega);

    // 4th-order Butterworth Q values
    const float Qvals[2] = { 0.541196f, 1.306563f };

    for (int ch = 0; ch < config_.channels; ++ch) {
        for (int stage = 0; stage < 2; ++stage) {
            float Q = Qvals[stage];
            float alpha = s / (2.0f * Q);
            float inv_denom = 1.0f / (1.0f + alpha);
            float b1 = (1.0f - c) * inv_denom;
            float b0 = 0.5f * b1;
            float a1 = 2.0f * c * inv_denom;
            float a2 = (1.0f - alpha) * inv_denom;

            if (stage == 0) {
                aa_b0_[ch] = b1;  aa_b1_[ch] = b0;  aa_b2_[ch] = b1;
                aa_a1_[ch] = a1;  aa_a2_[ch] = a2;
            } else {
                aa_b3_[ch] = b1;  aa_b4_[ch] = b0;  aa_b5_[ch] = b1;
                aa_a3_[ch] = a1;  aa_a4_[ch] = a2;
            }
        }
    }
}

// ============================================================================
// 公共 API
// ============================================================================

void Processor::Impl::set_pitch_ratio(float r) {
    // 钳位到合法范围
    if (r < 0.25f) r = 0.25f;
    if (r > 4.0f) r = 4.0f;
    target_ratio_.store(r, std::memory_order_relaxed);
}

float Processor::Impl::pitch_ratio() const {
    return target_ratio_.load(std::memory_order_relaxed);
}

int Processor::Impl::latency_samples() const {
    return config_.frame_size;
}

void Processor::Impl::reset() {
    const int N = config_.frame_size;
    const int H = static_cast<int>(N * (1.0f - config_.overlap));
    std::memset(input_ring_,  0, (N + H) * sizeof(float));
    std::memset(output_ring_, 0, (N + H) * sizeof(float));
    std::memset(phase_prev_,  0, num_bins_ * sizeof(float));
    std::memset(phase_accum_, 0, num_bins_ * sizeof(float));
    std::memset(peak_idx_,    0, num_bins_ * sizeof(int));
    std::memset(energy_prev_, 0, 4 * sizeof(float));
    std::memset(energy_curr_, 0, 4 * sizeof(float));
    std::memset(aa_state1_,   0, config_.channels * 2 * sizeof(float));
    std::memset(aa_state2_,   0, config_.channels * 2 * sizeof(float));
    current_ratio_ = 1.0f;
}

// ============================================================================
// 峰值检测 — 用于相位锁定
// 找到频谱中所有局部极大值，标记其影响范围
// ============================================================================

void Processor::Impl::detect_peaks(const std::complex<float>* spectrum) {
    if (!config_.phase_locking) {
        // 不启用相位锁定时，每个 bin 独立
        for (int i = 0; i < num_bins_; ++i) {
            peak_idx_[i] = i;
        }
        return;
    }

    // 初始化
    for (int i = 0; i < num_bins_; ++i) {
        peak_idx_[i] = -1;
    }

    // 检测局部峰值
    float prev_mag = std::abs(spectrum[0]);
    float curr_mag = std::abs(spectrum[1]);
    for (int i = 1; i < num_bins_ - 1; ++i) {
        float next_mag = std::abs(spectrum[i + 1]);
        if (curr_mag > prev_mag && curr_mag > next_mag) {
            // 找到峰值
            int peak = i;
            peak_idx_[peak] = peak;

            // 向左扩展到半峰宽
            float threshold = curr_mag * 0.5f;
            for (int j = i - 1; j >= 0; --j) {
                if (std::abs(spectrum[j]) < threshold) break;
                peak_idx_[j] = peak;
            }
            // 向右扩展
            for (int j = i + 1; j < num_bins_; ++j) {
                if (std::abs(spectrum[j]) < threshold) break;
                peak_idx_[j] = peak;
            }
        }
        prev_mag = curr_mag;
        curr_mag = next_mag;
    }

    // 未分配到峰值的 bin 保持独立
    for (int i = 0; i < num_bins_; ++i) {
        if (peak_idx_[i] == -1) {
            peak_idx_[i] = i;
        }
    }
}

// ============================================================================
// 能量计算
// ============================================================================

float Processor::Impl::compute_energy(const float* buf, int len) {
    float energy = 0.0f;
    for (int i = 0; i < len; ++i) {
        energy += buf[i] * buf[i];
    }
    return energy;
}

// ============================================================================
// 瞬态检测
// 将帧分为 4 个子带，检测能量突变
// 返回 true 表示当前帧包含瞬态
// ============================================================================

bool Processor::Impl::detect_transient(const float* frame) {
    if (!config_.transient_protection) return false;

    const int N = config_.frame_size;
    const int subband_size = N / 4;

    for (int b = 0; b < 4; ++b) {
        energy_curr_[b] = compute_energy(frame + b * subband_size, subband_size);
    }

    bool is_transient = false;
    for (int b = 0; b < 4; ++b) {
        if (energy_prev_[b] > 1e-10f) {
            float ratio = energy_curr_[b] / energy_prev_[b];
            if (ratio > 4.0f || ratio < 0.25f) {
                is_transient = true;
                break;
            }
        }
    }

    // 更新历史
    for (int b = 0; b < 4; ++b) {
        energy_prev_[b] = energy_curr_[b];
    }

    return is_transient;
}

// ============================================================================
// 抗混叠滤波 — 应用于输入帧
// ============================================================================

void Processor::Impl::apply_anti_alias(float* buffer, int len) {
    if (!config_.anti_alias) return;

    // 2级 cascaded biquad (TDF-II) → 整体4阶 Butterworth LPF
    // TDF-II for one biquad stage:
    //   y = b0*x + d1
    //   d1 = b1*x - a1*y + d2
    //   d2 = b2*x - a2*y
    for (int ch = 0; ch < config_.channels; ++ch) {
        float b0_1 = aa_b1_[ch];  // stage 1 b0
        float b1_1 = aa_b0_[ch];  // stage 1 b1
        float b2_1 = aa_b2_[ch];  // stage 1 b2
        float a1_1 = aa_a1_[ch];  // stage 1 a1
        float a2_1 = aa_a2_[ch];  // stage 1 a2
        float d1_1 = aa_state1_[ch * 2 + 0];
        float d2_1 = aa_state1_[ch * 2 + 1];

        float b0_2 = aa_b4_[ch];  // stage 2 b0
        float b1_2 = aa_b3_[ch];  // stage 2 b1
        float b2_2 = aa_b5_[ch];  // stage 2 b2
        float a1_2 = aa_a3_[ch];  // stage 2 a1
        float a2_2 = aa_a4_[ch];  // stage 2 a2
        float d1_2 = aa_state2_[ch * 2 + 0];
        float d2_2 = aa_state2_[ch * 2 + 1];

        int offset = ch;
        int stride = config_.channels;

        for (int i = 0; i < len; ++i) {
            float x = buffer[offset + i * stride];

            // Stage 1
            float y = b0_1 * x + d1_1;
            d1_1 = b1_1 * x - a1_1 * y + d2_1;
            d2_1 = b2_1 * x - a2_1 * y;

            // Stage 2
            float z = b0_2 * y + d1_2;
            d1_2 = b1_2 * y - a1_2 * z + d2_2;
            d2_2 = b2_2 * y - a2_2 * z;

            buffer[offset + i * stride] = z;
        }

        aa_state1_[ch * 2 + 0] = d1_1;
        aa_state1_[ch * 2 + 1] = d2_1;
        aa_state2_[ch * 2 + 0] = d1_2;
        aa_state2_[ch * 2 + 1] = d2_2;
    }
}

// ============================================================================
// 核心处理 — 一帧的相位声码器变调
// 注意：此函数完全无堆分配
// ============================================================================

void Processor::Impl::process_frame(const float* frame, float* output_frame) {
    const int N = config_.frame_size;
    const int half_N = N / 2;
    const float overlap = config_.overlap;
    const int hop = static_cast<int>(N * (1.0f - overlap));
    const float fs = static_cast<float>(config_.sample_rate);
    const float bin_width = fs / N;

    // 读取当前目标 ratio（无锁 atomic）
    float pitch_ratio = target_ratio_.load(std::memory_order_relaxed);

    // 平滑插值消除 zipper noise
    // 用一阶低通: current = current + (target - current) * alpha
    float alpha = 1.0f - std::exp(-1.0f / (kRatioSmoothTime * fs / hop));
    if (alpha > 1.0f) alpha = 1.0f;
    current_ratio_ += (pitch_ratio - current_ratio_) * alpha;

    // ---- 1. 瞬态检测 ----
    bool is_transient = detect_transient(frame);

    // 瞬态帧使用更小的重叠（减少 smear）
    float effective_overlap = overlap;
    if (is_transient) {
        effective_overlap = 0.25f; // 减小到 25% 重叠保护瞬态
    }

    // ---- 2. 加窗并拷贝到 FFT 输入 ----
    for (int i = 0; i < N; ++i) {
        frame_in_[i] = frame[i] * window_[i];
    }

    // ---- 3. 抗混叠滤波（上变调前低通）----
    if (config_.anti_alias && current_ratio_ > 1.0f) {
        apply_anti_alias(frame_in_, N);
    }

    // ---- 4. 正向 FFT ----
    fft_->forward(frame_in_, spectrum_in_);

    // ---- 5. 频谱包络保留（cepstrum 方法）----
    if (config_.envelope_preservation) {
        // 计算对数幅度谱
        for (int i = 0; i < num_bins_; ++i) {
            float mag = std::abs(spectrum_in_[i]);
            if (mag < 1e-10f) mag = 1e-10f;
            spectrum_tmp_[i] = std::complex<float>(std::log(mag), 0.0f);
        }

        // IFFT 得到 cepstrum (使用实部，包络在低 quefrency)
        fft_->inverse(spectrum_tmp_, frame_out_);

        // 低通 lifter: 只保留前 20 个 quefrency bin（对应频谱包络）
        const int lifter_cutoff = 20;
        for (int i = lifter_cutoff; i < N; ++i) {
            frame_out_[i] = 0.0f;
        }

        // FFT 得到平滑频谱包络
        fft_->forward(frame_out_, spectrum_tmp_);

        // 保存频谱包络（存到 frame_in_，forward FFT 后不再需要它）
        // 并除以包络得到激励信号
        for (int i = 0; i < num_bins_; ++i) {
            float mag = std::abs(spectrum_in_[i]);
            float env = std::exp(spectrum_tmp_[i].real());
            if (env < 1e-10f) env = 1e-10f;
            // 保存包络幅值供后续回乘
            frame_in_[i] = env;
            float exc_mag = mag / env;
            if (exc_mag > 1e3f) exc_mag = 1e3f; // clamp
            float phase = std::arg(spectrum_in_[i]);
            spectrum_tmp_[i] = std::polar(exc_mag, phase);
        }
    }

    // ---- 6. 峰值检测（用于相位锁定）----
    const std::complex<float>* work_spec = config_.envelope_preservation ? spectrum_tmp_ : spectrum_in_;
    detect_peaks(work_spec);

    // ---- 7. 频率域变调 + 相位修正 + 线性 bin 插值 ----
    // 清零输出频谱
    for (int i = 0; i < num_bins_; ++i) {
        spectrum_out_[i] = std::complex<float>(0.0f, 0.0f);
    }

    const float phase_scale = 2.0f * M_PI * hop / fs;

    // 第一遍：计算瞬时频率，更新 phase_prev_ 和 phase_accum_
    // 使用 heterodyne 方法：先减期望相位推进，再对偏差解包裹
    // 相位锁定时：只有峰值 bin 更新 phase_accum_，成员 bin 只读取
    for (int i = 0; i < num_bins_; ++i) {
        float phase = std::arg(work_spec[i]);

        // 当前 bin 在 hop 期间的期望相位推进
        float expected_advance = 2.0f * M_PI * i * static_cast<float>(hop) / static_cast<float>(N);

        // 实际相位差（含多圈）
        float raw_delta = phase - phase_prev_[i];
        phase_prev_[i] = phase;

        // 偏差 = (实际差 - 期望差)，解包裹到 [-π, π]
        float deviation = raw_delta - expected_advance;
        while (deviation > M_PI)   deviation -= 2.0f * M_PI;
        while (deviation < -M_PI)  deviation += 2.0f * M_PI;

        // 瞬时频率 = bin中心频率 + 频率偏差
        // deviation / (2π*hop/fs) = 频率偏差（Hz）
        float true_freq = i * bin_width + deviation * bin_width / (2.0f * M_PI * (1.0f - effective_overlap));

        // 相位锁定：只对峰值 bin 做累加
        // 累加速率乘以变调比，使目标频率 = 源频率 × ratio
        if (config_.phase_locking) {
            if (peak_idx_[i] == i) {
                // 这是峰值 bin，更新自己的累加器
                phase_accum_[i] += true_freq * phase_scale * current_ratio_;
            }
            // else: 成员 bin 不更新累加器，后续使用峰值的累加相位
        } else {
            // 无相位锁定：每个 bin 独立
            phase_accum_[i] += true_freq * phase_scale * current_ratio_;
        }
    }

    // 第二遍：将源 bin 映射到目标频谱
    for (int i = 0; i < num_bins_; ++i) {
        float mag = std::abs(work_spec[i]);
        if (mag < 1e-12f) continue;

        float target_bin_f = i * current_ratio_;
        int target_bin = static_cast<int>(target_bin_f);
        float frac = target_bin_f - target_bin;

        if (target_bin > half_N) continue;
        if (target_bin < 0) continue;

        // 获取相位（锁定时使用峰值 bin 的累加相位）
        int phase_idx = (config_.phase_locking) ? peak_idx_[i] : i;
        float accum_phase = phase_accum_[phase_idx];

        // 线性插值分配到两个相邻 bin
        if (config_.spectral_interpolation && target_bin < half_N) {
            spectrum_out_[target_bin] += std::polar(mag * (1.0f - frac), accum_phase);
            if (target_bin + 1 <= half_N) {
                spectrum_out_[target_bin + 1] += std::polar(mag * frac, accum_phase);
            }
        } else {
            spectrum_out_[target_bin] += std::polar(mag, accum_phase);
        }
    }

    // ---- 7.5 重新应用频谱包络（包络保留模式）----
    if (config_.envelope_preservation) {
        const float inv_ratio = 1.0f / current_ratio_;
        for (int j = 0; j < num_bins_; ++j) {
            // 输出 bin j 对应源端 bin = j / ratio
            float src_bin = j * inv_ratio;
            int src_lo = static_cast<int>(src_bin);
            int src_hi = src_lo + 1;
            float frac = src_bin - src_lo;

            // 线性插值包络幅度
            float env = 0.0f;
            if (src_lo >= 0 && src_lo < num_bins_) {
                env += (1.0f - frac) * frame_in_[src_lo];
            }
            if (src_hi >= 0 && src_hi < num_bins_) {
                env += frac * frame_in_[src_hi];
            }

            // 将包络乘回激励信号
            spectrum_out_[j] *= env;
        }
    }

    // ---- 8. 逆向 FFT ----
    fft_->inverse(spectrum_out_, frame_out_);

    // ---- 9. 归一化 + 加窗（OLA）----
    // stb_fft roundtrip: r2c→c2r = N/2
    // Hann² OLA → cola_gain (precomputed, e.g. 1.5 for 75% overlap)
    // Per-frame norm = 2 / (N * cola_gain) = norm_factor_
    for (int i = 0; i < N; ++i) {
        frame_out_[i] *= window_[i] * norm_factor_;
    }

    // 复制到输出
    std::memcpy(output_frame, frame_out_, N * sizeof(float));
}

// ============================================================================
// 流式处理（实时）
// ============================================================================

void Processor::Impl::process(const float* input, float* output, int num_frames) {
    // 目前仅支持单声道
    // 注意：此函数内部无任何堆分配
    const int N = config_.frame_size;
    const int hop = static_cast<int>(N * (1.0f - config_.overlap));

    // 对于实时处理的简化：要求 block_size == hop_size
    // 如果不是，需要更复杂的逻辑
    int block_size = num_frames;

    // 1. 滑动输入环形缓冲区，追加新数据
    std::memmove(input_ring_, input_ring_ + block_size, N * sizeof(float));
    std::memcpy(input_ring_ + N, input, block_size * sizeof(float));

    // 2. 处理一帧
    float* frame_out = frame_out_;
    process_frame(input_ring_, frame_out_);

    // 3. OLA 到输出环形缓冲区
    for (int i = 0; i < N; ++i) {
        output_ring_[i] += frame_out[i];
    }

    // 4. 读取 block_size 个输出采样
    std::memcpy(output, output_ring_, block_size * sizeof(float));

    // 5. 滑动输出环形缓冲区
    std::memmove(output_ring_, output_ring_ + block_size, N * sizeof(float));
    std::memset(output_ring_ + N, 0, block_size * sizeof(float));
}

// ============================================================================
// 离线处理
// ============================================================================

void Processor::Impl::process_offline(const float* input, float* output, int num_samples) {
    reset();
    std::memset(output, 0, num_samples * sizeof(float));

    const int N = config_.frame_size;
    const int hop = static_cast<int>(N * (1.0f - config_.overlap));

    for (int pos = 0; pos < num_samples; pos += hop) {
        // 提取当前帧（末尾补零）
        std::memset(frame_in_, 0, N * sizeof(float));
        int copy_len = std::min(N, num_samples - pos);
        std::memcpy(frame_in_, input + pos, copy_len * sizeof(float));

        // 处理
        process_frame(frame_in_, frame_out_);

        // OLA
        for (int j = 0; j < N && (pos + j) < num_samples; ++j) {
            output[pos + j] += frame_out_[j];
        }
    }
}

// ============================================================================
// Processor 外层包装
// ============================================================================

Processor::Processor(const Config& config)
    : impl_(new Impl(config))
{}

Processor::~Processor() {
    delete impl_;
}

void Processor::set_pitch_ratio(float ratio) { impl_->set_pitch_ratio(ratio); }
float Processor::pitch_ratio() const { return impl_->pitch_ratio(); }
void Processor::process(const float* input, float* output, int num_frames) { impl_->process(input, output, num_frames); }
void Processor::reset() { impl_->reset(); }
int Processor::latency_samples() const { return impl_->latency_samples(); }
void Processor::process_offline(const float* input, float* output, int num_frames) { impl_->process_offline(input, output, num_frames); }

} // namespace pitchshifter
