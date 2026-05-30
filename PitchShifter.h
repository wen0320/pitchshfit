#ifndef PITCH_SHIFTER_H
#define PITCH_SHIFTER_H

#include <vector>
#include <complex>

class PitchShifter {
public:
    /**
     * @brief 构造变声处理器
     * @param sample_rate 采样率（支持16000/44100/48000）
     * @param frame_size FFT帧大小（推荐1024或2048，必须是2的幂）
     * @param overlap 重叠率（推荐0.75，即4倍重叠，音质最好）
     */
    PitchShifter(int sample_rate = 44100, int frame_size = 1024, float overlap = 0.75f);
    ~PitchShifter();

    /**
     * @brief 非流式处理：一次性处理完整音频
     * @param input 输入音频数据（单声道浮点PCM，范围[-1.0, 1.0]）
     * @param output 输出音频数据（需提前分配足够空间）
     * @param num_samples 输入音频采样点数
     * @param pitch_ratio 变调比例（0.5=降8度，1.0=不变，2.0=升8度）
     */
    void process_non_streaming(const float* input, float* output, int num_samples, float pitch_ratio);

    /**
     * @brief 流式处理：分块处理音频（适合实时场景）
     * @param input 输入音频块（单声道浮点PCM）
     * @param output 输出音频块（需提前分配空间）
     * @param block_size 输入块大小（推荐等于hop_size，即frame_size*(1-overlap)）
     * @param pitch_ratio 变调比例
     * @note 每次调用输出的采样点数 = block_size
     */
    void process_streaming(const float* input, float* output, int block_size, float pitch_ratio);

    /**
     * @brief 重置流式处理器状态（切换新音频流时调用）
     */
    void reset();

    // 获取参数
    int get_hop_size() const { return hop_size_; }
    int get_frame_size() const { return frame_size_; }

private:
    // 核心参数
    int sample_rate_;
    int frame_size_;
    int hop_size_;          // 帧移 = frame_size*(1-overlap)
    float overlap_;

    // FFT相关
    std::vector<float> window_;          // 汉宁窗
    std::vector<std::complex<float>> fft_in_;
    std::vector<std::complex<float>> fft_out_;
    void* fft_plan_forward_;
    void* fft_plan_inverse_;

    // 流式状态缓冲区
    std::vector<float> input_ringbuf_;   // 输入环形缓冲区
    std::vector<float> output_ringbuf_;  // 输出环形缓冲区
    std::vector<float> phase_prev_;      // 上一帧相位
    std::vector<float> phase_accum_;     // 相位累加器

    // 内部处理函数
    void process_frame(const float* frame, float* output_frame, float pitch_ratio);
    void init_window();
    void init_fft();
};

#endif // PITCH_SHIFTER_H