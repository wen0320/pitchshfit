#include "pitchshifter/Processor.h"
#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#include <iostream>
#include <vector>
#include <cstdlib>
#include <cmath>

static void print_usage() {
    std::cout << "用法: test_processor <input.wav> <output.wav> <pitch_ratio> [frame_size] [overlap]\n";
    std::cout << "  pitch_ratio: 0.25~4.0  (1.0=不变, 0.5=低八度, 2.0=高八度)\n";
    std::cout << "  frame_size:  FFT帧大小, 默认 1024 (必须是2的幂)\n";
    std::cout << "  overlap:     重叠率, 默认 0.75\n";
}

static float compute_rms(const float* buf, int len) {
    double sum = 0.0;
    for (int i = 0; i < len; ++i) {
        sum += static_cast<double>(buf[i]) * buf[i];
    }
    return static_cast<float>(std::sqrt(sum / len));
}

static float compute_snr(const float* ref, const float* deg, int len) {
    double noise = 0.0;
    double signal = 0.0;
    for (int i = 0; i < len; ++i) {
        signal += static_cast<double>(ref[i]) * ref[i];
        float diff = ref[i] - deg[i];
        noise += static_cast<double>(diff) * diff;
    }
    if (noise < 1e-20) return 120.0f;
    return static_cast<float>(10.0 * std::log10(signal / noise));
}

int main(int argc, char** argv) {
    if (argc < 4) {
        print_usage();
        return 1;
    }

    const char* input_path  = argv[1];
    const char* output_path = argv[2];
    float pitch_ratio = std::atof(argv[3]);

    int frame_size = (argc >= 5) ? std::atoi(argv[4]) : 1024;
    float overlap  = (argc >= 6) ? std::atof(argv[5]) : 0.75f;

    // ---- 1. 读取 WAV ----
    drwav wav;
    if (!drwav_init_file(&wav, input_path)) {
        std::cerr << "无法打开输入文件: " << input_path << std::endl;
        return 1;
    }

    int sample_rate = static_cast<int>(wav.sampleRate);
    int channels    = static_cast<int>(wav.channels);
    int num_frames  = static_cast<int>(wav.totalSampleCount);
    int total_samples = num_frames * channels;

    std::cout << "输入: " << input_path << std::endl;
    std::cout << "  采样率: " << sample_rate << " Hz" << std::endl;
    std::cout << "  声道数: " << channels << std::endl;
    std::cout << "  帧数:   " << num_frames << std::endl;

    std::vector<float> input(total_samples);
    drwav_read_f32(&wav, num_frames, input.data());
    drwav_uninit(&wav);

    // ---- 2. 配置 Processor ----
    pitchshifter::Config config;
    config.sample_rate = sample_rate;
    config.frame_size  = frame_size;
    config.overlap     = overlap;
    config.channels    = channels;

    if (channels == 2) {
        std::cout << "  模式:    立体声（左右声道分别处理）" << std::endl;
    }

    pitchshifter::Processor processor(config);
    std::cout << "  帧大小:  " << frame_size << std::endl;
    std::cout << "  重叠率:  " << overlap << std::endl;
    std::cout << "  延迟:    " << processor.latency_samples() << " samples ("
              << (1000.0f * processor.latency_samples() / sample_rate) << " ms)" << std::endl;
    std::cout << "  变调比:  " << pitch_ratio << std::endl;

    // ---- 3. 处理 ----
    std::vector<float> output(total_samples);

    if (channels == 1) {
        // 单声道直接处理
        processor.set_pitch_ratio(pitch_ratio);
        processor.process_offline(input.data(), output.data(), num_frames);
    } else {
        // 立体声：分别处理每个声道
        std::vector<float> left_in(num_frames);
        std::vector<float> right_in(num_frames);
        std::vector<float> left_out(num_frames);
        std::vector<float> right_out(num_frames);

        for (int i = 0; i < num_frames; ++i) {
            left_in[i]  = input[i * 2];
            right_in[i] = input[i * 2 + 1];
        }

        pitchshifter::Config mono_cfg = config;
        mono_cfg.channels = 1;
        pitchshifter::Processor left_proc(mono_cfg);
        pitchshifter::Processor right_proc(mono_cfg);
        left_proc.set_pitch_ratio(pitch_ratio);
        right_proc.set_pitch_ratio(pitch_ratio);

        left_proc.process_offline(left_in.data(), left_out.data(), num_frames);
        right_proc.process_offline(right_in.data(), right_out.data(), num_frames);

        for (int i = 0; i < num_frames; ++i) {
            output[i * 2]     = left_out[i];
            output[i * 2 + 1] = right_out[i];
        }
    }

    // ---- 4. 质量分析 ----
    float in_rms  = compute_rms(input.data(), total_samples);
    float out_rms = compute_rms(output.data(), total_samples);
    std::cout << "  输入 RMS: " << in_rms << std::endl;
    std::cout << "  输出 RMS: " << out_rms << std::endl;

    if (std::abs(pitch_ratio - 1.0f) < 0.001f) {
        int offset = processor.latency_samples();
        int test_len = num_frames - 2 * offset;
        if (test_len > 0 && channels == 1) {
            float snr = compute_snr(input.data() + offset, output.data() + offset, test_len);
            std::cout << "  SNR (ratio=1.0): " << snr << " dB" << std::endl;
            if (snr < 20.0f) {
                std::cout << "  警告: SNR 偏低，请检查算法实现" << std::endl;
            }
        }
    }

    // ---- 5. 输出 WAV ----
    drwav_data_format format;
    format.container     = drwav_container_riff;
    format.format        = DR_WAVE_FORMAT_IEEE_FLOAT;
    format.channels      = static_cast<drwav_uint32>(channels);
    format.sampleRate    = static_cast<drwav_uint32>(sample_rate);
    format.bitsPerSample = 32;

    drwav wav_out;
    if (!drwav_init_file_write(&wav_out, output_path, &format)) {
        std::cerr << "无法创建输出文件: " << output_path << std::endl;
        return 1;
    }
    drwav_write(&wav_out, num_frames, output.data());
    drwav_uninit(&wav_out);

    std::cout << "输出: " << output_path << std::endl;
    std::cout << "完成!" << std::endl;

    return 0;
}
