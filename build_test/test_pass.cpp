// Minimal test: measure FFT + OLA roundtrip gain
#define STB_FFT_IMPLEMENTAION
#include "stb_fft.h"
#include <cmath>
#include <cstring>
#include <cstdio>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static float compute_rms(const float* buf, int len) {
    double sum = 0.0;
    for (int i = 0; i < len; ++i) sum += (double)buf[i] * buf[i];
    return (float)sqrt(sum / len);
}

int main() {
    const int N = 1024;
    const float overlap = 0.75f;
    const int hop = (int)(N * (1.0f - overlap)); // 256
    const float fs = 44100.0f;
    const float freq = 440.0f;
    const int total_frames = 300;
    const int total_samples = total_frames * hop + N;

    // Generate test signal
    float* signal = new float[total_samples];
    for (int i = 0; i < total_samples; ++i) {
        signal[i] = 0.5f * sinf(2.0f * M_PI * freq * i / fs);
    }

    float rms_in = compute_rms(signal + N, total_samples - 2*N);
    printf("Input RMS (steady state): %.6f\n", rms_in);

    // Hann window
    float* window = new float[N];
    for (int i = 0; i < N; ++i) {
        window[i] = 0.5f * (1.0f - cosf(2.0f * M_PI * i / (N - 1)));
    }

    // FFT plans
    int mem_needed = stb_fft_real_plan_dft_1d(N, nullptr);
    void* plan_mem = malloc(mem_needed);
    void* plan = plan_mem;
    stb_fft_real_plan_dft_1d(N, (stb_fft_real_plan*)plan);

    // Buffers
    float* frame_in = new float[N];
    float* frame_out = new float[N];
    cmplx* spec = new cmplx[N/2 + 1];

    // Output buffer
    float* output = new float[total_samples];
    memset(output, 0, total_samples * sizeof(float));

    // Process with OLA (no pitch shift, just FFT + IFFT)
    for (int pos = 0; pos < total_frames * hop; pos += hop) {
        // Window and copy input
        for (int i = 0; i < N; ++i) {
            frame_in[i] = signal[pos + i] * window[i];
        }
        // Forward FFT
        stb_fft_r2c_exec((stb_fft_real_plan*)plan, frame_in, spec);
        // Identity in frequency domain (no modification)
        // Inverse FFT
        stb_fft_c2r_exec((stb_fft_real_plan*)plan, spec, frame_out);
        // Window and add to output (OLA)
        for (int i = 0; i < N; ++i) {
            output[pos + i] += frame_out[i] * window[i];
        }
    }

    // Analyze output
    int start = N;
    int len = total_samples - 2*N;
    float rms_out = compute_rms(output + start, len);
    printf("Output RMS (steady state, unnormalized): %.6f\n", rms_out);
    printf("Gain (output/input): %.6f\n", rms_out / rms_in);
    printf("Norm factor needed for unity: %.6f = %.6f/N\n",
           rms_in / rms_out, rms_in / rms_out * N);

    // Cleanup
    free(plan_mem);
    delete[] signal;
    delete[] window;
    delete[] frame_in;
    delete[] frame_out;
    delete[] spec;
    delete[] output;
    return 0;
}
