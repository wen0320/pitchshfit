// Pitch Shifter - Real-time Demo (Windows / miniaudio WASAPI)
// Usage: pitchshift_demo.exe [options]
// Options: --sample-rate 48000 --frame-size 1024 --overlap 0.75 --ratio 1.0 --channels 2 --device-id 0

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include "pitchshifter/Processor.h"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <conio.h>        // _kbhit, _getch on Windows
#include <windows.h>      // COORD, SetConsoleCursorPosition

// ============================================================================
// 全局状态（主线程写，audio 线程读）
// ============================================================================
static std::atomic<bool> g_running{true};
static float g_pitch_ratio = 1.0f;
static bool  g_reset_requested = false;
static bool  g_test_tone_mode = false;   // 无麦克风时自动生成正弦波
static float g_tone_phase = 0.0f;        // 正弦波相位累加器
static float g_sample_rate = 48000.0f;
static const float kToneFreq = 438.0f;   // 测试音频率 (非440避免完美对齐)

// ============================================================================
// 预分配的 deinterleave / interleave 缓冲区（audio callback 内零 heap）
// ============================================================================
struct ChannelBuffers {
    float* left_in;
    float* left_out;
    float* right_in;
    float* right_out;
    int    size; // == hop_size

    ChannelBuffers() : left_in(nullptr), left_out(nullptr), right_in(nullptr), right_out(nullptr), size(0) {}
    ~ChannelBuffers() {
        delete[] left_in;
        delete[] left_out;
        delete[] right_in;
        delete[] right_out;
    }
    void alloc(int n) {
        size = n;
        left_in  = new float[n];
        left_out = new float[n];
        right_in = new float[n];
        right_out = new float[n];
    }
};

static ChannelBuffers g_chan_buf;

// ============================================================================
// 音频回调（miniaudio 内部线程，严禁堆分配、I/O、锁）
// ============================================================================
void audio_callback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount) {
    (void)pDevice;

    float*       out = static_cast<float*>(pOutput);
    const float* in  = static_cast<const float*>(pInput);

    // 从 userData 获取 Processor 指针
    pitchshifter::Processor* left_proc  = static_cast<pitchshifter::Processor*>(
        static_cast<void**>(pDevice->pUserData)[0]);
    pitchshifter::Processor* right_proc = static_cast<pitchshifter::Processor*>(
        static_cast<void**>(pDevice->pUserData)[1]);
    int channels = reinterpret_cast<intptr_t>(
        static_cast<void**>(pDevice->pUserData)[2]);

    int hop = static_cast<int>(frameCount);
    float fs = g_sample_rate;
    float tone_step = 2.0f * 3.14159265359f * kToneFreq / fs;

    if (channels == 2) {
        // Stereo: deinterleave → process LR → interleave
        float* l_in  = g_chan_buf.left_in;
        float* l_out = g_chan_buf.left_out;
        float* r_in  = g_chan_buf.right_in;
        float* r_out = g_chan_buf.right_out;

        if (!in || g_test_tone_mode) {
            // 无麦克风：生成测试正弦波
            for (ma_uint32 i = 0; i < frameCount; ++i) {
                float val = 0.3f * sinf(g_tone_phase);
                l_in[i] = val;
                r_in[i] = val;
                g_tone_phase += tone_step;
            }
            if (g_tone_phase > 2.0f * 3.14159265359f)
                g_tone_phase -= 2.0f * 3.14159265359f;
        } else {
            for (ma_uint32 i = 0; i < frameCount; ++i) {
                l_in[i] = in[i * 2];
                r_in[i] = in[i * 2 + 1];
            }
        }

        // Handle reset request (atomic flag)
        if (g_reset_requested) {
            left_proc->reset();
            right_proc->reset();
            g_reset_requested = false;
        }

        left_proc->process(l_in, l_out, hop);
        right_proc->process(r_in, r_out, hop);

        for (ma_uint32 i = 0; i < frameCount; ++i) {
            out[i * 2]     = l_out[i];
            out[i * 2 + 1] = r_out[i];
        }
    } else {
        // Mono
        float* m_in  = g_chan_buf.left_in;
        float* m_out = g_chan_buf.left_out;

        if (!in || g_test_tone_mode) {
            for (ma_uint32 i = 0; i < frameCount; ++i) {
                m_in[i] = 0.3f * sinf(g_tone_phase);
                g_tone_phase += tone_step;
            }
            if (g_tone_phase > 2.0f * 3.14159265359f)
                g_tone_phase -= 2.0f * 3.14159265359f;
        } else {
            std::memcpy(m_in, in, frameCount * sizeof(float));
        }

        if (g_reset_requested) {
            left_proc->reset();
            g_reset_requested = false;
        }
        left_proc->process(m_in, m_out, hop);
        std::memcpy(out, m_out, frameCount * sizeof(float));
    }
}

// ============================================================================
// 控制台 UI 更新
// ============================================================================
static void clear_line(int row) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD pos = {0, (SHORT)row};
    SetConsoleCursorPosition(hConsole, pos);
    // 写 80 个空格清行
    printf("%-80s", "");
    SetConsoleCursorPosition(hConsole, pos);
}

static float ratio_to_semitones(float ratio) {
    return 12.0f * std::log2(ratio);
}

static void draw_bar(float ratio, int width) {
    float clamped = ratio < 0.25f ? 0.25f : (ratio > 4.0f ? 4.0f : ratio);
    // 映射到 0..width: log scale for better feel
    float log_pos = std::log2(clamped / 0.25f) / std::log2(4.0f / 0.25f); // 0..1
    int pos = static_cast<int>(log_pos * width);
    if (pos < 0) pos = 0;
    if (pos >= width) pos = width - 1;

    printf("[");
    for (int i = 0; i < width; ++i) {
        if (i == pos) printf(">");
        else if (i < pos) printf("=");
        else printf(" ");
    }
    printf("]");
}

static void update_display(float ratio, int sample_rate, int frame_size, int hop) {
    clear_line(2);
    printf("Sample Rate: %d Hz | Frame: %d | Hop: %d     \n", sample_rate, frame_size, hop);
    clear_line(3);
    printf("Pitch Ratio: ");
    draw_bar(ratio, 30);
    printf(" %.3fx (%+.1f semitones)    \n", ratio, ratio_to_semitones(ratio));
    clear_line(4);
    printf("Press 1-9 for presets, +/- to adjust, 0=reset ratio, r=reset phase, q=quit\n");
}

// ============================================================================
// 预设映射
// ============================================================================
struct Preset { int key; float ratio; };
static const Preset kPresets[] = {
    {'1', 0.50f}, {'2', 0.75f}, {'3', 0.90f},
    {'4', 1.00f}, {'5', 1.25f}, {'6', 1.50f},
    {'7', 1.75f}, {'8', 2.00f}, {'9', 3.00f},
};

static float key_to_preset(int ch) {
    for (const auto& p : kPresets) {
        if (p.key == ch) return p.ratio;
    }
    return -1.0f;
}

// ============================================================================
// 命令行参数解析
// ============================================================================
struct Options {
    int sample_rate = 48000;
    int frame_size  = 1024;
    float overlap   = 0.75f;
    float ratio     = 1.0f;
    int channels    = 2;
    int device_id   = -1;  // -1 = default
};

static Options parse_args(int argc, char** argv) {
    Options opt;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--sample-rate") == 0 && i + 1 < argc) {
            opt.sample_rate = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--frame-size") == 0 && i + 1 < argc) {
            opt.frame_size = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--overlap") == 0 && i + 1 < argc) {
            opt.overlap = (float)atof(argv[++i]);
        } else if (strcmp(argv[i], "--ratio") == 0 && i + 1 < argc) {
            opt.ratio = (float)atof(argv[++i]);
        } else if (strcmp(argv[i], "--channels") == 0 && i + 1 < argc) {
            opt.channels = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--device-id") == 0 && i + 1 < argc) {
            opt.device_id = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("Pitch Shifter - Real-time Demo (Windows/miniaudio WASAPI)\n");
            printf("Usage: pitchshift_demo.exe [options]\n");
            printf("Options:\n");
            printf("  --sample-rate N   Sample rate (default: 48000)\n");
            printf("  --frame-size  N   FFT frame size, power of 2 (default: 1024)\n");
            printf("  --overlap      F   Overlap ratio 0.5-0.875 (default: 0.75)\n");
            printf("  --ratio        F   Initial pitch ratio (default: 1.0)\n");
            printf("  --channels     N   1=mono, 2=stereo (default: 2)\n");
            printf("  --device-id    N   Capture device index (-1=default)\n");
            printf("  --help, -h         Show this help\n");
            exit(0);
        }
    }
    return opt;
}

// ============================================================================
// 列出音频设备
// ============================================================================
static void list_devices(ma_context* ctx) {
    ma_device_info* capture_devices;
    ma_uint32 capture_count;
    ma_device_info* playback_devices;
    ma_uint32 playback_count;

    ma_result result = ma_context_get_devices(ctx, &playback_devices, &playback_count,
                                                   &capture_devices, &capture_count);
    if (result != MA_SUCCESS) {
        printf("Failed to enumerate devices.\n");
        return;
    }

    printf("\n=== Capture Devices ===\n");
    for (ma_uint32 i = 0; i < capture_count; ++i) {
        printf("  [%u] %s\n", i, capture_devices[i].name);
    }
    printf("\n=== Playback Devices ===\n");
    for (ma_uint32 i = 0; i < playback_count; ++i) {
        printf("  [%u] %s\n", i, playback_devices[i].name);
    }
    printf("\n");
}

// ============================================================================
// main
// ============================================================================
int main(int argc, char** argv) {
    Options opt = parse_args(argc, argv);
    g_pitch_ratio = opt.ratio;

    // 参数校验
    if (opt.frame_size < 256 || (opt.frame_size & (opt.frame_size - 1)) != 0) {
        fprintf(stderr, "Error: frame-size must be a power of 2 >= 256\n");
        return 1;
    }
    if (opt.overlap < 0.5f || opt.overlap > 0.875f) {
        fprintf(stderr, "Error: overlap must be in [0.5, 0.875]\n");
        return 1;
    }
    if (opt.channels != 1 && opt.channels != 2) {
        fprintf(stderr, "Error: channels must be 1 or 2\n");
        return 1;
    }
    if (opt.ratio < 0.25f || opt.ratio > 4.0f) {
        fprintf(stderr, "Error: ratio must be in [0.25, 4.0]\n");
        return 1;
    }

    int hop = static_cast<int>(opt.frame_size * (1.0f - opt.overlap));

    printf("\n");
    printf("=== Pitch Shifter - Real-time Demo (Windows/miniaudio WASAPI) ===\n");
    printf("Sample Rate: %d Hz | Frame: %d | Hop: %d | Overlap: %.2f | Channels: %d\n",
           opt.sample_rate, opt.frame_size, hop, opt.overlap, opt.channels);
    printf("Algorithm latency: %d samples (%.1f ms @ %d Hz)\n",
           opt.frame_size, 1000.0f * opt.frame_size / opt.sample_rate, opt.sample_rate);

    // ---- 初始化 miniaudio context ----
    ma_context context;
    if (ma_context_init(NULL, 0, NULL, &context) != MA_SUCCESS) {
        fprintf(stderr, "Failed to initialize miniaudio context.\n");
        return 1;
    }

    // 列出设备
    list_devices(&context);

    // ---- 检测是否有麦克风 ----
    g_sample_rate = (float)opt.sample_rate;

    ma_device_info* cap_devices_query = NULL;
    ma_uint32 cap_count_query = 0;
    ma_device_info* pb_devices_query = NULL;
    ma_uint32 pb_count_query = 0;
    ma_context_get_devices(&context, &pb_devices_query, &pb_count_query,
                           &cap_devices_query, &cap_count_query);

    bool has_capture = (cap_count_query > 0);
    if (!has_capture && opt.channels == 2) {
        printf("\n!!! No microphone detected. Switching to TEST TONE mode. !!!\n");
        printf("    438 Hz sine wave generated internally.\n");
        printf("    Use --channels 1 for mono if you want to try with microphone later.\n\n");
        g_test_tone_mode = true;
    } else if (!has_capture) {
        printf("\n!!! No microphone detected. Using test tone mode. !!!\n\n");
        g_test_tone_mode = true;
    }

    // ---- 创建 Processor ----
    // 立体声: 两个独立 mono processor，通过 userData 传递
    pitchshifter::Config cfg;
    cfg.sample_rate  = opt.sample_rate;
    cfg.frame_size   = opt.frame_size;
    cfg.overlap      = opt.overlap;
    cfg.channels     = 1;  // 每个 processor 处理单声道
    // 启用所有算法改进
    cfg.envelope_preservation = true;
    cfg.transient_protection  = true;
    cfg.spectral_interpolation = true;
    cfg.phase_locking  = true;
    cfg.anti_alias     = true;

    pitchshifter::Processor left_proc(cfg);
    pitchshifter::Processor right_proc(cfg);
    left_proc.set_pitch_ratio(opt.ratio);
    right_proc.set_pitch_ratio(opt.ratio);

    // 预分配 deinterleave 缓冲区
    g_chan_buf.alloc(hop);

    // 传递 processor 指针到回调（通过 userData）
    static void* user_data[3];
    user_data[0] = &left_proc;
    user_data[1] = &right_proc;
    user_data[2] = reinterpret_cast<void*>(static_cast<intptr_t>(opt.channels));

    // ---- 选择指定设备 ----
    ma_device_id* pCapDevID  = NULL;
    ma_device_id* pPlayDevID = NULL;
    if (opt.device_id >= 0) {
        if (opt.device_id < (int)cap_count_query)
            pCapDevID = &cap_devices_query[opt.device_id].id;
        if (opt.device_id < (int)pb_count_query)
            pPlayDevID = &pb_devices_query[opt.device_id].id;
    }

    // ---- 配置 miniaudio 设备 ----
    // 测试音模式: 仅播放 (playback only)，无麦克风时不尝试打开采集
    ma_device_type devType = g_test_tone_mode ? ma_device_type_playback : ma_device_type_duplex;
    ma_device_config deviceConfig = ma_device_config_init(devType);
    if (!g_test_tone_mode) {
        deviceConfig.capture.pDeviceID  = pCapDevID;
        deviceConfig.capture.format     = ma_format_f32;
        deviceConfig.capture.channels   = static_cast<ma_uint32>(opt.channels);
        deviceConfig.capture.shareMode  = ma_share_mode_shared;
    }
    deviceConfig.playback.pDeviceID = pPlayDevID;
    deviceConfig.playback.format    = ma_format_f32;
    deviceConfig.playback.channels  = static_cast<ma_uint32>(opt.channels);
    deviceConfig.sampleRate         = static_cast<ma_uint32>(opt.sample_rate);
    deviceConfig.periodSizeInFrames = static_cast<ma_uint32>(hop);  // 关键: callback 每次得到 hop 个采样
    deviceConfig.dataCallback       = audio_callback;
    deviceConfig.pUserData          = user_data;

    ma_device device;
    ma_result result = ma_device_init(&context, &deviceConfig, &device);
    if (result != MA_SUCCESS) {
        fprintf(stderr, "Failed to initialize audio device. Error: %d\n", result);
        fprintf(stderr, "Try a different sample rate or device.\n");
        ma_context_uninit(&context);
        return 1;
    }

    printf("Audio device: %s\n", device.capture.name);
    printf("Actual period size: %d frames\n", static_cast<int>(device.playback.internalPeriodSizeInFrames));
    printf("\n");

    // ---- 启动音频流 ----
    if (ma_device_start(&device) != MA_SUCCESS) {
        fprintf(stderr, "Failed to start audio device.\n");
        ma_device_uninit(&device);
        ma_context_uninit(&context);
        return 1;
    }

    if (g_test_tone_mode) {
        printf(">>> Audio streaming started (TEST TONE MODE - 438 Hz sine). <<<\n");
        printf("    Press 1-9 for presets, +/- to adjust pitch, q to quit.\n\n");
    } else {
        printf(">>> Audio streaming started. Speak into your mic! <<<\n\n");
    }

    // ---- 主循环：键盘控制 ----
    update_display(opt.ratio, opt.sample_rate, opt.frame_size, hop);

    while (g_running.load(std::memory_order_relaxed)) {
        if (_kbhit()) {
            int ch = _getch();

            float new_ratio = key_to_preset(ch);
            if (new_ratio > 0.0f) {
                g_pitch_ratio = new_ratio;
                left_proc.set_pitch_ratio(new_ratio);
                right_proc.set_pitch_ratio(new_ratio);
            } else if (ch == '0') {
                g_pitch_ratio = 1.0f;
                left_proc.set_pitch_ratio(1.0f);
                right_proc.set_pitch_ratio(1.0f);
            } else if (ch == '+' || ch == '=') {
                g_pitch_ratio += 0.05f;
                if (g_pitch_ratio > 4.0f) g_pitch_ratio = 4.0f;
                left_proc.set_pitch_ratio(g_pitch_ratio);
                right_proc.set_pitch_ratio(g_pitch_ratio);
            } else if (ch == '-') {
                g_pitch_ratio -= 0.05f;
                if (g_pitch_ratio < 0.25f) g_pitch_ratio = 0.25f;
                left_proc.set_pitch_ratio(g_pitch_ratio);
                right_proc.set_pitch_ratio(g_pitch_ratio);
            } else if (ch == 'r' || ch == 'R') {
                g_reset_requested = true;
                printf("  [Phase reset]\n");
            } else if (ch == 'q' || ch == 'Q' || ch == 27) {  // 27 = ESC
                g_running.store(false, std::memory_order_relaxed);
            }

            update_display(g_pitch_ratio, opt.sample_rate, opt.frame_size, hop);
        }

        Sleep(10);  // 避免忙等
    }

    // ---- 清理 ----
    printf("\nStopping...\n");
    ma_device_uninit(&device);
    ma_context_uninit(&context);
    printf("Done.\n");

    return 0;
}
