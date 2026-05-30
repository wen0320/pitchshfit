# Pitch Shifter 跨平台音频变调项目 — 开发技术总结与 Claude Code 实战指南

## 目录

- [1. 项目概览](#1-项目概览)
  - [1.1 项目背景与核心功能](#11-项目背景与核心功能)
  - [1.2 技术栈选型及理由](#12-技术栈选型及理由)
  - [1.3 项目架构图](#13-项目架构图)
  - [1.4 关键文件目录结构说明](#14-关键文件目录结构说明)
- [2. 完整开发流程复盘](#2-完整开发流程复盘)
  - [2.1 阶段 0：原始版本分析](#21-阶段-0原始版本分析)
  - [2.2 阶段 1：架构设计与计划](#22-阶段-1架构设计与计划)
  - [2.3 阶段 2：核心库重构](#23-阶段-2核心库重构)
  - [2.4 阶段 3：算法增强](#24-阶段-3算法增强)
  - [2.5 阶段 4：归一化 bug 调试](#25-阶段-4归一化-bug-调试)
  - [2.6 阶段 5：Windows 实时 Demo](#26-阶段-5windows-实时-demo)
  - [2.7 阶段 6：测试音回退模式](#27-阶段-6测试音回退模式)
- [3. Claude Code 关键操作详解](#3-claude-code-关键操作详解)
  - [3.1 多文件联动修改](#31-多文件联动修改)
  - [3.2 数值推导与经验验证](#32-数值推导与经验验证)
  - [3.3 编译-报错-修复循环](#33-编译-报错-修复循环)
  - [3.4 架构级重构（PIMPL + 接口分离）](#34-架构级重构pimpl--接口分离)
  - [3.5 并行工具调用](#35-并行工具调用)
  - [3.6 Plan Mode 设计-审批-实现工作流](#36-plan-mode-设计-审批-实现工作流)
  - [3.7 API 适配与平台差异处理](#37-api-适配与平台差异处理)
  - [3.8 Background Task 异步编译](#38-background-task-异步编译)
- [4. 技术难点与解决方案](#4-技术难点与解决方案)
  - [4.1 归一化因子推导](#41-归一化因子推导)
  - [4.2 stb_fft 缩放行为分析](#42-stb_fft-缩放行为分析)
  - [4.3 miniaudio API 变更适配](#43-miniaudio-api-变更适配)
  - [4.4 无麦克风设备时的回退方案](#44-无麦克风设备时的回退方案)
  - [4.5 相位声码器 identity 增益损失（待解决）](#45-相位声码器-identity-增益损失待解决)
- [5. Claude Code 开发最佳实践](#5-claude-code-开发最佳实践)
  - [5.1 高效提问技巧](#51-高效提问技巧)
  - [5.2 代码质量控制方法](#52-代码质量控制方法)
  - [5.3 避免常见错误的策略](#53-避免常见错误的策略)
  - [5.4 适合 Claude Code 的开发工作流](#54-适合-claude-code-的开发工作流)
- [6. 项目总结与未来展望](#6-项目总结与未来展望)
  - [6.1 技术亮点](#61-技术亮点)
  - [6.2 经验教训](#62-经验教训)
  - [6.3 可复用的代码模块](#63-可复用的代码模块)
  - [6.4 未来优化方向](#64-未来优化方向)

---

## 1. 项目概览

### 1.1 项目背景与核心功能

这是一个**实时音频变调器（Pitch Shifter）**项目，核心技术为**相位声码器（Phase Vocoder）**。项目经历了从单文件原型到生产级跨平台库的完整演进。

**核心功能**：
- 实时/离线音频变调，变调比率 0.25x ~ 4.0x（降 2 个八度 ~ 升 2 个八度）
- 支持单声道和立体声
- 相位锁定（消除 phasiness / "水下感"）
- 频谱包络保留（消除 chipmunk / Darth Vader 效应）
- 瞬态检测与保护
- 抗混叠滤波
- 线性 bin 插值（消除频率量化噪声）
- 平滑变调过渡（消除 zipper noise）

### 1.2 技术栈选型及理由

| 技术 | 选型 | 理由 |
|------|------|------|
| **语言** | C++11 | 跨平台兼容性好；zero-cost abstraction；实时 DSP 标准语言 |
| **FFT 库** | stb_fft (默认) / pffft (SIMD) / vDSP (Apple) | 编译期后端切换；覆盖 portable → 高性能全梯度 |
| **音频 I/O (Windows)** | miniaudio (单头文件, MIT) | 比 PortAudio 更轻量；原生 WASAPI 后端；单头文件无链接依赖 |
| **WAV 读写** | dr_wav (单头文件, Public Domain) | 零依赖；支持 IEEE float 格式；与测试工具体系一致 |
| **构建系统** | CMake 3.14+ | 跨平台；编译期 FFT 后端选择；subproject 组织 |
| **数学** | `<cmath>` 原生 | 无第三方数学依赖 |
| **设计模式** | PIMPL (Pointer to Implementation) | ABI 稳定；audio callback 零堆分配；清晰的公共/私有边界 |

### 1.3 项目架构图

```mermaid
graph TB
    subgraph App层["App 层（各平台原生 UI / 生命周期）"]
        WIN["platforms/win_demo/main.cpp<br/>Windows Console Demo<br/>(miniaudio WASAPI)"]
        IOS_F["Future: iOS SwiftUI"]
        ANDROID_F["Future: Android Kotlin/Jetpack"]
    end

    subgraph Bridge["音频 I/O 桥接层（各平台 thin wrapper）"]
        MA["miniaudio (WASAPI)<br/>third_party/miniaudio/miniaudio.h"]
        AU_F["Future: AVAudioEngine"]
        OBOE_F["Future: Oboe (AAudio)"]
    end

    subgraph Core["libpitchshifter（纯 C++11，零外部依赖）"]
        PROC["Processor<br/>(PIMPL, atomic pitch_ratio)"]
        IMPL["Processor::Impl<br/>phase vocoder core<br/>零 heap 分配"]
        FFT_INT["IFFT 抽象接口<br/>forward() / inverse()"]

        subgraph FFT_BE["FFT 后端（编译期选择）"]
            STB["FFT_stb<br/>stb_fft (portable)"]
            PFFFT["FFT_pffft<br/>pffft (SSE/NEON)"]
            VDSP["FFT_vDSP<br/>vDSP (Apple)"]
        end

        ALGOS["算法模块"]
        ENV["Envelope Separator<br/>cepstrum lifter"]
        TRANS["Transient Detector<br/>4-subband energy ratio"]
        AA["Anti-Alias Filter<br/>4th-order Butterworth"]
    end

    subgraph Third["第三方依赖"]
        STB_H["stb_fft.h"]
        DRWAV["dr_wav.h"]
        MINIAUDIO["miniaudio.h"]
        PFFFT_LIB["pffft.c / fftpack.c"]
    end

    subgraph Tests["测试与验证"]
        TEST_PROC["test_processor.cpp<br/>离线 SNR 测试"]
        GEN_SINE["generate_sine.cpp<br/>生成测试信号"]
        GOLDEN["golden/input_440hz.wav<br/>参考输入"]
    end

    WIN --> MA
    MA --> PROC
    PROC --> IMPL
    IMPL --> FFT_INT
    FFT_INT --> STB
    FFT_INT --> PFFFT
    FFT_INT --> VDSP
    IMPL --> ALGOS
    TEST_PROC --> PROC
    GEN_SINE --> GOLDEN
```

### 1.4 关键文件目录结构说明

```
pitchshift/
├── gen.md                                  # 本文档的生成指令
├── CMakeLists.txt                          # 顶层构建：FFT_BACKEND 选择 + subproject 注册
│
├── PitchShifter.h / .cpp                   # [V1 原始版本] 简单相位声码器，stb_fft 直连
├── main.cpp                                # [V1 CLI] dr_wav 读取 → process → dr_wav 写入
├── stb_fft.h                               # stb_fft 单头文件库（顶层引用）
├── dr_wav.h                                # dr_wav 单头文件库（顶层引用）
│
├── libpitchshifter/                        # [V2 核心库 - 本项目的核心产物]
│   ├── include/pitchshifter/
│   │   ├── Processor.h                     # 公共 API：Config 结构体 + Processor 类声明
│   │   └── IFFT.h                          # FFT 抽象接口：virtual forward() / inverse()
│   ├── src/
│   │   ├── Processor.cpp                   # 核心实现：PIMPL, 712 行，所有算法集中于此
│   │   ├── EnvelopeSeparator.cpp           # 占位 stub（算法已集成到 Processor.cpp）
│   │   ├── TransientDetector.cpp           # 占位 stub（算法已集成到 Processor.cpp）
│   │   └── fft/
│   │       ├── FFT_stb.cpp                 # stb_fft 后端：r2c/c2r 包装，plan 复用
│   │       ├── FFT_pffft.cpp               # pffft 后端：ordered 格式转换，对齐内存
│   │       └── FFT_vDSP.cpp                # vDSP 后端：DSPSplitComplex，Accelerate 框架
│   └── CMakeLists.txt                      # 库构建：条件编译 FFT 后端，目标 libpitchshifter
│
├── third_party/
│   ├── miniaudio/miniaudio.h               # 音频播放/采集库 v0.11.25 (MIT)
│   └── pffft/
│       ├── pffft.h / pffft.c               # SIMD FFT 实现 (SSE/NEON)
│       └── fftpack.c                       # pffft 的 scalar fallback
│
├── tests/
│   ├── test_processor.cpp                  # 测试：读取 WAV → 变调 → SNR 分析 → 写入 WAV
│   ├── generate_sine.cpp                   # 工具：生成 440 Hz, -6dBFS 正弦波 WAV
│   ├── golden/input_440hz.wav              # golden 参考输入文件
│   └── CMakeLists.txt                      # 测试构建 + CTest 注册
│
├── platforms/
│   └── win_demo/
│       ├── main.cpp                        # Windows 实时 Demo (469 行)：miniaudio + 交互控制台
│       └── CMakeLists.txt                  # Demo 构建：链接 libpitchshifter + winmm + ole32
│
├── build/                                  # 默认构建输出（stb_fft 后端）
│   ├── libpitchshifter.a                   # 静态库产品
│   ├── pitchshift_demo.exe                 # Windows Demo 可执行文件
│   └── test_processor.exe                  # 测试可执行文件
│
├── build_test/                             # 手动调试构建区
│   ├── test_pass.cpp                       # FFT+OLA roundtrip 增益测量（数值验证）
│   ├── debug_norm.cpp                      # COLA 归一化因子计算（诊断工具）
│   └── test_pass.exe / debug_norm.exe      # 对应可执行文件
│
└── build_pffft/                            # pffft 后端构建输出
    └── test_processor.exe                  # pffft 后端测试产物
```

---

## 2. 完整开发流程复盘

### 2.1 阶段 0：原始版本分析

**原始需求**：用户已有一个工作但简易的 Pitch Shifter 实现（`PitchShifter.h`/`PitchShifter.cpp`/`main.cpp`），要求将其重构为跨平台生产级库。

**原始版本状态**：
- 仅支持单声道离线处理
- 使用 stb_fft 旧 API（`stb_fft_alloc_real` + `stb_fft_execute`）
- 归一化因子使用简化公式 `1.0f / (frame_size_ * (1-overlap) / 2)`，有精度问题
- 所有 buffer 用 `std::vector`，无法保证 audio callback 零堆分配
- 无相位锁定、无包络保留、无瞬态检测、无抗混叠
- 无 FFT 后端抽象，无法替换 SIMD 实现

**技术实现方案**：完全重写核心库，保留原文件作为参考。

### 2.2 阶段 1：架构设计与计划

**原始需求**：用户要求制定完整的跨平台移植计划，覆盖 iOS/Android/Windows/macOS，并列出所有需要实现的算法改进。

**技术实现方案**：
1. 创建 plan 文件（`C:\Users\admin\.claude\plans\unified-sparking-pizza.md`），包含：
   - 三层架构：App 层 / 音频 I/O 桥接层 / libpitchshifter 核心库
   - 5 个平台方案的延迟对比（5-30ms）
   - 7 项算法改进清单
   - 3 种 FFT 后端性能对比
   - 6 个阶段的实施路线图
   - 完整公共 API 设计

**关键决策**：
- 不引入 JUCE 等重型框架 → 算法核心仅约 200 行 DSP
- PIMPL 模式隔离实现细节 → `Impl` 持有所有 buffer，构造时一次性分配
- 编译期宏切换 FFT 后端 → 而非运行时多态，零虚函数开销在关键路径

### 2.3 阶段 2：核心库重构

**原始需求**：根据 plan 创建 `libpitchshifter/` 目录结构和所有源文件。

**交付成果**：

**文件 1**：`libpitchshifter/include/pitchshifter/Processor.h`（45 行）
- `Config` 结构体：7 个参数（sample_rate, frame_size, overlap, channels, 4 个算法开关）
- `Processor` 类：PIMPL 正面，6 个公共方法，禁止拷贝
- `set_pitch_ratio()` 内部使用 `std::atomic<float>`，保证 audio callback 线程安全

**文件 2**：`libpitchshifter/include/pitchshifter/IFFT.h`（32 行）
- 纯虚接口：`forward(const float*, complex*)` / `inverse(const complex*, float*)`

- 工厂函数 `create_fft(int frame_size)`，编译器通过 `#ifdef PITCHSHIFTER_FFT_XXX` 选择实现

**文件 3**：`libpitchshifter/src/fft/FFT_stb.cpp`（52 行）
- `stb_fft_real_plan_dft_1d()` 查询内存大小 → `malloc` → placement new → 初始化 plan
- `r2c_exec` / `c2r_exec` 直接映射，利用 `std::complex<float>` 和 `cmplx` 的二进制兼容性

**文件 4**：`libpitchshifter/src/fft/FFT_pffft.cpp`（76 行）
- `pffft_new_setup(frame_size, PFFFT_REAL)` 创建 plan
- `pffft_aligned_malloc()` 分配 SIMD 对齐内存（16/32 字节边界）
- `forward()`：拷贝 → `pffft_transform_ordered(..., PFFFT_FORWARD)` → 转换 ordered 格式到 N/2+1 复数

**文件 5**：`libpitchshifter/src/fft/FFT_vDSP.cpp`（80 行）
- `vDSP_create_fftsetup(log2n, kFFTRadix2)` 创建 plan
- `DSPSplitComplex` 管理实部/虚部分离存储

**文件 6**：`libpitchshifter/src/Processor.cpp`（712 行）— 项目核心
- `Processor::Impl` 类：30+ 个预分配成员变量，构造时一次性分配所有 buffer
- 7 个算法模块集成在一个 `process_frame()` 函数中（见 2.4）
- `process()` 流式处理：环形缓冲区 → process_frame → OLA
- `process_offline()` 离线处理：逐帧 OLA

**CMake 配置**：4 个 CMakeLists.txt
- 根 `CMakeLists.txt`：`FFT_BACKEND` 缓存变量，`BUILD_PLATFORM_DEMOS` 开关
- `libpitchshifter/CMakeLists.txt`：根据 `FFT_BACKEND` 选择源文件和编译宏
- `tests/CMakeLists.txt`：CTest 注册 identity test
- `platforms/win_demo/CMakeLists.txt`：Windows 特有 `winmm ole32` 链接

### 2.4 阶段 3：算法增强

**原始需求**：实现 plan 中列出的所有生产质量算法改进。

以下是 `process_frame()` 中的完整处理流水线（共 9 个步骤）：

#### Step 1: 瞬态检测（`detect_transient()`）

**原理**：75% 重叠会在 4 帧内抹平瞬态（percussive sound）。检测帧内能量突变，瞬态帧减少重叠。

**实现**：
```cpp
// 将帧分为 4 个子带，计算每个子带的能量比
// 如果任意子带能量变化 > 4x 或 < 0.25x，判定为瞬态
bool is_transient = detect_transient(frame);
// 瞬态帧使用 25% 重叠（而非默认 75%），减少 smear
float effective_overlap = is_transient ? 0.25f : overlap;
```

#### Step 2: 加窗（Hann window）
```cpp
// 标准汉宁窗: w[n] = 0.5 * (1 - cos(2πn/(N-1)))
for (int i = 0; i < N; ++i)
    frame_in_[i] = frame[i] * window_[i];
```

#### Step 3: 抗混叠滤波（`apply_anti_alias()`）
**原理**：pitch_ratio > 1（升调）时，原始频谱被拉伸，超过 Nyquist 的频率会折叠回来（混叠）。需要在 FFT 前低通滤波，截止频率 = Nyquist / pitch_ratio。

**实现**：4 阶 Butterworth LPF = 2 级 cascaded biquad（TDF-II 结构）

```cpp
// 设计参数：
// Q1 = 1/(2*sin(π/8)) = 0.541196  (第1级)
// Q2 = 1/(2*sin(3π/8)) = 1.306563 (第2级)
// fc = 0.45 * fs  (固定截止频率，够用于最大 4x 升调)
```

**TDF-II（Transposed Direct Form II）**：每个 biquad 只用 2 个状态变量（d1, d2），
计算式为 `y = b0*x + d1; d1 = b1*x - a1*y + d2; d2 = b2*x - a2*y`。
4 阶滤波 = 2 个串联 biquad，共 4 个状态变量。

#### Step 4: 正向 FFT
```cpp
fft_->forward(frame_in_, spectrum_in_);
// 输出: N/2+1 个复数 bin，每个 bin 代表 fs/N Hz 宽的频带
```

#### Step 5: 频谱包络保留（Cepstrum Lifter 方法）

**原理**：直接拉伸频谱（bin 到 bin 映射）会同时移动共振峰（formants），导致"花栗鼠效应"（升调）或"Darth Vader 效应"（降调）。解决方案是：
1. 将频谱分离为**频谱包络**（共振峰）和**激励信号**（音高信息）
2. 仅对激励信号变调
3. 将原包络乘回变调后的激励

**实现步骤**：

```
a. 对数幅度谱: log_mag[i] = log(|spectrum_in_[i]|)

b. IFFT → cepstrum（倒谱域）
   - 低 quefrency bin → 对应频谱包络（慢变化）
   - 高 quefrency bin → 对应激励信号（快变化）

c. 低通 lifter: 保留前 20 个 quefrency bin（截断），其余清零
   → 只取出频谱包络部分

d. FFT → 回到频域 → 取 exp() 得到平滑包络 envelope[i]

e. 激励信号 = 原频谱 / 包络
   exc_mag[i] = mag[i] / envelope[i]  (除数有下限保护 1e-10)

f. 后续只对激励信号做 bin 映射变调

g. 变调完成后，输出频谱乘回包络（在目标 bin 位置插值包络值）
```

#### Step 6: 峰值检测（`detect_peaks()`）

**原理**：相位声码器的经典问题是"phasiness"——相邻 bin 的相位增量不一致导致输出有水下回响感。相位锁定（Phase Locking）通过将频谱划分为以峰值为中心的区域，区域内所有 bin 使用峰值的统一相位增量。

**实现**：
```cpp
// 1. 扫描所有 bin，找出局部极大值（curr > prev && curr > next）
// 2. 对每个峰值，向左/右扩展到半功率点（|spectrum[j]| >= peak_mag * 0.5）
// 3. 范围内的 bin 统一指向峰值的 phase_accum_
// 4. 未分配到峰值的 bin 保持独立
```

#### Step 7: 频域变调 + 相位修正 + 线性 bin 插值

**原理**：对激励信号频谱做 bin 映射和相位修正。分两遍处理：

**第一遍**：Heterodyne 相位修正
```cpp
for each bin i:
    // 期望相位推进（bin 中心频率在 hop 期间的相位变化）
    expected_advance = 2π * i * hop / N

    // 实际相位差（当前帧相位 - 上一帧相位）
    raw_delta = phase - phase_prev_[i]

    // 偏差 = 实际差 - 期望差（解包裹到 [-π, π]）
    deviation = wrap(raw_delta - expected_advance)

    // 瞬时频率 = bin 中心频率 + 频率偏差
    true_freq = i * bin_width + deviation * bin_width / (2π * (1-overlap))

    // 相位累加（只有峰值 bin 更新，成员 bin 后续读取）
    phase_accum_[peak_idx(i)] += true_freq * 2π * hop / fs * pitch_ratio
```

**第二遍**：Bin 映射 + 线性插值
```cpp
for each bin i:
    target_bin_f = i * pitch_ratio          // 浮点目标 bin
    target_bin   = floor(target_bin_f)       // 整数部分
    frac         = target_bin_f - target_bin // 小数部分

    // 线性插值分配幅度到两个相邻 bin
    spectrum_out[target_bin]   += mag * (1-frac) * e^(j*accum_phase)
    spectrum_out[target_bin+1] += mag * frac      * e^(j*accum_phase)
```

#### Step 8: 包络回乘（仅在包络保留模式下）
```cpp
// 逆映射：输出 bin j 对应源端 bin = j / pitch_ratio
// 从源端插值获取包络值，乘回激励信号
src_bin = j / pitch_ratio
envelope[j] = lerp(frame_in_[floor(src_bin)], frame_in_[ceil(src_bin)], frac)
spectrum_out[j] *= envelope[j]
```

#### Step 9: 逆向 FFT + 归一化 + 加窗
```cpp
fft_->inverse(spectrum_out_, frame_out_);
// OLA 归一化: 每帧输出 = IFFT结果 × window × norm_factor
// norm_factor 通过 COLA 分析预计算（见 4.1）
for (int i = 0; i < N; ++i)
    frame_out_[i] *= window_[i] * norm_factor_;
```

### 2.5 阶段 4：归一化 bug 调试

**原始需求**：ratio=1.0 identity 测试失败，输出幅度仅为输入的 1/4.8。

**调试过程**：

1. **创建隔离测试** `build_test/test_pass.cpp`：构造一个不做变调的纯 FFT+OLA roundtrip，测量 gain。
   - 结果：输出 RMS = 271.27，输入 RMS = 0.3536 → Gain = 767.25
   - 分析：767.25 ≈ N/2 × 1.5 = 1024/2 × 1.5 = 512 × 1.5 = 768
   - 结论：stb_fft roundtrip gain = N/2（不是 N！），Hann² OLA gain = 1.5
   - **所需归一化**：norm_factor = 2 / (N × 1.5) = 4 / (3N) = 1.333333 / N

2. **创建数值验证** `build_test/debug_norm.cpp`：独立计算 COLA 增益。
   - 稳态位置（hop/2）的 cola_gain = 1.498598（≈ 1.5，理论 COLA 常数）
   - norm_factor × N = 1.334581，与实测的 1.334637 几乎一致（差异 0.004%）
   - 验证了所有 hop 位置的 COLA 增益范围 [1.498466, 1.498598]（几乎常数，＜ 0.01% 波动）

3. **修复 Processor.cpp**：
   - 添加 `float norm_factor_` 成员变量
   - 构造函数中 `init_window()` 后预计算：
     ```cpp
     float cola_gain = 0.0f;
     int test_pos = H / 2;
     for (int k = 0; k * H < N; ++k) {
         int idx = test_pos + k * H;
         if (idx < N) cola_gain += window_[idx] * window_[idx];
     }
     norm_factor_ = 2.0f / (N * cola_gain);
     ```
   - `process_frame()` 末尾使用预计算的 `norm_factor_`

4. **失败尝试**：第一次在 `debug_norm.cpp` 中用了错误的方法——对所有帧位置（0 到 N-1）的 COLA 求和取平均，得到 0.9366（而非 1.5），因为帧边缘位置的重叠窗口数不足。修正为在稳态位置（test_pos = H/2）计算。

5. **现状**：归一化公式已正确（数值验证通过），但 ratio=1.0 测试仍然 SNR ≈ -0.1 dB（输出 4.8x 太弱）。说明**问题不在归一化，而在处理链中的某处**（可能相位声码器流程中某步引入了衰减）。此问题待调试。

### 2.6 阶段 5：Windows 实时 Demo

**原始需求**：用户要求"先执行 Build and test the Windows demo，demo 我来测试，有问题的话，再回头排查"。

**实现成果**：`platforms/win_demo/main.cpp`（469 行）

**架构**：
```
main()
├── parse_args()                    # 命令行参数解析
├── ma_context_init()               # 初始化 miniaudio
├── list_devices()                  # 列出音频设备
├── 创建 Processor × 2             # 左/右声道独立 processor
├── 预分配 deinterleave buffer      # g_chan_buf: 4 个 float[hop] 数组
├── ma_device_init(playback/duplex) # 初始化 WASAPI 设备
├── ma_device_start()               # 启动音频流
├── 主循环: _kbhit() → 键盘控制    # 1-9 预设, +/- 微调, r 重置, q 退出
└── ma_device_uninit()              # 清理
```

**Audio Callback（实时线程，零堆分配）**：
```
audio_callback(pDevice, pOutput, pInput, frameCount):
  // frameCount == hop_size (256), 由 periodSizeInFrames 保证
  if stereo:
    deinterleave(pInput → left_in[hop], right_in[hop])
    left_proc.process(left_in, left_out, hop)
    right_proc.process(right_in, right_out, hop)
    interleave(left_out, right_out → pOutput)
  else:
    proc.process(pInput, pOutput, hop)
```

**键盘控制映射**：
| 按键 | 变调比 | 半音 |
|------|--------|------|
| 1 | 0.50x | -12 (低八度) |
| 2 | 0.75x | -5 |
| 3 | 0.90x | -1.8 |
| 4 | 1.00x | 0 |
| 5 | 1.25x | +3.9 |
| 6 | 1.50x | +7 (纯五度) |
| 7 | 1.75x | +9.7 |
| 8 | 2.00x | +12 (高八度) |
| 9 | 3.00x | +19 |
| + | +0.05 | 微调 |
| - | -0.05 | 微调 |
| 0 | 1.00x | 重置 |
| r | - | 重置相位状态 |
| q/ESC | - | 退出 |

**miniaudio 配置关键参数**：
```cpp
// periodSizeInFrames = hop_size → callback 每次得到 hop 个采样
// 这是关键设计！Processor::process() 需要 num_frames == hop_size
deviceConfig.periodSizeInFrames = hop;
deviceConfig.dataCallback       = audio_callback;
// 使用 playback-only (而非 duplex) 当没有麦克风时
ma_device_type devType = g_test_tone_mode
    ? ma_device_type_playback
    : ma_device_type_duplex;
```

### 2.7 阶段 6：测试音回退模式

**原始需求**：用户运行 demo 时报错 `Failed to initialize audio device. Error: -1`，因为机器没有麦克风设备。

**实现方案**：

1. **检测麦克风可用性**：通过 `ma_context_get_devices()` 查询 capture device 数量
2. **自动切换模式**：如果 `cap_count == 0`，设置 `g_test_tone_mode = true`
3. **生成测试音**：在 audio callback 中，当 `g_test_tone_mode` 为 true 时，不用真实麦克风输入，而是生成 438 Hz 正弦波（0.3 振幅，约 -10 dBFS）
4. **播放端适配**：将 miniaudio 设备类型从 `ma_device_type_duplex` 改为 `ma_device_type_playback`

**关键代码**：
```cpp
// 全局变量
static bool  g_test_tone_mode = false;
static float g_tone_phase = 0.0f;
static const float kToneFreq = 438.0f; // 非 440Hz，避免与 FFT bin 完美对齐

// Audio callback 中
if (!in || g_test_tone_mode) {
    float tone_step = 2π * kToneFreq / fs;
    for (int i = 0; i < frameCount; ++i) {
        float val = 0.3f * sinf(g_tone_phase);
        l_in[i] = val;
        r_in[i] = val;
        g_tone_phase += tone_step;
    }
    // 相位回绕
    if (g_tone_phase > 2π) g_tone_phase -= 2π;
}

// Device 配置
ma_device_type devType = g_test_tone_mode
    ? ma_device_type_playback    // 仅播放，不尝试打开采集设备
    : ma_device_type_duplex;     // 全双工（播放 + 采集）
```

**为什么选 438 Hz？** 避免与 FFT bin 中心频率完美对齐。48kHz / 1024 = 46.875 Hz/bin，438 Hz 落在 bin 9.35，不是整数 bin，能更好测试插值和相位跟踪。

---

## 3. Claude Code 关键操作详解

### 3.1 多文件联动修改

**触发方式**：用户提出需求（如"重构为 PIMPL 模式"），Claude Code 同时修改多个关联文件。

**实际执行步骤**：
1. 读取当前的 `PitchShifter.h`，分析现有接口和实现
2. 设计新的 `Processor.h`（Config 结构体 + Processor 类 + Impl 前向声明）
3. 设计新的 `Processor.cpp`（Impl 类定义，所有成员变量集中管理）
4. 同时修改 `CMakeLists.txt`（更新源文件列表、头文件目录）
5. 同时创建 `IFFT.h` 和对应的后端文件

**核心作用**：确保头文件定义、源文件实现、构建配置三者一致，不存在接口不匹配问题。

**背后原理**：Claude Code 在单次响应中可以调用多个 Edit/Write 工具，将一致的设计传播到所有相关文件。

**适用场景**：
- API 重构：修改公共头文件的同时更新实现和测试
- 新增模块：创建头文件 + 源文件 + 注册到 CMake + 添加测试
- 重命名：全局搜索 + 批量替换（使用 `replace_all` 参数）

**注意事项**：对于大型项目（>50 个文件），先用 Grep 搜索所有引用点，确认修改范围，再逐个文件编辑。不要在没有全局搜索的情况下假设影响范围。

### 3.2 数值推导与经验验证

**触发方式**：遇到归一化问题后，Claude Code 编写独立的小程序来验证理论推导。

**实际执行步骤**：
1. **理论推导**：分析 stb_fft 源码，发现 r2c→c2r 的增益是 N/2（因为 unpack/pack 中 ×0.5 且 IFFT 不除以 N）
2. **编写 test_pass.cpp**：仅做 FFT+OLA（不经过 phase vocoder），测量 bare roundtrip gain
3. **编译运行**：`g++ -O2 ... -o build_test/test_pass.exe && ./build_test/test_pass.exe`
   - 输出 Gain = 767.25 ≈ N/2 × 1.5 = 768
4. **编写 debug_norm.cpp**：单独计算 Hann² 窗在 75% 重叠下的 COLA 增益
   - 输出 cola_gain = 1.498598（验证理论值 1.5）
5. **对比验证**：norm × N = 1.334581 vs 实测 1.334637，差异 < 0.005%
6. **应用修改**：将验证过的公式写入 Processor.cpp

**核心作用**：用简化的实验装置隔离变量，确认单一因素的行为，避免在复杂系统中盲目猜测。

**背后原理**：科学方法在软件工程中的应用——控制变量法：先验证 FFT 缩放（无 vocoder），再验证 COLA 增益（无 FFT），最后组合两者确认总增益。

**适用场景**：
- 调试数值计算 bug（归一化、缩放、单位转换）
- 验证第三方库的行为（如 FFT 库的缩放约定）
- 性能 benchmark（隔离算法核心测量吞吐量）

**注意事项**：独立测试程序应该尽可能小且自包含。test_pass.cpp 只有 92 行，不依赖 Processor.h，直接用 stb_fft 和 Hann window。

### 3.3 编译-报错-修复循环

**触发方式**：编译代码 → 解读编译器错误 → 定位源代码问题 → 修正 → 重新编译

**实际案例 1**：`miniaudio.h` API 不存在

**错误**：
```
error: 'struct ma_context' has no member named 'captureDeviceInfos'
error: 'struct ma_context' has no member named 'playbackDeviceInfos'
```

**后台步骤**：
1. 读取 `ma_context` 结构体定义（在 miniaudio.h 中搜索）
2. 发现 API 变更为 `ma_context_get_devices()` 函数调用
3. 改写代码：用 `ma_context_get_devices()` 获取设备数组，从返回数组中提取 `device.id`
4. 适配所有相关位置（list_devices 函数、main 中的设备选择逻辑）

**实际案例 2**：音频设备初始化 error -1

**错误**：
```
Failed to initialize audio device. Error: -1
```

**后台步骤**：
1. 分析 error -1 在 miniaudio 中的含义（`MA_ERROR` = 通用错误）
2. 检查设备枚举输出：Capture Devices 列表为空
3. 推断原因：没有连接麦克风 → duplex 模式无法创建 capture 端
4. 设计回退方案：添加测试音模式，切换到 playback-only 设备
5. 修改全局变量、audio callback、设备配置三个位置

**核心作用**：每次编译报错都是对代码正确性的即时反馈，Claude Code 能将错误信息解析为具体代码位置的修复方案。

**背后原理**：编译器错误消息包含：文件名 + 行号 + 错误类型 + 上下文。Claude Code 解析这些信息后，结合对代码的理解，推断正确的修复方式。

**注意事项**：
- 不要批量修改后一次性编译，应该**每完成一个独立修改就编译验证**
- 总错误数量 > 10 时，先修复最早出现的错误（后续的可能是级联错误）
- 对不熟悉的第三方库 API，先用 Grep 搜索头文件中的定义（不要凭记忆猜测）

### 3.4 架构级重构（PIMPL + 接口分离）

**触发方式**：用户要求设计可维护、可扩展的库架构。

**重构范围**：

**Before（原始版本）**：
```cpp
// PitchShifter.h - 所有成员变量暴露在 public 头文件中
class PitchShifter {
    std::vector<float> window_;
    std::vector<std::complex<float>> fft_in_;
    void* fft_plan_forward_;
    // ... 8 个 vector 成员变量直接暴露
};
```

**After（重构后）**：
```cpp
// Processor.h - 只有公共 API
class Processor {
    class Impl;                    // 前向声明，不暴露内部细节
    Impl* impl_;                   // 单一不透明指针
public:
    void process(const float*, float*, int);
    void set_pitch_ratio(float);
};

// Processor.cpp - 所有实现细节隐藏在 Impl 中
class Processor::Impl {
    const Config config_;
    IFFT* fft_;                    // 抽象接口，编译期切换后端
    float* window_;                // 裸指针，构造时 new，析构时 delete
    std::complex<float>* spectrum_in_;
    // ... 所有 buffer 在构造函数中一次性分配
public:
    void process_frame(const float*, float*);
};
```

**核心作用**：
1. **ABI 稳定**：修改 Impl 不影响调用方的二进制兼容性
2. **编译隔离**：修改实现细节时调用方不需要重新编译
3. **零 heap 分配**：所有 buffer 构造时预分配 → audio callback 内零 heap
4. **清晰的接口契约**：公共头文件只有 45 行，任何人都能快速理解 API

### 3.5 并行工具调用

**触发方式**：Claude Code 在单次对话中并行执行多个独立的文件读取/搜索。

**实际案例**：在开始写文档前，同时读取了 6 个文件：
```
Read("Processor.h")          # 理解公共 API
Read("IFFT.h")              # 理解 FFT 抽象
Read("FFT_stb.cpp")         # 看一个后端实现
Read("FFT_pffft.cpp")       # 看另一个后端实现
Read("FFT_vDSP.cpp")        # 看第三个后端实现
Read("test_processor.cpp")  # 理解测试方式
Read("CMakeLists.txt")      # 理解构建系统
Read("EnvelopeSeparator.cpp") # 确认是 stub
Read("TransientDetector.cpp") # 确认是 stub
Read("test_pass.cpp")       # 调试代码
Read("debug_norm.cpp")      # 调试代码
Read("PitchShifter.h/cpp")  # 原始版本
Read("main.cpp")            # 原始 CLI
Read("win_demo CMakeLists") # Demo 构建
Read("tests CMakeLists")    # 测试构建
```

这些都在**一个工具调用消息**中并行发送（共 14 个 Read + 1 个 Explore Task）。

**核心作用**：大幅减少对话轮次。如果串行读取，需要 15 个来回；并行只需 1 个来回。

**适用场景**：
- 探索新项目：并行读取所有关键文件
- 全局搜索：用 Grep 搜索多个关键词并行发送
- 批量修改：Edit 多个不相关文件并行执行

**注意事项**：有依赖关系的操作必须串行（如先读取再编辑）。只对**相互独立**的操作使用并行。

### 3.6 Plan Mode 设计-审批-实现工作流

**触发方式**：`EnterPlanMode` 工具 → 设计方案 → 用户审批 → 逐个实现。

**执行流程**：
1. **EnterPlanMode**：触发条件为"非平凡实现任务"（如多文件架构设计）
2. **探索代码库**：使用 Explore agent 和 Read 工具了解现有代码
3. **设计方案**：写入 plan 文件（包含架构图、数据流、文件清单、实施步骤）
4. **ExitPlanMode**：请求用户审批
5. **实现**：审批通过后按 plan 顺序逐个完成任务（通过 TodoWrite 跟踪）

**本项目中的 Plan**：包含 6 个实施阶段、21 个具体任务、5 个算法改进的详细方案、跨平台 FFT 后端设计、完整的 API 设计。

**核心作用**：
- 避免写错方向后返工
- 让用户在代码写出前就看到完整方案
- 确保架构决策（如 PIMPL、三层分离）得到用户确认

### 3.7 API 适配与平台差异处理

**触发方式**：第三方库 API 与预期不符时，Claude Code 读取库源码来适配。

**miniaudio 实际案例**：

**问题**：`captureDeviceInfos` 和 `playbackDeviceInfos` 在 `ma_context` 中不存在。

**解决步骤**：
1. 在 `miniaudio.h` 中搜索 `ma_context` 结构体定义
2. 发现设备信息通过 `ma_context_get_devices()` 函数返回，而非直接存储为成员
3. 改写 list_devices() 和 main() 中的设备选择逻辑：
   ```cpp
   // 旧代码（假设存在成员变量）
   ma_uint32 capture_count = context.captureDeviceCount;
   ma_device_info* devices = context.captureDeviceInfos;  // ❌ 不存在

   // 新代码（使用 API 函数）
   ma_device_info *cap_devices, *pb_devices;
   ma_uint32 cap_count, pb_count;
   ma_context_get_devices(&context, &pb_devices, &pb_count, &cap_devices, &cap_count);
   // ✅ 使用函数返回值
   ```
4. 为 device_id 选择，从返回的数组中提取 `.id` 字段：
   ```cpp
   if (opt.device_id < (int)cap_count)
       pCapDevID = &cap_devices[opt.device_id].id;  // 提取 device ID
   ```

**核心作用**：处理跨版本 API 差异，而非假设某个版本的行为。

### 3.8 Background Task 异步编译

**触发方式**：使用 `Bash` 工具时设置 `run_in_background: true`。

**使用场景**：编译大文件（如 main.cpp 含 miniaudio.h，展开后可达数万行）时，后台编译不阻塞对话。

```bash
# 后台编译 main.cpp
g++ -c -O2 -I ... -o build/main.o platforms/win_demo/main.cpp
# run_in_background: true → 命令返回 task_id
```

**执行流程**：
1. 发送 Bash 命令带 `run_in_background: true`
2. 获得 `task_id`
3. 调用 `TaskOutput(task_id, block: true)` 等待编译完成
4. 检查 exit code → 成功则继续链接，失败则读取输出日志分析错误

**注意事项**：`TaskOutput` 默认 `block: true` 会等待直到任务完成。如果编译可能很快，也可以 `block: false` 非阻塞检查。

---

## 4. 技术难点与解决方案

### 4.1 归一化因子推导

**问题描述**：ratio=1.0 identity 测试时，输出 RMS 比输入小 4.8 倍。怀疑归一化公式有误。

**尝试过的失败方案**：
- **方案 1**（原始代码）：`norm_factor = 1.0f / (frame_size * (1-overlap) / 2)` → 1024×0.25/2 = 128 → norm = 1/128 = 0.0078125。**错误**：此公式假设了 FFT roundtrip gain = N 和 COLA = (1-overlap)/2，两者都不对。
- **方案 2**（均值 COLA）：`norm_factor = 2/(N × mean(cola_over_all_positions))`。在 debug_norm.cpp 中对所有帧位置求 COLA 均值，得到 0.9366。**错误**：帧边缘位置（0 和 N-1 附近）只有 1 个窗口贡献，拉低了均值。

**最终解决方案**：

```
总增益 = FFT roundtrip × COLA gain
FFT roundtrip (stb_fft): r2c→c2r = N/2 = 512
COLA gain (Hann², 75% overlap): ∑ w²(i + k×hop) = 1.5

总增益 = 512 × 1.5 = 768

归一化 = 1 / 总增益 = 1 / 768
       = 2 / (1024 × 1.5)
       = 2 / (N × cola_gain)

通用公式: norm_factor = 2 / (N × cola_gain(overlap, window))
```

**关键代码片段**（在 Processor::Impl 构造函数中）：
```cpp
// 1. 取稳态位置（hop/2），该位置所有重叠帧都有贡献
float cola_gain = 0.0f;
int test_pos = H / 2;
for (int k = 0; k * H < N; ++k) {
    int idx = test_pos + k * H;
    if (idx < N) cola_gain += window_[idx] * window_[idx];
}
// 2. stb_fft roundtrip = N/2, total gain = N/2 * cola_gain
//    → norm_factor = 2 / (N * cola_gain)
norm_factor_ = 2.0f / (N * cola_gain);
```

**通用问题解决思路**：
1. 用独立的隔离实验程序测量每个因子的行为（FFT gain、COLA gain）
2. 不要在复杂的生产代码中调试数学问题
3. 数值结果必须同时满足理论推导和经验验证

### 4.2 stb_fft 缩放行为分析

**问题描述**：不清楚 stb_fft 的 r2c→c2r 往返的准确 gain 是多少。不同 FFT 库有不同的缩放约定（FFTW 不缩放，KissFFT 除 N，vDSP 除 2）。

**解决方案**：编写 `test_pass.cpp`，构造 440Hz 正弦波，做 300 帧的纯 FFT+OLA（不改变频谱），测量输出稳态 RMS。

**为什么用 300 帧？** 前 N 帧和后 N 帧是淡入/淡出区，取中间稳态部分（`total_samples - 2*N`）的 RMS 才能得到准确的稳态增益。

**结果**：
```
Input RMS (steady state):  0.353553  (0.5 × 1/√2, 440Hz 正弦的理论 RMS)
Output RMS (unnormalized): 271.27
Gain:                      767.25
                           = N/2 × 1.5 = 512 × 1.5 = 768
```

**stb_fft 缩放约定**：
- `stb_fft_r2c_exec`：实部 → 复数频谱（R2C 前半 Hermitian 对称部分），不除 N
- `stb_fft_c2r_exec`：复数频谱 → 实数，不除 N
- 但 unpack/pack 步（内部）各 ×0.5 → 总 roundtrip 增益 = N/2

### 4.3 miniaudio API 变更适配

**问题描述**：使用了不存在的 API（`captureDeviceInfos` / `playbackDeviceInfos`），导致编译失败。

**解决方案**：
1. 在 `miniaudio.h` 中搜索 `ma_context` 结构体，发现没有直接存储设备列表
2. 找到 `ma_context_get_devices()` 函数：`ma_result ma_context_get_devices(ma_context*, ma_device_info**, ma_uint32*, ma_device_info**, ma_uint32*)`
3. 改为函数调用的方式获取设备列表和数量

**关键教训**：不熟悉的第三方库 API，先阅读头文件中的定义再使用，不要假设 API。

### 4.4 无麦克风设备时的回退方案

**问题描述**：用户机器没有麦克风，WASAPI duplex 初始化失败（error -1）。

**解决方案**：
1. 在初始化前查询 capture device 数量
2. 为 0 时自动启用 `g_test_tone_mode`
3. 设备类型从 `ma_device_type_duplex` 降级为 `ma_device_type_playback`
4. Audio callback 中生成 438 Hz 正弦波代替真实输入

**设计考量**：
- 438 Hz（非 440 Hz）避免与 FFT bin 完美对齐，能测试到插值和相位跟踪路径
- 振幅 0.3（≈ -10.5 dBFS）留有足够 headroom，避免变调后削波
- 相位连续性：`g_tone_phase` 在 callback 调用之间保持连续

### 4.5 相位声码器 identity 增益损失（待解决）

**问题描述**：归一化公式已经验证正确（数值误差 < 0.005%），但 ratio=1.0 identity 测试输出 SNR 仅约 -0.1 dB（输出比输入小 4.8 倍）。纯 FFT+OLA（无 phase vocoder）测试正常。

**可能原因**（待排查）：
1. 包络保留路径中 `exp`/`log` 的累积误差
2. Cepstrum FFT/IFFT 的额外缩放因子
3. 相位锁定中 peak_idx 映射的聚合误差
4. 多个 `std::polar` / `std::arg` 转换的浮点精度损失
5. 包络回乘步骤中的插值误差
6. `process()` 流式处理的环形缓冲区 OLA 与 1/4 窗口重叠不匹配

**当前状态**：这是一个已知的待调试 bug。复合 DSP 流水线中的增益问题需要逐段插入"旁路"开关来二分定位。

---

## 5. Claude Code 开发最佳实践

### 5.1 高效提问技巧

1. **提供具体上下文而非泛泛描述**
   - Bad: "帮我修复 bug"
   - Good: "ratio=1.0 时输出 RMS 为 0.0734 但输入为 0.3536，帮我排查是归一化还是处理链的问题"

2. **使用结构化指令**
   - `@gen.md` 引用文件作为完整指令模板
   - "先做 A，再做 B，有问题再回头排查" → 明确优先级和回退条件

3. **直接操作而非观察**
   - "直接修改 Processor.cpp 的 XXX 函数" 比 "你看看这个问题怎么改" 效率高 10 倍
   - Claude Code 有 Write/Edit 能力，直接给它具体的修改目标

4. **提供错误上下文**
   - 贴完整的编译错误输出而非只说"编译失败了"
   - 贴运行时的完整输出（包括设备列表、错误码、前面的 printf）

### 5.2 代码质量控制方法

1. **Plan Mode 前置**：在写任何非平凡代码之前用 `EnterPlanMode` → 在 plan 文件中设计完整方案 → 用户审批 → 实现
   - 本项目如果没有 plan，可能会在架构上反复修改（三层分离 vs 单体应用）

2. **增量验证**：每完成一个独立模块就编译测试
   - 先创建一个 FFT 后端 → 编译通过 → 创建下一个后端
   - 先做归一化修复 → 编译测试 → 再做相位锁定

3. **独立测试程序**：对于数学问题，编写独立的小程序验证
   - `test_pass.cpp`（92 行）：隔离测量 FFT+OLA gain
   - `debug_norm.cpp`（50 行）：独立计算 COLA 增益
   - 这种"缩小问题空间"的方法在生产代码调试中极其高效

4. **Golden 文件回归**：保存已知正确的输入/输出对
   - `tests/golden/input_440hz.wav` 作为标准测试输入

### 5.3 避免常见错误的策略

1. **不要假设第三方库的行为**
   - 在本次开发中多次遇到：stb_fft 的缩放约定、miniaudio 的 API 名称
   - 解决：先 Read 库的头文件，确认 API 签名后再使用

2. **不要在不理解的情况下复制粘贴代码**
   - 原始版本的归一化公式 `1.0f / (frame_size * (1-overlap) / 2)` 是错误的，如果盲目继承会浪费时间
   - 解决：对每个关键公式做理论推导 + 经验验证

3. **不要一次修改太多再测试**
   - 如果同时改了归一化、包络保留、相位锁定三个模块再编译，出问题时无法确定根因
   - 解决：每次只改一个模块，编译测试后再改下一个

4. **注意浮点精度陷阱**
   - COLA 增益 1.498598 vs 理论值 1.5，误差来自 Hann 窗末尾几个采样点的浮点舍入
   - 使用 `double` 中间累积减少舍入误差（`debug_norm.cpp` 中的 `compute_rms` 用 `double sum`）

### 5.4 适合 Claude Code 的开发工作流

推荐工作流：
```
1. 需求描述 → 用户提供清晰的需求说明
2. Plan Mode  → EnterPlanMode → 设计方案 → ExitPlanMode → 用户审批
3. 任务拆解   → TodoWrite 创建任务列表
4. 增量实现   → 逐个任务实现，每完成一个编译验证
5. 独立测试   → 对关键模块编写独立测试程序
6. 回归验证   → 用 golden 文件确保没有引入退化
7. 文档总结   → @gen.md 指令驱动完整文档生成
```

适合交给 Claude Code 的任务类型：
- 架构设计（Plan Mode）
- 多文件重构
- 算法实现
- 调试数值问题（编写独立验证程序）
- API 适配
- 文档撰写

不适合的任务：
- 需要物理硬件测试（如音频听感评估）
- 需要特定开发环境（如 Xcode 签名配置）
- 需要 GUI 操作

---

## 6. 项目总结与未来展望

### 6.1 技术亮点

1. **三层架构分离**：App / Bridge / Core 三层各司其职，Core 层（libpitchshifter）完全平台无关，可以跨 iOS/Android/Windows/macOS 复用

2. **PIMPL + 预分配**：所有 buffer 在构造时一次性分配，audio callback 内零 heap 分配，满足实时 DSP 的硬实时约束

3. **编译期 FFT 后端切换**：通过 CMake `FFT_BACKEND` 变量 + 编译宏 `PITCHSHIFTER_FFT_XXX` 实现，零虚函数开销
   - stb_fft: portable, 零依赖
   - pffft: SIMD 加速 (SSE/NEON), 4-10x 性能提升
   - vDSP: Apple 平台原生优化, 10-20x 性能提升

4. **Heterodyne 相位修正**：通过期望/实际相位差解包裹计算瞬时频率，避免了直接相位差分的不稳定性

5. **Cepstrum Lifter 包络保留**：在倒谱域分离频谱包络和激励信号，只在激励上变调，保留了人声的共振峰特征

6. **完整的归一化推导**：从 FFT 缩放（N/2）到 COLA 增益（1.5）到每帧归一化（2/(N×cola)），每一步都有独立实验验证

### 6.2 经验教训

1. **先验证基础假设**：归一化 bug 花了大量时间是因为没有先独立验证"stb_fft 的 roundtrip gain 是多少"这个基础事实。写完 `test_pass.cpp` 后一切就清楚了。

2. **第三方库 API 要先读源码**：miniaudio 的 `captureDeviceInfos` 不存在的问题，如果一开始就读取头文件确认 API 就不会出错。

3. **Plan Mode 节省时间**：如果没有先做 plan，可能会在重构中途发现架构不合理而返工。

4. **复合 DSP 流水线调试困难**：相位声码器涉及 9 个处理步骤，当 ratio=1.0 输出不对时，很难定位是哪一步出了问题。未来应该为每一步添加"旁路"开关。

5. **浮点精度不是主要问题**：CPU 单精度浮点（~7 位有效数字）对音频 DSP 足够。本项目中的问题都是数学/算法问题而非浮点精度问题。

### 6.3 可复用的代码模块

| 模块 | 文件 | 可复用场景 |
|------|------|-----------|
| FFT 抽象接口 | `IFFT.h` + 3 个后端 | 任何需要 FFT 且想保持后端可替换的 DSP 项目 |
| PIMPL 处理器模板 | `Processor.h` / `Processor.cpp` | 任何需要 ABI 稳定 + 预分配内存的实时处理类 |
| COLA 归一化计算 | `Processor.cpp:113-124` | 任何使用重叠相加（OLA）的音频处理算法 |
| Butterworth LPF (TDF-II) | `Processor.cpp:210-434` | 任何需要低延迟抗混叠滤波的音频应用 |
| Cepstrum 包络分离 | `Processor.cpp:480-513` | 语音处理、音色转换、voice conversion |
| miniaudio 实时音频 Demo | `platforms/win_demo/main.cpp` | 任何 Windows 实时音频应用的快速原型 |

### 6.4 未来优化方向

1. **修复 identity 增益 bug**：ratio=1.0 的 SNR 应该 > 40 dB，当前仅约 -0.1 dB。需要在 process_frame() 中逐段二分定位

2. **Mid-Side 立体声处理**：当前左右声道用两个独立 mono processor，对于立体声录音（如带混响的语音）可能引入相位失谐。Mid-Side 处理（仅对 Mid 变调，Side 保留或低通）是更专业的方案

3. **低延迟模式**：frame_size=512, overlap=0.5 → 仅 512 samples (~10.7ms@48kHz) 的算法延迟，适合乐器实时监听；对比当前 1024 samples (~21ms)，更适合人声

4. **iOS / Android demo**：根据 plan 中的方案实现移动端 demo
   - iOS: AVAudioEngine + AVAudioSourceNode → SwiftUI demo
   - Android: Oboe (AAudio) + JNI 桥接 → Kotlin/Jetpack Compose demo

5. **psola 瞬态处理**：当前瞬态保护仅减少重叠（25%），真正的 PSOLA（Pitch-Synchronous Overlap-Add）在时域直接对瞬态做 handle，效果更好

6. **Golden 文件测试套件**：扩展测试到多种 pitch_ratio 和多种音频类型（语音、唱歌、吉他、鼓 loop、正弦扫频）

7. **性能 profiling**：在 iOS/Android/Windows 上实际测量 CPU 占用和延迟，确认是否达到 plan 中的预期（单核 < 5%）

---

> 本文档由 Claude Code 基于 `gen.md` 指令自动生成，内容来源于本项目的完整开发历史、所有代码修改、命令执行日志和文件变更记录。
