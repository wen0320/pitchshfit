#include "PitchShifter.h"
#include "dr_wav.h"
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cout << "用法：./pitchshifter 输入.wav 输出.wav 变调比例" << std::endl;
        std::cout << "示例：./pitchshifter input.wav output.wav 1.5 （升调50%）" << std::endl;
        return 1;
    }

    const char* input_path = argv[1];
    const char* output_path = argv[2];
    float pitch_ratio = std::stof(argv[3]);

    // 1. 读取WAV文件
    drwav wav;
    if (!drwav_init_file(&wav, input_path, NULL)) {
        std::cerr << "无法打开输入文件" << std::endl;
        return 1;
    }

    // 仅支持单声道
    if (wav.channels != 1) {
        std::cerr << "仅支持单声道WAV文件" << std::endl;
        drwav_uninit(&wav);
        return 1;
    }

    int sample_rate = wav.sampleRate;
    int num_samples = static_cast<int>(wav.totalPCMFrameCount);
    std::vector<float> input(num_samples);
    drwav_read_pcm_frames_f32(&wav, num_samples, input.data());
    drwav_uninit(&wav);

    // 2. 初始化变声处理器
    PitchShifter shifter(sample_rate, 1024, 0.75f);
    std::vector<float> output(num_samples);

    // ========== 非流式处理 ==========
    std::cout << "开始非流式处理..." << std::endl;
    shifter.process_non_streaming(input.data(), output.data(), num_samples, pitch_ratio);

    // ========== 流式处理（演示） ==========
    // std::cout << "开始流式处理..." << std::endl;
    // shifter.reset();
    // int block_size = shifter.get_hop_size(); // 流式块大小推荐等于hop_size
    // for (int i = 0; i < num_samples; i += block_size) {
    //     int current_block = std::min(block_size, num_samples - i);
    //     shifter.process_streaming(input.data() + i, output.data() + i, current_block, pitch_ratio);
    // }

    // 3. 写入输出WAV
    drwav_data_format format;
    format.container = drwav_container_riff;
    format.format = DR_WAVE_FORMAT_IEEE_FLOAT;
    format.channels = 1;
    format.sampleRate = sample_rate;
    format.bitsPerSample = 32;

    drwav wav_out;
    if (!drwav_init_file_write(&wav_out, output_path, &format, NULL)) {
        std::cerr << "无法创建输出文件" << std::endl;
        return 1;
    }

    drwav_write_pcm_frames(&wav_out, num_samples, output.data());
    drwav_uninit(&wav_out);

    std::cout << "处理完成！输出文件：" << output_path << std::endl;
    return 0;
}