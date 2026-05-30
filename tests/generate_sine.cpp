#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#include <cmath>
#include <cstdlib>
#include <cstdio>

int main() {
    const int sample_rate = 44100;
    const float freq = 440.0f;
    const float duration = 2.0f; // 2 秒
    const int num_frames = static_cast<int>(sample_rate * duration);
    const float amplitude = 0.5f; // -6dBFS

    float* samples = new float[num_frames];
    for (int i = 0; i < num_frames; ++i) {
        float t = static_cast<float>(i) / sample_rate;
        samples[i] = amplitude * std::sin(2.0f * 3.14159265358979323846f * freq * t);
    }

    drwav_data_format format;
    format.container     = drwav_container_riff;
    format.format        = DR_WAVE_FORMAT_IEEE_FLOAT;
    format.channels      = 1;
    format.sampleRate    = sample_rate;
    format.bitsPerSample = 32;

    drwav wav;
    if (!drwav_init_file_write(&wav, "tests/golden/input_440hz.wav", &format)) {
        printf("无法创建输出文件\n");
        delete[] samples;
        return 1;
    }
    drwav_write(&wav, num_frames, samples);
    drwav_uninit(&wav);

    printf("生成完成: tests/golden/input_440hz.wav (%d frames, 440Hz, -6dBFS)\n", num_frames);
    delete[] samples;
    return 0;
}
