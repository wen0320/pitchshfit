#ifndef PITCHSHIFTER_PROCESSOR_H
#define PITCHSHIFTER_PROCESSOR_H

#include <atomic>

namespace pitchshifter {

struct Config {
    int sample_rate = 48000;
    int frame_size = 1024;              // 2的幂, >= 256
    float overlap = 0.75f;              // 0.5 ~ 0.875
    int channels = 1;                   // 1 或 2
    bool envelope_preservation = false;
    bool transient_protection = false;
    bool spectral_interpolation = true;
    bool phase_locking = true;
    bool anti_alias = false;
};

class Processor {
public:
    explicit Processor(const Config& config);
    ~Processor();

    Processor(const Processor&) = delete;
    Processor& operator=(const Processor&) = delete;

    // 实时线程安全（audio callback 中调用）
    void set_pitch_ratio(float ratio);   // 0.25 ~ 4.0
    float pitch_ratio() const;
    void process(const float* input, float* output, int num_frames); // 无堆分配
    void reset();
    int latency_samples() const;

    // 离线批量处理
    void process_offline(const float* input, float* output, int num_frames);

private:
    class Impl;
    Impl* impl_;
};

} // namespace pitchshifter

#endif // PITCHSHIFTER_PROCESSOR_H
