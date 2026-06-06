# PitchShifter 个性化阶梯式学习文档

> **文档目标**：基于用户画像（Python 熟练 + C++ 零基础 + 音频知识扎实 + 移动端零经验），带你从零开始，
> 通过 **PitchShifter 项目**系统掌握「算法优化 → PC 端部署 → 移动端部署」全流程。
>
> **使用方式**：按 Stage 0 → Stage 6 顺序阅读和实操，每阶段有检查点确认理解。所有 C++ 概念均有 Python 类比，
> 所有术语均有括号解释。如果你的 Python 还不错、但对 C++ 完全陌生——这篇文章就是为你写的。

---

## 用户画像前置说明

本文假设你具备以下背景：

| 技能 | 程度 | 对本文的影响 |
|------|------|-------------|
| Python | 熟练 | 用 Python 代码作为所有 C++ 概念的类比基准 |
| C++ | 零基础 | 所有 C++ 概念从零开始解释，不含默认假设 |
| 音频/DSP | 扎实（熟悉 STFT、FFT、滤波器等概念） | Stage 2 的算法讲解可以较快节奏 |
| 移动端 | 零经验 | Stage 6 从 Android/iOS 基础概念开始 |

---

## Python ↔ C++ 速查对照表

贯穿全文使用此表。遇到不理解的 C++ 语法时，来这找 Python 对应物。

| 概念 | Python | C++ | 说明 |
|------|--------|-----|------|
| 类型声明 | `x: float = 1.0` | `float x = 1.0f;` | C++ 必须声明类型，且后面加分号 |
| 变量赋值 | `x = 42` | `int x = 42;` | C++ 每个变量有固定类型，不能 `x = "hello"` 后再赋值数字 |
| 函数定义 | `def f(a, b): return a+b` | `float f(float a, float b) { return a+b; }` | C++ 必须声明参数类型和返回值类型 |
| 类定义 | `class Foo:` | `class Foo { ... };` | C++ 的类定义必须在结尾加 `};` 分号 |
| 数组/列表 | `arr = [0]*1024` | `float* arr = new float[1024];` | C++ 原始数组需手动 `new` 分配, `delete[]` 释放 |
| 导入模块 | `import numpy` | `#include <cmath>` | C++ 用 `#include` 引入头文件 |
| None | `None` | `NULL` 或 `nullptr` | C++11 以后推荐用 `nullptr` |
| 打印 | `print(x)` | `printf("%f\n", x);` | C++ 格式化输出 |
| 循环 | `for i in range(10):` | `for (int i = 0; i < 10; ++i)` | C++ 三要素：初始化；条件；步进 |
| 条件 | `if x > 0:` | `if (x > 0)` | C++ 条件必须用 `()` 包裹 |
| 字符串 | `"hello" + "world"` | `std::string("hello") + "world"` | C 原生字符串只能 `strcmp` 比较，`std::string` 才是"Python 风格"字符串 |
| 字典 | `{"key": value}` | `std::map<std::string, int>` | C++ 标准库有 map，但别急，本文目前不涉及 |
| None 检查 | `if x is None:` | `if (ptr == nullptr)` | 指针检查 |
| 内存回收 | 自动 GC（垃圾回收） | 手动 `delete` / `delete[]` | C++ 的核心区别：你分配，你释放 |

---

## Stage 0: 环境准备（必须先做）

### 学习目标
在 Windows 上成功编译 PitchShifter 项目，生成 `libpitchshifter.a`（静态库）和 `pitchshift_demo.exe`。

### 0.1 先理解：C++ 的构建工具链（g++、ar、CMake 各司何职）

在碰具体命令之前，先把三个工具的角色搞清楚。这是 Python 开发者上手 C++ 最大的认知门槛：
**Python 没有"构建"这个概念 — 写完 `.py` 直接 `python` 就能跑。C++ 不行，必须先加工成机器能读的二进制文件。**

---

#### 0.1.1 为什么 Python 不需要构建？

Python 代码的执行路径：

```
hello.py ──→ python hello.py ──→ CPython 解释器逐行翻译成字节码 → 执行
              ^-- Python 自带解释器，运行时完成一切
```

C++ 代码的执行路径：

```
hello.cpp ──→ g++ hello.cpp ──→ hello.exe ──→ 操作系统直接执行（无需解释器）
              ^-- g++ 负责把源码翻译成机器码     ^-- 独立的二进制文件，发给别人就能跑
```

**关键差异**：
- Python 的 `.py` 是"给解释器看的脚本" — 代码和数据一个格式，解释器现场读现场执行
- C++ 的 `.exe` 是"给 CPU 看的机器码" — CPU 不需要翻译，直接执行

所以 Python 里 `pip install` 只是把 `.py` 文件复制到某个目录，运行时解释器现场读。
C++ 里你必须先把 `.cpp` **加工** 成 `.exe`，这个过程就叫 **构建（Build）**。

---

#### 0.1.2 g++ — 编译器和链接器（一个工具，两份职责）

**Python 类比**：`g++` 有点像 `python -m py_compile`（把 `.py` 编译成 `.pyc` 字节码），但这种类比只能帮你理解一半——C++ 还多一步**链接（Link）**，Python 没有完全对应的概念。

g++ 的两份职责：

**职责一：编译（Compile）— `.cpp` → `.o`**

```
mylib.cpp  ──→  g++ -c mylib.cpp  ──→  mylib.o
(人类可读的源码)                        (二进制目标文件，CPU 能部分理解)
```

- `-c` 参数（compile only）告诉 g++："只编译这个 `.cpp`，别急着链接"
- `.o` 文件（Object File，目标文件）包含：编译好的机器码 + **符号表（Symbol Table）**
- **符号表像什么？** 像 Python 模块的 `__all__` 列表：记录了"我向外提供了哪些函数"和"我还需要哪些函数"
- 每个 `.cpp` **独立编译**，互不通信。`mymath.cpp` 编译时完全不知道 `test.cpp` 在写什么

**职责二：链接（Link）— `.o` + `.o` → `.exe`**

```
mymath.o  ──╮
            ├──→  g++ mymath.o test.o -o test.exe  ──→  test.exe
test.o   ──╯                                              (完整的可执行文件)
```

- 链接器（Linker）的工作：读取所有 `.o` 文件里的符号表，把"我需要 `my_add` 函数"和"我这里提供了 `my_add` 函数"配对，把所有零件组装成一个完整程序
- **Python 类比**：链接 ≈ Python 在 `import` 时把模块名解析到实际的内存对象。区别：C++ 在程序运行**之前**做解析（编译时），Python 在运行**当时**做（运行时）

**两阶段 vs 一键完成**：

```bash
# 两阶段 — 让你看清每一步在干什么
g++ -c mymath.cpp                 # .cpp → .o（编译）
g++ -c test.cpp                   # .cpp → .o（编译）
g++ mymath.o test.o -o test.exe   # .o + .o → .exe（链接）

# 一键完成 — 方便，但掩盖了内部细节
g++ mymath.cpp test.cpp -o test.exe  # 自动完成编译+链接
```

**你什么时候用 g++？** 任何需要把 `.cpp` 变成可执行程序的时候。整个 PitchShifter 项目的"加工过程"核心就是反复调用 g++（有时带 `-c` 只编译，有时不带直接编译+链接）。

---

#### 0.1.3 ar — 静态库打包器（把多个 .o 打包成 .a）

**Python 类比**：`ar` 相当于把多个 `.pyc` 文件打成一个 `.zip`，这样别人只需一个文件就能用你所有的函数。更准确地说：`ar` ≈ `python setup.py bdist_wheel`，把编译产物打包成**可分发的格式**。

```
Processor.o  ──╮
FFT_stb.o    ──┤
Envelope.o   ──┼──→  ar rcs libpitchshifter.a   ──→  libpitchshifter.a
Transient.o ──╯                                       (静态库，一个文件包含所有 .o)
```

**ar 参数速记**：`ar rcs` = **r**eplace（替换/添加文件）+ **c**reate（创建库文件）+ **s**ymbol（生成符号索引，让链接器能快速查找）。

**为什么要打包成 .a？**
1. **分发方便**：别人用你的库只需一个 `.a` 文件 + 对应的 `.h` 头文件，不需要你的 `.cpp` 源码
2. **组织清晰**：一个项目可能有 50 个 `.o` 文件，打包成 1 个 `.a` 让链接时只写 1 个文件名
3. **`.a` 不能直接运行**：它不是可执行文件——它是一堆 `.o` 的集合体，必须被"链接进"某个 `.exe`（或另一个 `.a`）才有意义

**你什么时候用 ar？** 当你写了一个库（比如 PitchShifter 变调算法），想让别人或自己其他程序复用它时。本项目里 `ar` 把算法部分打成 `libpitchshifter.a`，测试程序和 demo 程序再链接这个 `.a` 调用算法。

---

#### 0.1.4 CMake — 构建系统（替你写 g++ 和 ar 命令的脚本）

**Python 类比**：CMake 相当于 `setup.py` 或 `pyproject.toml` — 它是"构建说明书"，描述项目怎么编译。

**CMake 自己不会编译任何东西。** 这是新手最容易误解的点。CMake 做的事分两步：

1. 读取 `CMakeLists.txt`（你的"构建说明书"）
2. 生成一个 **Makefile**（或 Ninja build file、Visual Studio 解决方案文件 ``.sln`）——Makefile 里面才是具体的 g++/ar 命令
3. 然后 `make`（或 `ninja`、MSBuild）去读取这份 Makefile，真正执行那些 g++ 和 ar 命令

```
CMakeLists.txt ──→ cmake ──→ Makefile ──→ make ──→ 调用 g++、ar ──→ .exe
    (说明书)      (翻译)      (命令清单)    (执行者)    (干活的)        (产物)
```

**你为什么需要 CMake？** 因为手动写 g++/ar 命令太繁琐：

```bash
# 你手动要做的事 — 5 步 × 每个 .cpp 一个命令 = 10+ 条命令
g++ -c -O2 -DPITCHSHIFTER_FFT_STB -I D:/Code/pitchshift/libpitchshifter/include ^
    -I D:/Code/pitchshift -o D:/Code/pitchshift/build/Processor.o ^
    D:/Code/pitchshift/libpitchshifter/src/Processor.cpp
# ... 还有十几个类似命令 ...
ar rcs D:/Code/pitchshift/build/libpitchshifter.a ...
g++ -O2 ... -o test_processor.exe ...

# CMake 让你做的事 — 两条命令搞定
cmake -B build -G "MinGW Makefiles"
cmake --build build
```

**更重要的是**：如果换了电脑（Windows → Mac），或团队用了不同编译器（MSVC 代替 MinGW），CMake 写一套 `CMakeLists.txt` 就能自动适配——手动 g++ 命令得全部重写。

---

#### 0.1.5 三者关系全景图

```
                               CMakeLists.txt
                                    │
                                    ▼
                                 CMake  ←── 只负责"翻译"
                                    │
                                    ▼
                               Makefile ←── "指令清单"（里面全是 g++ 和 ar 命令）
                                    │
                                    ▼
                    ┌───────────────┼───────────────┐
                    │               │               │
                    ▼               ▼               ▼
      .cpp ──[g++ -c]──→ .o    .o ──[ar rcs]──→ .a
                          │                        │
                          └────[g++ 链接]──────────┘
                                    │
                                    ▼
                                 .exe
```

#### 0.1.6 Python ↔ C++ 工具速查

| 你要做的事情 | Python 用什么 | C++ 用什么 | 关键区别 |
|------------|-------------|-----------|---------|
| 运行代码 | `python main.py` | 先 `g++ main.cpp -o main.exe`，再 `./main.exe` | Python 省了一步，C++ 必须编译 |
| 编译为中间文件 | `python -m py_compile a.py` → `__pycache__/a.pyc` | `g++ -c a.cpp` → `a.o` | `.pyc` ≈ `.o`，都是编译中间产物 |
| 打包库 | `python -m build` → `.whl` | `ar rcs lib.a a.o b.o c.o` | `.whl` ≈ `.a`，都是库的打包格式 |
| 使用第三方库 | `pip install numpy`（下载 .whl 到 site-packages） | `g++ -lmylib`（编译时链接已安装的 .a 或 .so） | Python 运行时加载，C++ 编译时链接 |
| 描述如何构建 | `pyproject.toml` / `setup.py` | `CMakeLists.txt` | 都是"构建说明书" |
| 构建系统执行 | `pip` / `build`（读 setup.py → 调 python 编译） | CMake（读 CMakeLists.txt → 生成 Makefile）+ make（读 Makefile → 调 g++/ar） | C++ 多一层：CMake 先翻译再执行 |
| 安装到系统 | `pip install .` | `cmake --build build --target install` | 两阶段：先 `cmake` 生成，再 `--build` 执行 |

### 需要安装的工具

#### 1. MinGW-w64（GCC 编译工具链）

MinGW-w64 是 Windows 上的 GCC（GNU Compiler Collection）。它提供的核心工具：

- **`g++`**：C++ 编译器 + 链接器。承担 0.1.2 中描述的"编译"和"链接"两份职责。
- **`ar`**：静态库打包器。承担 0.1.3 中描述的"把 .o 打包成 .a"的工作。

**下载**：从 [winlibs.com](https://winlibs.com/) 下载最新版（选择 `x86_64-posix-seh` 版本）。

**安装步骤**：
1. 解压到某个无空格的路径，如 `D:\mingw64\`（**避坑：不要放到 `Program Files`，空格会导致后续路径问题**）
2. 将 `D:\mingw64\bin` 添加到系统 PATH：
   - Win+R → `sysdm.cpl` → 高级 → 环境变量
   - 在"用户变量"或"系统变量"的 `Path` 中添加 `D:\mingw64\bin`
   - 确定保存，关闭所有已打开的终端窗口

**验证安装**：
```bash
# 在新终端中执行
g++ --version
# 预期输出类似: g++.exe (MinGW-W64 x86_64-posix-seh) 14.2.0

ar --version
# 预期输出类似: GNU ar (GNU Binutils) 2.42

# 确认 PATH 配置正确
where g++
# 预期输出: D:\mingw64\bin\g++.exe
```

#### 2. CMake（构建系统）

CMake 是一个**构建系统生成器**（Build System Generator）。回顾 0.1.5 的关系图：CMake 读 `CMakeLists.txt`，生成 Makefile；Makefile 才是真正指挥 g++ 和 ar 干活的命令清单。CMake 自己不碰任何编译器——打个比方：CMake 是"建筑师（画图纸）"，Makefile 是"施工队长（按图纸派活）"，g++ 和 ar 是"工人（实际干活）"。

**下载**：[cmake.org/download](https://cmake.org/download/)，下载 Windows x64 Installer。

**安装步骤**：
1. 运行安装程序
2. **重要**：安装时勾选 "Add CMake to the system PATH for all users"

**验证安装**：
```bash
cmake --version
# 预期输出类似: cmake version 3.30.3
```

#### 3. VS Code（编辑器和调试器）

如果你已经有 VS Code，确保安装 **C/C++ Extension Pack**（Microsoft 出品）。

### 0.2 实操：首次编译项目

> **现在动手**：下面的每一条命令都对应 0.1 节里讲的某个工具（g++ 编译、ar 打包、g++ 链接）。
> 执行时刻意想一下"这一步是在调用 g++ 的编译职责还是链接职责"、"这一步要不要 ar"——这样工具链的概念就真的变成你自己的了。

```bash
# 进入项目目录
cd D:\Code\pitchshift

# 确保 build 目录存在
mkdir build

# ===== 方法 A：手动 g++ 逐步编译（推荐新手，理解每一步）=====

# Step 1: 编译 Processor.cpp → Processor.o
# -c: 只编译不链接（compile only）
# -O2: 优化等级 2（生成的代码更快，不影响调试）
# -I: 添加头文件搜索路径（类似 Python 的 sys.path.append）
g++ -c -O2 -DPITCHSHIFTER_FFT_STB ^
    -I D:/Code/pitchshift/libpitchshifter/include ^
    -I D:/Code/pitchshift ^
    -o D:/Code/pitchshift/build/Processor.o ^
    D:/Code/pitchshift/libpitchshifter/src/Processor.cpp

# Step 2: 编译 FFT_stb.cpp → FFT_stb.o
g++ -c -O2 -DPITCHSHIFTER_FFT_STB ^
    -I D:/Code/pitchshift/libpitchshifter/include ^
    -I D:/Code/pitchshift ^
    -o D:/Code/pitchshift/build/FFT_stb.o ^
    D:/Code/pitchshift/libpitchshifter/src/fft/FFT_stb.cpp

# Step 3: 编译占位文件
g++ -c -O2 -DPITCHSHIFTER_FFT_STB ^
    -I D:/Code/pitchshift/libpitchshifter/include ^
    -o D:/Code/pitchshift/build/EnvelopeSeparator.o ^
    D:/Code/pitchshift/libpitchshifter/src/EnvelopeSeparator.cpp

g++ -c -O2 -DPITCHSHIFTER_FFT_STB ^
    -I D:/Code/pitchshift/libpitchshifter/include ^
    -o D:/Code/pitchshift/build/TransientDetector.o ^
    D:/Code/pitchshift/libpitchshifter/src/TransientDetector.cpp

# Step 4: 打包成静态库
# ar rcs = 创建(c) + 插入文件(r) + 生成索引(s)
ar rcs D:/Code/pitchshift/build/libpitchshifter.a ^
    D:/Code/pitchshift/build/Processor.o ^
    D:/Code/pitchshift/build/FFT_stb.o ^
    D:/Code/pitchshift/build/EnvelopeSeparator.o ^
    D:/Code/pitchshift/build/TransientDetector.o

# Step 5: 编译测试程序
g++ -O2 -DPITCHSHIFTER_FFT_STB ^
    -I D:/Code/pitchshift/libpitchshifter/include ^
    -I D:/Code/pitchshift ^
    -o D:/Code/pitchshift/build/generate_sine.exe ^
    D:/Code/pitchshift/tests/generate_sine.cpp

g++ -O2 -DPITCHSHIFTER_FFT_STB ^
    -I D:/Code/pitchshift/libpitchshifter/include ^
    -I D:/Code/pitchshift ^
    -o D:/Code/pitchshift/build/test_processor.exe ^
    D:/Code/pitchshift/tests/test_processor.cpp ^
    D:/Code/pitchshift/build/Processor.o ^
    D:/Code/pitchshift/build/FFT_stb.o ^
    D:/Code/pitchshift/build/EnvelopeSeparator.o ^
    D:/Code/pitchshift/build/TransientDetector.o
```

> **备注**：Windows 命令行中 `^` 是续行符，等价于 Linux Bash 的 `\`。

**预期输出**（无错误）：
- `build\Processor.o` — 算法核心的编译产物
- `build\FFT_stb.o` — FFT 后端的编译产物
- `build\libpitchshifter.a` — 静态库，其他程序可以链接它
- `build\generate_sine.exe` — 生成测试正弦波的独立程序
- `build\test_processor.exe` — 离线变调测试程序

**运行验证**：
```bash
# 生成测试用的 440Hz 正弦波
build\generate_sine.exe
# 预期输出: (生成 tests/golden/input_440hz.wav)

# 运行 identity 测试（变调比 = 1.0，不应改变音高）
build\test_processor.exe tests\golden\input_440hz.wav build\output_identity.wav 1.0
# 预期输出包含: SNR (ratio=1.0): ... dB 等字样
```

```bash
# ===== 方法 B：CMake 一键编译（更快，但不显式展示每一步）=====

cmake -B build -G "MinGW Makefiles"
cmake --build build

# 产物在同 build 目录下
```

### 本阶段避坑

1. **MinGW 版本**：必须选 `posix-seh` 而非 `win32-sjlj`。`win32` 版本的线程模型不支持 `std::thread`，后续如果用到会报错。
2. **路径空格**：不要将 MinGW 装在 `C:\Program Files\`，路径中的空格会让 `g++ -I "C:\Program Files\..."` 解析出错。
3. **`cmake -G` 参数**：如果没有 `-G "MinGW Makefiles"`，CMake 可能优先检测到 MSVC 而生成不兼容的构建文件。
4. **`-I` 路径**：Windows 下 `-I` 后面可以用 `/` 分隔路径（如 `D:/Code/pitchshift`），g++ 能正确处理。

### Stage 0 检查点

在继续 Stage 1 之前，确认以下事项：

- [ ] `g++ --version` 显示版本号，且 `where g++` 指向正确的 MinGW 路径
- [ ] `cmake --version` 正常工作
- [ ] `build\generate_sine.exe` 能成功生成 WAV 文件
- [ ] `build\test_processor.exe` 能成功处理文件
- [ ] 理解 `.cpp → .o → .exe` 的三步编译流程
- [ ] 能用自己的话说出 g++ 的双重职责（编译 .cpp→.o + 链接 .o→.exe）
- [ ] 能说清楚 ar 什么时候用（打包 .o 为 .a，给别人或自己复用）
- [ ] 能说清楚 CMake 和 g++ 的关系（CMake 不编译代码，它生成 Makefile 命令清单）

---

## Stage 1: 从 Python 到 C++ — 必需的基础概念

### 学习目标
理解 C++ 与 Python 的核心差异，并亲手写一个 `.h` + `.cpp` 的小程序编译运行。

### 1.1 编译型 vs 解释型

**Python 模式（解释型）**：
```
你写: hello.py  ──→  python hello.py  ──→  解释执行，逐行翻译
                     （CPython 解释器）
```

**C++ 模式（编译型）**：
```
你写: hello.cpp  ──→  g++ hello.cpp  ──→  hello.exe  ──→  直接运行
                      （编译+链接）         （二进制机器码，CPU 直接执行）
```

**关键区别**：
- Python 的 `.py` 文件本身就能运行（通过解释器）。C++ 必须先 **编译**（compile，`.cpp`→`.o`）再 **链接**（link，`.o`→`.exe`），然后运行 `.exe`。
- 编译后的 `.exe` 不依赖 Python 或 g++ 就能运行，是操作系统能直接执行的机器码。
- Python 启动快、开发快但执行慢。C++ 编译慢但执行快（通常快 10~100 倍）。

### 1.2 头文件 (.h) 和源文件 (.cpp) vs Python import

Python 里你写：
```python
# mylib.py
def add(a, b):
    return a + b

# main.py
from mylib import add   # 导入后即可用
print(add(1, 2))
```

C++ 里同样的功能需要两个文件：
```cpp
// mylib.h — 头文件（Header File），声明"有什么功能"
// 只写函数名、参数类型、返回值类型，不写函数体
float add(float a, float b);

// mylib.cpp — 源文件（Source File），实现"功能怎么做"
// 包含头文件，写出具体的代码逻辑
#include "mylib.h"

float add(float a, float b) {
    return a + b;        // 函数体在这里
}

// main.cpp — 使用者
#include "mylib.h"        // Python: from mylib import add

int main() {              // Python 的 if __name__ == "__main__":
    float result = add(1.0f, 2.0f);
    printf("%f\n", result);
    return 0;
}
```

**为什么 C++ 要分 .h 和 .cpp？**

Python 的 `import` 是运行时加载整个模块。C++ 的编译器（g++）对每个 `.cpp` 文件独立编译，需要 `.h` 告诉它"这个函数/类的签名是什么"，让编译器能检查类型（类型检查 Type Checking）。实际的函数代码可以在另一个 `.cpp` 文件里，最后链接时再合并。

**Python 类比**：可以把 `.h` 理解为 Python 的"类型存根"（`.pyi` 文件），只声明函数签名和类型。两者不完全相同（C++ 的 .h 是编译必需的），但概念上类似。

### 1.3 指针和内存管理

**什么是指针（Pointer）？**

指针是 C++ 最基础也最重要的概念。一个指针就是"存了一个内存地址的变量"。

**Python 类比**：Python 中所有变量本质上都是对象的引用。你可以用 `id()` 查看内存地址：
```python
>>> a = [1, 2, 3]
>>> id(a)
140234567890123           # 指向 [1,2,3] 的内存地址
>>> b = a                 # b 拿到同一个地址（浅拷贝）
>>> id(b)
140234567890123           # 同一个地址！
```

C++ 中，指针就是显式地操作这个地址：
```cpp
int x = 42;               // 一个整数变量，值 = 42
int* ptr = &x;           // ptr 是指针，存了 x 的内存地址（& 是取地址运算符）
// ptr 里面存的是: x 在内存中的位置（比如 0x7ffd1234abcd）

int y = *ptr;            // * 是解引用（dereference），读指针指向的值 → y = 42
*ptr = 100;              // 通过指针修改 x 的值 → x 现在是 100
```

| Python | C++ | 说明 |
|--------|-----|------|
| `id(obj)` 查看地址 | `&var` 取地址 | `&` 是"取地址"运算符 |
| `obj` 本身是引用 | `T*` 声明指针 | C++ 指针是显式的 |
| `obj.attr` 访问属性 | `*ptr` 解引用 | `*ptr` 读/写指针指向的值 |
| `obj = None` | `ptr = nullptr` | 空指针 |

**为什么需要指针？**

1. **大对象不复制**：`process(std::vector<float> data)` 每次调用会把整个数组复制一遍。用指针 `process(float* data, int size)` 只传 8 字节地址。
2. **动态分配**：`new float[1024]` 在堆（heap）上分配内存，返回一个指针，不会在函数返回时自动释放。

### 1.4 堆（Heap）vs 栈（Stack）分配

这是 C++ 和 Python 最根本的区别之一。

```
┌─────────────────────────┐
│        栈（Stack）        │ ← 函数局部变量，自动管理，速度快
│  int x = 42;            │    函数返回时自动销毁
│  float arr[100];        │    大小必须在编译时确定
│                         │    限制: ~1-8 MB（默认）
├─────────────────────────┤
│        堆（Heap）         │ ← 动态分配，手动管理，速度慢
│  float* p = new float[1024]; │  用 new 分配，必须 delete 释放
│  delete[] p;            │    大小可以在运行时决定
│                         │    限制: 整个系统可用内存
└─────────────────────────┘
```

**Python 类比**：Python 中所有对象都在堆上分配，由垃圾回收（Garbage Collector）自动释放。C++ 的栈分配在 Python 中没有直接对应物——它是真的在 CPU 的调用栈上分配，函数结束时"弹栈"自动回收，完全不经过任何 GC。

```cpp
void my_function() {
    int x = 42;            // 栈分配 — 函数结束时自动消失
    float* p = new float[1024];  // 堆分配 — 必须手动 delete[]
    // ... 使用 p ...
    delete[] p;            // 释放堆内存，忘记这行 = 内存泄漏
}
```

**本项目中的体现**：`Processor.cpp` 构造函数里有 20+ 个 `new` 调用，析构函数（Destructor）里有对应的 `delete[]`。所有 buffer 都在构造时一次性在堆上分配，之后 `process()` 调用时只读写这些 buffer，绝不 `new` 任何东西（实时音频的要求）。

### 1.5 CMake 与 g++/ar 的关系 — 把 Stage 0 的知识串起来

Stage 0 你已经知道：
- **g++** 是编译器和链接器（`.cpp` → `.o` → `.exe`）
- **ar** 是打包器（`.o` → `.a`）
- **CMake** 是说明书翻译器（`CMakeLists.txt` → `Makefile` → 实际的 g++/ar 命令）

现在从 Stage 0 的真实构建命令出发，看看 CMake 怎么帮你省掉这些手动操作。

**回忆 Stage 0 的手动构建**，你需要写 5 步 10+ 条命令。CMake 让你只需要 2 条：

```bash
cmake -B build -G "MinGW Makefiles"   # cmake 读 CMakeLists.txt，生成 Makefile
cmake --build build                    # make 读 Makefile，调用 g++ 和 ar
```

**CMake 帮你做了什么？** 逐条对比你就清楚了：

| 手动 g++ 的步骤 | CMake 自动处理的等价操作 |
|----------------|------------------------|
| `g++ -c -O2 -DPITCHSHIFTER_FFT_STB -I ... -o Processor.o Processor.cpp` | `add_library(pitchshifter ...)` → CMake 自动推算所有 `-I` 路径、优化标志、编译宏 |
| `g++ -c -O2 -DPITCHSHIFTER_FFT_STB -I ... -o FFT_stb.o FFT_stb.cpp` | 同上，CMake 知道项目中每个 `.cpp` 对应一个 `.o` |
| `ar rcs libpitchshifter.a *.o` | CMake 自动调用 ar，你甚至不需要显式写 `ar` 命令 |
| `g++ -O2 -o test_processor.exe test_processor.cpp *.o` | `add_executable(test_processor ...)` + `target_link_libraries(test_processor pitchshifter)` |
| `g++ -c -O2 -I .../miniaudio -o main.o main.cpp` | `target_include_directories(...)` → CMake 自动加 `-I` |

**关键理解**：CMake 不会替代 g++ 和 ar，它只是**帮你写出正确的 g++ 和 ar 命令**。如果你打开 CMake 生成的 `Makefile`，会发现里面就是一条条 `g++ -c -I ...` 和 `ar rcs ...` 命令，和你手动写的差不多——但 CMake 保证它们路径正确、顺序正确、标志一致。

**Python 类比总结**：

| Python | C++ | 作用 |
|--------|-----|------|
| `setup.py` | `CMakeLists.txt` | 描述项目结构和依赖 |
| `pip install -e .` | `cmake -B build && cmake --build build` | 构建并安装 |
| `requirements.txt` | `find_package(...)` | 声明依赖 |
| `python setup.py test` | `ctest` | 运行测试 |
| `python`（执行器） | g++（编译+链接）、ar（打包） | CMake 不执行代码——它写命令给 g++/ar 执行 |
| `pip wheel` → `.whl` | `ar rcs` → `.a` | 打包编译产物 |

**CMakeLists.txt 最小示例**：
```cmake
# cmake_minimum_required: 要求的最低 CMake 版本
cmake_minimum_required(VERSION 3.14)

# project: 项目名 + 语言
project(MyProject VERSION 1.0.0 LANGUAGES CXX)

# 设置要用哪些源文件
add_executable(my_program main.cpp utils.cpp)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 11)
```

**本项目中的 CMake 特色**：通过 `-DFFT_BACKEND=pffft` 在编译时选择不同的 FFT 库实现。

```bash
# CMake 命令
cmake -B build_pffft -G "MinGW Makefiles" -DFFT_BACKEND=pffft

# 等价于手动 g++ 时：
# (1) 把所有 -DPITCHSHIFTER_FFT_STB 换成 -DPITCHSHIFTER_FFT_PFFFT
# (2) 多加一个 FFT_pffft.cpp 的编译（代替 FFT_stb.cpp）
```

**一句话总结 CMake 的角色**：
> 如果 C++ 构建是一场烹饪 — **g++** 是炉灶（把原料加工熟），**ar** 是保鲜盒（把做好的菜打包备用），**CMake** 是菜谱翻译器（把人类可读的 `CMakeLists.txt` 翻译成炉灶能执行的精确烹饪步骤 `Makefile`）。

### 实操：手写一个小程序

首先创建练习用的目录：

```bash
mkdir D:\Code\pitchshift\learn
```

**练习一：单文件程序** — 把一个文件从头到尾过一遍。

```cpp
// 新建文件: D:\Code\pitchshift\learn\test_my_first.cpp
#include <cstdio>     // printf 函数声明（类似 Python import builtins）
#include <cmath>      // sinf 函数声明（类似 Python import math）

// 声明（声明: Declaration = 告诉编译器这个函数存在）
float my_add(float a, float b);

// main 函数（程序入口，类似 Python 的 if __name__ == "__main__" 下面的代码）
int main() {
    float x = 3.0f;         // 声明并初始化一个 float
    float y = 4.0f;
    float sum = my_add(x, y);          // 调用我们自己的函数
    float sine = sinf(3.14159f / 2.0f); // 调用标准库函数

    printf("sum = %.2f\n", sum);        // 打印结果（%.2f = 保留2位小数）
    printf("sin(pi/2) = %.2f\n", sine);
    return 0;                           // 返回 0 表示程序正常结束
}

// 定义（Definition = 实际的函数代码）
float my_add(float a, float b) {
    return a + b;
}
```

**编译并运行**：
```bash
# 编译（注意：不需要额外 -I 路径，因为只用标准库）
g++ -O2 -o D:\Code\pitchshift\learn\test_my_first.exe ^
    D:\Code\pitchshift\learn\test_my_first.cpp

# 运行
D:\Code\pitchshift\learn\test_my_first.exe
```

**预期输出**：
```
sum = 7.00
sin(pi/2) = 1.00
```

现在尝试写一个分文件版本 — 把函数声明和实现拆成独立文件。

创建下面三个文件（每次把一整段代码粘贴进对应文件）：

---

**文件 1**：`D:\Code\pitchshift\learn\mymath.h`

```cpp
// mymath.h — 头文件，只声明不实现
#pragma once               // 防止重复包含（类似 Python 的 "模块只 import 一次"）

float my_add(float a, float b);
float my_mul(float a, float b);
```

---

**文件 2**：`D:\Code\pitchshift\learn\mymath.cpp`

```cpp
// mymath.cpp — 源文件，实现头文件里声明的函数
#include "mymath.h"

float my_add(float a, float b) {
    return a + b;
}

float my_mul(float a, float b) {
    return a * b;
}
```

---

**文件 3**：`D:\Code\pitchshift\learn\test_second.cpp`

```cpp
// test_second.cpp — 使用 mymath 库的测试程序
#include "mymath.h"     // 引入声明，让编译器知道 my_add 和 my_mul 的签名
#include <cstdio>         // printf 函数声明

int main() {
    printf("3 + 4 = %.2f\n", my_add(3.0f, 4.0f));
    printf("3 * 4 = %.2f\n", my_mul(3.0f, 4.0f));
    return 0;
}
```

**分文件编译**：
```bash
# Step 1: 编译每个 .cpp → .o (独立编译，各不相关)
g++ -c -O2 -I D:/Code/pitchshift/learn ^
    -o D:/Code/pitchshift/learn/mymath.o ^
    D:/Code/pitchshift/learn/mymath.cpp

g++ -c -O2 -I D:/Code/pitchshift/learn ^
    -o D:/Code/pitchshift/learn/test_second.o ^
    D:/Code/pitchshift/learn/test_second.cpp

# Step 2: 链接所有 .o → .exe
g++ -O2 -o D:/Code/pitchshift/learn/test_second.exe ^
    D:/Code/pitchshift/learn/test_second.o ^
    D:/Code/pitchshift/learn/mymath.o

# 运行
D:\Code\pitchshift\learn\test_second.exe
```

---

**逐条解析编译命令**：

以第一条命令为例：

```bash
g++ -c -O2 -I D:/Code/pitchshift/learn ^
    -o D:/Code/pitchshift/learn/mymath.o ^
    D:/Code/pitchshift/learn/mymath.cpp
```

这个命令可以拆成 6 个部分来理解：

**① `g++` — 编译器驱动程序**

GNU C++ 编译器。它是整个编译流程的"总指挥"：它会依次调用预处理器、编译器本体、汇编器，以及（不带 `-c` 时）链接器。你给它 `.cpp` 文件，它给你可用的产出（`.o` 或 `.exe`）。

**② `-c` — 只编译，不链接（Compile only）**

这是本命令最关键的参数。`-c` 告诉 g++："把 `.cpp` 编译成 `.o`（目标文件）就停下，不要尝试生成可执行文件"。

为什么这里必须用 `-c`？因为 `mymath.cpp` 里没有 `main()` 函数——如果去掉 `-c`，g++ 会尝试链接成 `.exe`，然后报错：
> `undefined reference to 'main'`

在多文件项目中，标准流程是：
- 每个 `.cpp` 用 `-c` 独立编译成 `.o`
- 最后把所有 `.o` 一次性链接成 `.exe`

这就是"分离编译"（Separate Compilation）的核心理念。

**③ `-O2` — 优化级别 2**

g++ 有五档优化级别：

| 级别   | 含义                                                       |
| ------ | ---------------------------------------------------------- |
| `-O0`  | 不做任何优化（默认），编译最快，方便调试                   |
| `-O1`  | 基础优化，只做"几乎不增加编译时间"的优化                   |
| `-O2`  | **标准优化**（本命令所用），启用绝大多数不牺牲代码尺寸的优化 |
| `-O3`  | 激进优化，在 `-O2` 基础上启用更激进的循环展开、内联等      |
| `-Os`  | 以减小代码体积为目标进行优化                               |

`-O2` 是发布/正式构建的标配。它会启用几十种优化技术：死代码消除、常量折叠、公共子表达式消除、指令调度、寄存器分配优化等。编译结果比 `-O0` 快几倍，但编译时间稍长。

**④ `-I D:/Code/pitchshift/learn` — 头文件搜索路径（Include path）**

`-I`（大写字母 I）告诉预处理器："当遇到 `#include` 时，除了默认路径，也去这个目录下找头文件"。

搜索优先级：
1. `#include "..."` 形式 → 先在当前源文件所在目录找
2. 再到 `-I` 指定的目录找（可以有多个 `-I`）
3. `#include <...>` 形式 → 直接去系统标准库目录找

在本例中，`mymath.cpp` 写了 `#include "mymath.h"`，而 `mymath.h` 和 `mymath.cpp` 在同一目录，所以 `-I` 的作用不大。但在大型项目里，头文件往往放在独立的 `include/` 目录下，这时 `-I` 就必不可少。

**⑤ `^` — Windows 命令行续行符**

`^` 不是 g++ 的参数，而是 Windows CMD 的语法。它告诉命令行："当前行还没结束，下一行拼上来"。等价于 Linux/macOS 中的 `\`（反斜杠）。

纯粹是为了让长命令在文档里可读，g++ 完全感知不到它的存在——shell 在把命令传给 g++ 之前就把所有 `^` + 换行替换成了空格。

**⑥ `-o D:/Code/pitchshift/learn/mymath.o` — 指定输出文件名**

`-o`（小写字母 o）指定输出文件的路径和名字。

- 如果不用 `-o`，g++ 会用**默认命名规则**：把源文件扩展名 `.cpp` 替换成 `.o`，放在当前工作目录下。即默认输出 `./mymath.o`（假设你在 `learn` 目录下执行）。
- 使用 `-o` 的好处：精确控制输出位置，不受当前工作目录影响，适合自动化构建脚本。

**小结**：这一行的完整语义是：
> 用 **g++**，以 **-O2** 优化级别，从 **D:/Code/pitchshift/learn** 目录搜索头文件，把 **mymath.cpp** **只编译不链接**（`-c`），输出到 **D:/Code/pitchshift/learn/mymath.o**。

对比第二条编译命令（编译 `test_second.cpp`）结构完全一致，只是输入输出文件名不同：

```bash
g++ -c -O2 -I D:/Code/pitchshift/learn ^
    -o D:/Code/pitchshift/learn/test_second.o ^
    D:/Code/pitchshift/learn/test_second.cpp
```

再对比链接命令——它**没有 `-c`**：

```bash
g++ -O2 -o D:/Code/pitchshift/learn/test_second.exe ^
    D:/Code/pitchshift/learn/test_second.o ^
    D:/Code/pitchshift/learn/mymath.o
```

区别：
- **没有 `-c`**：g++ 进入链接模式，把输入的所有 `.o` 文件拼成一个 `.exe`
- **没有 `-I`**：链接阶段不需要搜索头文件（头文件在编译阶段就已经处理完了）
- **输入是 `.o`**：链接器处理的是已编译好的目标文件，不是源代码

---

**预期输出**：
```
3 + 4 = 7.00
3 * 4 = 12.00
```

**你刚刚经历了什么**（回顾 Stage 0 工具链的知识）：
- **g++ 的编译职责**：两个 `.cpp` 各自独立编译成 `.o`（`g++ -c`）
- **g++ 的链接职责**：两个 `.o` 合并成一个 `.exe`（`g++` 不带 `-c`）
- `mymath.o` 的符号表里提供了 `my_add` 和 `my_mul`，`test_second.o` 的符号表里标记需要这两个函数——链接器把它们配对
- 这就是本项目编译的全部原理——只是文件数量从 2 个变成 6 个，再加一步 `ar` 打包而已

### 本阶段避坑

1. **undefined reference（未定义引用）**：链接时最经典的错误。含义是 "你在某个 .cpp 里调用了函数 X，但链接器在所有 .o 文件里都找不到 X 的实现"。原因：忘记编译 X 所在的 .cpp，或函数签名不一致。
2. **segmentation fault（段错误）**：访问了不该访问的内存。Python 会抛 `IndexError` 或 `AttributeError`，C++ 直接崩溃。最常见原因：数组越界、解引用空指针、使用已释放的内存。
3. **忘记 `delete[]`**：`new` 出来的内存必须手动 `delete[]`。本项目有对应的析构函数处理，但自己写代码时容易忘。

### Stage 1 检查点

- [ ] 能说出 `.cpp → .o → .exe` 三步流程
- [ ] 理解 `.h` 和 `.cpp` 的分工（声明 vs 实现）
- [ ] 理解指针的本质：存储内存地址的变量
- [ ] 理解堆分配和栈分配的区别
- [ ] 知道 `undefined reference` 和 `segmentation fault` 是什么意思
- [ ] 亲手编译了一个分文件的小程序并成功运行
- [ ] 理解 CMake 不是编译器——它生成 Makefile，Makefile 才调用 g++/ar 干活

---

## Stage 2: 理解相位声码器算法

> **注意**：本阶段不涉及一行 C++ 代码。我们用 Python（你的舒适区）手写迷你 STFT + ISTFT，理解相位声码器背后的数学。

### 学习目标
不看代码，先理解相位声码器"在做什么"。用 Python numpy 手写关键步骤验证理解。

### 2.1 短时傅里叶变换（STFT）

**时域 → 频域**：傅里叶变换把一个时域信号（随时间变化的波形）变成频谱（每个频率的幅度）。

**问题**：直接对整个信号做 FFT，你得到的是"整个音频的平均频谱"，丢失了所有时间信息。STFT 的做法是把信号切成一段段（帧 Frame），每帧做 FFT，得到"随时间变化的频谱"——也就是**频谱图（Spectrogram）**。

```python
# Python 演示：用 numpy 手写 STFT
import numpy as np

def my_stft(x, frame_size=1024, hop_size=256, window=None):
    """
    手写 STFT。

    Parameters:
      x: 一维音频信号
      frame_size: 每帧采样数（FFT 大小）
      hop_size: 帧之间的步进
      window: 窗函数（默认矩形窗 = 不加窗）

    Returns:
      stft: shape (num_frames, frame_size//2+1) 的复数频谱图
    """
    if window is None:
        window = np.ones(frame_size)  # 矩形窗

    num_frames = (len(x) - frame_size) // hop_size + 1
    stft_result = []

    for i in range(num_frames):
        start = i * hop_size                          # 帧起点
        frame = x[start:start + frame_size] * window  # 取一帧 × 窗
        spectrum = np.fft.rfft(frame)                 # 实数 FFT → 复数频谱
        stft_result.append(spectrum)

    return np.array(stft_result)

# 生成一个简单的扫频信号（频率从 200Hz 变成 2000Hz）
fs = 48000
t = np.arange(0, 1.0, 1/fs)
freq = 200 + 1800 * t           # 线性扫频
signal = np.sin(2 * np.pi * freq * np.cumsum(np.ones_like(t) / fs))

# 计算 STFT
spec = my_stft(signal, frame_size=1024, hop_size=256)

print(f"频谱图形状: {spec.shape}")
# 预期输出: (187, 513)
# 187 帧 × 513 个频率 bin（1024/2 + 1）
```

**理解 bin（频率仓）**：FFT 把连续频率离散化。1024 点 FFT @ 48kHz 采样，每个 bin 宽度 = `48000/1024 = 46.875 Hz`。bin 0 = DC（0Hz），bin 1 = 46.875Hz，bin 2 = 93.75Hz，…，bin 512 = 24000Hz（Nyquist 奈奎斯特频率）。

### 2.2 Hann 窗和重叠相加（OLA）

**为什么需要加窗？**

直接截取 1024 个采样（矩形窗）≈ 对信号的**突然切断**，这会在频域产生"泄漏"——能量从一个频率 bin 扩散到周围的 bin。Hann 窗把帧的两端平滑过渡到 0，大幅减少泄漏：

```python
# Hann 窗公式
hann = 0.5 * (1 - np.cos(2 * np.pi * np.arange(1024) / 1023))

# 窗的形状: 中间高(接近1), 两端低(接近0)
```

**代价**：窗函数让帧两端的信号"变弱"。如果只用非重叠的帧（hop_size = frame_size），两端被变弱的信号就永远丢了。所以需要用**重叠相加（OLA, Overlap-Add）**：

```
帧0: [0 ────────────────── 1023]
帧1:        [256 ────────────────── 1279]    hop=256, 75% 重叠
帧2:               [512 ────────────────── 1535]
帧3:                      [768 ────────────────── 1791]

同一个采样点（比如位置 512）被 4 个帧同时覆盖。
如果 Hann² 窗在 75% 重叠下叠加 = 常数（COLA 条件），则输出 = 输入 × 1。
```

**为什么用 75% 重叠？** 这是 Hann 窗的"神奇重叠率"——Hann² 窗口在这个重叠率下满足 **COLA（Constant Overlap-Add，常数重叠相加）** 条件，所有采样点的窗口平方和恰好相等。

### 2.3 相位声码器核心思想

普通 STFT → 修改幅度 → ISTFT 只能做**频谱编辑**（去噪、均衡器等），但无法改音高。相位声码器的创新在于**利用相邻帧的相位差来估计瞬时频率**。

**关键洞察**：
```
同一个频率 bin 在两帧之间的相位差 = 2π × 频率 × (帧间隔)

反过来:  瞬时频率 = 相位差 / (2π × 帧间隔)

DFT 的频率分辨率是 46.875 Hz（1024点@48kHz）
但相位差分可以分辨到 0.1 Hz 级别 ← 这就是相位声码器的魔力
```

**变调怎么做**：
1. 拉伸/压缩相位增量：`new_phase_inc = old_phase_inc × pitch_ratio`
2. 用修改后的相位重建输出频谱
3. IFFT → OLA → 输出信号

如果把相位增量放大 1.5 倍，频率就上升了 1.5 倍（升调）。反之亦然。

### 2.4 相位声码器原理图（简化版）

```
    输入音频
       │
       ▼
   逐帧取 1024 采样，hop=256 (75% 重叠)
       │
       ▼
   Hann 加窗
       │
       ▼
   FFT (实数 1024 → 复数 513)
       │
       ▼
   ┌──────────────────────────────────────────────────┐
   │  相位声码器核心:                                  │
   │                                                  │
   │  每帧:                                           │
   │  1. 计算每个 bin 的瞬时频率                       │
   │     freq[i] = bin_center + phase_diff / (2π*hop) │
   │                                                  │
   │  2. 按 pitch_ratio 修正相位                      │
   │     new_phase[i] = old_phase[i] + freq[i] * ratio │
   │                                                  │
   │  3. 构建输出频谱                                 │
   │     mag = |old_spec[i]|                          │
   │     phase = new_phase[i]                         │
   │     new_spec[i] = mag * e^(j*phase)              │
   │                                                  │
   │  4. bin 映射（改频率位置决定了改多少音高）        │
   │     target_bin = source_bin * ratio               │
   └──────────────────────────────────────────────────┘
       │
       ▼
   IFFT (复数 513 → 实数 1024)
       │
       ▼
   Hann 加窗 + 归一化
       │
       ▼
   OLA (重叠相加，每 256 个采样累加一次)
       │
       ▼
    输出音频（音高已改变）
```

### 实操：Python 手写迷你 STFT + ISTFT

```python
# 完整的 Python 演示：STFT → ISTFT 来回验证
import numpy as np

fs = 48000
frame_size = 1024
hop_size = 256

# 1. 生成测试信号（440Hz 正弦波 × 1 秒）
t = np.arange(0, 1.0, 1/fs)
x = 0.5 * np.sin(2 * np.pi * 440 * t)   # 440 Hz, 幅度 0.5
# 理论 RMS = 0.5 / sqrt(2) ≈ 0.3536

# 2. Hann 窗
hann = 0.5 * (1 - np.cos(2 * np.pi * np.arange(frame_size) / (frame_size - 1)))

# 3. STFT + ISTFT（不做任何修改 = identity roundtrip）
num_frames = (len(x) - frame_size) // hop_size + 1
output = np.zeros(len(x))

# 计算 COLA 归一化因子
test_pos = hop_size // 2
cola_gain = 0.0
for k in range(0, frame_size, hop_size):
    idx = test_pos - k
    if 0 <= idx < frame_size:
        cola_gain += hann[idx] * hann[idx]

# FFT roundtrip gain (numpy rfft + irfft)
# numpy 的 rfft 不缩放，irfft 除以 N
norm_factor = 1.0 / cola_gain   # 因为 numpy 已经处理了 FFT 缩放

print(f"COLA gain: {cola_gain:.4f}")        # 约 1.4986
print(f"Norm factor: {norm_factor:.6f}")

for i in range(num_frames):
    start = i * hop_size
    frame = x[start:start + frame_size] * hann
    spec = np.fft.rfft(frame)                  # STFT

    # (不做任何修改 — identity)

    reconstructed = np.fft.irfft(spec, frame_size)  # ISTFT
    output[start:start + frame_size] += reconstructed * hann * norm_factor

# 4. 比较输入输出
steady_start = frame_size
steady_end = len(x) - frame_size
rms_in = np.sqrt(np.mean(x[steady_start:steady_end] ** 2))
rms_out = np.sqrt(np.mean(output[steady_start:steady_end] ** 2))
mse = np.mean((x[steady_start:steady_end] - output[steady_start:steady_end]) ** 2)
snr = 10 * np.log10(np.mean(x[steady_start:steady_end] ** 2) / mse)

print(f"Input RMS:  {rms_in:.6f}")            # 约 0.353553
print(f"Output RMS: {rms_out:.6f}")           # 应接近 0.353553
print(f"SNR:        {snr:.1f} dB")            # 应 > 40 dB
```

**预期输出**：
```
COLA gain: 1.4986
Norm factor: 0.667292
Input RMS:  0.353553
Output RMS: 0.353553
SNR:        40.0 dB     # 或更高
```

### 2.5 FFT size、hop size、overlap 的选择

| 参数 | 典型值 | 权衡 |
|------|--------|------|
| frame_size | 512, 1024, 2048 | 越大 → 频率分辨率越好，但时间分辨率越差 |
| overlap | 0.5, 0.75 | 越大 → 相位跟踪越准确，但计算量越大 |
| hop_size | frame_size × (1-overlap) | 直接影响延迟：hop/fs 秒 |

本项目默认：`frame_size=1024, overlap=0.75` → `hop=256` → 算法延迟 `1024/48000 ≈ 21.3ms`。

**为什么 hop 会影响延迟？** 实时处理时，每次必须等 hop_size 个新采样进来才能处理下一帧。所以最小的输入-输出延迟 = `frame_size / sample_rate`。对于乐器监听需求，通常要求 < 10ms，可以用 `frame_size=512, overlap=0.5` → `10.7ms`。

### 本阶段避坑

1. **FFT size 必须是 2 的幂**：`stb_fft` 和 `pffft` 都要求 `frame_size` 是 2 的幂（256, 512, 1024, 2048...）。不是 2 的幂会编译失败。
2. **hop_size 必须整除**：`frame_size * (1 - overlap)` 必须得到整数。overlap = 0.75 恰好产生 hop = 256。
3. **COLA 条件**：Hann 窗只在 50% 或 75% 等特定重叠率下满足 COLA 条件。如果用其他重叠率，会出现输出音量周期性波动（通感表现：听起来像 tremolo 震音效果）。

### Stage 2 检查点

- [ ] 理解 STFT = 把信号切成帧 + 每帧做 FFT
- [ ] 理解 Hann 窗的作用：减少频谱泄漏
- [ ] 理解 OLA（重叠相加）：补偿窗函数造成的幅度衰减
- [ ] 理解 COLA 条件：Hann² 在 75% 重叠下叠加 = 常数
- [ ] 理解相位声码器核心：相位差分 → 瞬时频率 → 修改相位 → 恢复
- [ ] 用 Python 手写了 STFT+ISTFT 来回验证

---

## Stage 3: 逐行精读项目代码（核心阶段）

> **这是整个学习文档最重要的阶段。** 我们用 9 个子节拆解 `Processor.cpp` 的 `process_frame()` 方法，每一行都有解释和 Python 类比。

### 3.1 Processor.h — API 设计和 Config 结构体

**文件**：`libpitchshifter/include/pitchshifter/Processor.h`（45 行）

这是整个库的"门面"——外部用户（如 `main.cpp` 的 Windows Demo）只需要 `#include` 这一个文件。

```cpp
// namespace = 名字空间 = Python 的模块 namespace
// 作用: 防止不同库之间的命名冲突
// Python: import pitchshifter  →  pitchshifter.Processor
// C++:    namespace pitchshifter { class Processor { ... }; }
namespace pitchshifter {

// struct Config = 一个全部 public 成员的数据类
// Python 等价: dataclass / namedtuple
struct Config {
    int   sample_rate  = 48000;          // 采样率，默认 48kHz
    int   frame_size   = 1024;           // FFT 帧长，必须是 2 的幂
    float overlap      = 0.75f;          // 重叠率，默认 75%
    int   channels     = 1;              // 每个 Processor 处理的声道数
    bool  envelope_preservation = false; // 频谱包络保留（保持共振峰）
    bool  transient_protection  = false; // 瞬态检测与保护
    bool  spectral_interpolation = true; // bin 间线性插值
    bool  phase_locking  = true;         // 相位锁定（减少金属感）
    bool  anti_alias     = false;        // 抗混叠低通滤波
};

class Processor {
public:
    // 构造函数 — Python: def __init__(self, config):
    explicit Processor(const Config& config);
    // "explicit" 防止隐式类型转换（Config 不会偷偷变成 Processor）

    // 析构函数 — Python: def __del__(self):
    ~Processor();

    // "= delete" — 禁止拷贝，Python: raise NotImplementedError in __copy__
    Processor(const Processor&) = delete;
    Processor& operator=(const Processor&) = delete;

    // 设置变调比（线程安全，随时可调）
    void set_pitch_ratio(float ratio);   // 0.25 ~ 4.0
    float pitch_ratio() const;            // 读取当前变调比

    // 实时处理：每次只处理 block_size = hop 个采样
    void process(const float* input, float* output, int num_frames);

    // 离线处理：一次性处理整段音频
    void process_offline(const float* input, float* output, int num_frames);

    // 重置内部状态（相位、缓冲区等）
    void reset();

    // 查询算法引入的延迟（单位: 采样数）
    int latency_samples() const;

private:
    // PIMPL 的核心：前向声明内部类，把细节藏在 .cpp 里
    class Impl;     // 只声明类型名，不暴露内部成员
    Impl* impl_;    // 只有一个 8 字节的指针
};

}  // namespace pitchshifter  ← 注意没有分号
```

### 3.2 PIMPL 模式（为什么头文件只有 45 行）

**Python 类比**：就像你的库只暴露 `from mylib import do_stuff`，而把所有实现细节放在 `_internal.py` 里。

```python
# Python 版本：用户只看到干净的 API
class Processor:
    def __init__(self, config):
        # 用户看不到这行在做什么
        self._impl = _ProcessorInternal(config)

    def process(self, input_data, output, n):
        self._impl.process(input_data, output, n)
```

C++ 的 PIMPL（Pointer to IMPLementation，指向实现的指针）更强力：
- 头文件只暴露 8 字节的 `Impl*` 指针
- `Impl` 的定义完全在 `.cpp` 里
- 修改 `Impl` 的成员变量不需要重新编译调用者
- 对库开发者友好（ABI 稳定），对使用者友好（编译快、头文件干净）

```cpp
// Processor.h — 头文件只有这么多
class Processor {
    class Impl;
    Impl* impl_;
    // ... 只有 API，没有成员变量
};

// Processor.cpp — 在这里展开所有细节
class Processor::Impl {
    // 20+ 个成员变量，用户完全看不到
    float* window_;
    std::complex<float>* spectrum_in_;
    // ... 等等
};
```

### 3.3 构造函数 — 所有 buffer 的预分配

**文件**：`Processor.cpp`，构造函数部分

```cpp
// Python 类比: class Impl 的 __init__()
Processor::Impl::Impl(const Config& cfg)
    : config_(cfg)                     // 成员初始化列表（member initializer list）
    , num_bins_(cfg.frame_size / 2 + 1) // num_bins_ = frame_size//2 + 1
    , target_ratio_(1.0f)              // std::atomic<float> 初始化为 1.0
    , current_ratio_(1.0f)             // 当前平滑后的变调比
{
    const int N = config_.frame_size;          // Python: N = config.frame_size
    const int H = static_cast<int>(            // hop_size
        N * (1.0f - config_.overlap)
    );

    // --- 分配所有 buffer（对应 Python 的 np.zeros）---
    // Python: self.window = np.zeros(N, dtype=np.float32)
    // C++:     window_ = new float[N];

    // FFT 后端（虚函数接口）
    fft_ = create_fft(N);

    // 窗函数
    window_ = new float[N];

    // 频谱 buffer（复数）
    spectrum_in_  = new std::complex<float>[num_bins_];
    spectrum_out_ = new std::complex<float>[num_bins_];
    spectrum_tmp_ = new std::complex<float>[num_bins_];

    // 时域 buffer
    frame_in_  = new float[N];          // 输入帧（加窗后）
    frame_out_ = new float[N];          // 输出帧（IFFT 后）

    // 环形缓冲区（ring buffer）
    input_ring_  = new float[N + H];    // 输入环形缓冲区
    output_ring_ = new float[N + H];    // 输出环形缓冲区

    // 相位状态（相位声码器的核心状态变量）
    phase_prev_  = new float[num_bins_]; // 上一帧的相位（每个 bin）
    phase_accum_ = new float[num_bins_]; // 相位累加器

    // 峰值检测
    peak_idx_ = new int[num_bins_];      // 峰值归属标记

    // 瞬态检测（4 个子带）
    energy_prev_ = new float[4];         // 上一帧各子带能量
    energy_curr_ = new float[4];         // 当前帧各子带能量

    // 抗混叠滤波器系数和状态
    // ... (约 10 个 new，详见 3.5.3)

    // --- 初始化窗函数 ---
    init_window();

    // --- 预计算 COLA 归一化因子 ---
    init_norm();

    // --- 初始化抗混叠滤波器 ---
    init_anti_alias();
}

// 析构函数 — Python 的 __del__
Processor::Impl::~Impl() {
    // 释放所有构造时分配的内存
    delete[] window_;
    delete[] spectrum_in_;
    // ... 每一个 new[] 都要有对应的 delete[]
    delete fft_;
}
```

**关键设计原则：零堆分配**。所有 `new` 都在构造函数中执行完毕。之后调用的 `process()` 和 `process_frame()` **绝对不 new 任何东西**。这是音频回调的硬性要求——在实时线程中 `new` 可能触发操作系统的内存锁，导致音频卡顿。

### 3.4 Hann 窗计算

```cpp
void Processor::Impl::init_window() {
    const int N = config_.frame_size;
    for (int i = 0; i < N; ++i) {
        // Hann 窗公式: w[n] = 0.5 * (1 - cos(2π * n / (N-1)))
        window_[i] = 0.5f * (1.0f - std::cos(2.0f * M_PI * i / (N - 1)));
    }
}
```

**Python 等价**：
```python
import numpy as np
window = 0.5 * (1 - np.cos(2 * np.pi * np.arange(N) / (N - 1)))
```

**为什么用 `N-1` 而不是 `N`？** 这是"对称 Hann 窗"的标准公式。当 `i = N-1` 时 `cos(2π*(N-1)/(N-1)) = cos(2π) = 1`，所以 `w[N-1] = 0.5*(1-1) = 0`，窗口完美闭合到 0，不会在帧边界产生不连续。

### 3.5 process_frame() 主流程（9 步管线逐一讲解）

这是整个项目的核心。输入一帧 1024 个采样，输出变调后的一帧 1024 个采样。

```cpp
void Processor::Impl::process_frame(const float* frame, float* output_frame) {
    const int N = config_.frame_size;
    const int H = hop_size_;

    // ==================== Step 1: 平滑变调比 ====================
    // ==================== Step 2: 瞬态检测 ====================
    // ==================== Step 3: 加窗 + 抗混叠滤波 ============
    // ==================== Step 4: FFT 正变换 ===================
    // ==================== Step 5: 频谱包络保留 ==================
    // ==================== Step 6: 峰值检测 + 相位锁定 ===========
    // ==================== Step 7: 频域变调 + 相位修正 ===========
    // ==================== Step 8: 包络回乘 =====================
    // ==================== Step 9: IFFT + OLA 归一化 ============
}
```

#### 3.5.1 平滑变调比（一阶低通滤波器）

```cpp
// Step 1: 平滑变调比 — 防止 zipper noise (离散台阶音)
float pitch_ratio = target_ratio_.load(std::memory_order_relaxed);
// Python: pitch_ratio = self.target_ratio  (但 C++ 需要用 atomic load)

float alpha = 1.0f - std::exp(-1.0f / (kRatioSmoothTime * config_.sample_rate / H));
// alpha = 平滑系数，控制过渡速度
// kRatioSmoothTime = 0.05 (50ms 时间常数)
// exp(-1/(τ × fs/hop)) → τ=0.05, fs=48000, hop=256 → alpha ≈ 0.096
// 意味着每次更新移动约 9.6% 的距离

if (alpha > 1.0f) alpha = 1.0f;              // 防止 hop 极小导致 alpha > 1

current_ratio_ += (pitch_ratio - current_ratio_) * alpha;
// 经典的一阶低通: y[n] = y[n-1] + α × (x[n] - y[n-1])
// Python: current = current + alpha * (target - current)  ← EMA 指数移动平均
```

**Python 等价**：
```python
import numpy as np
tau = 0.05  # 时间常数 50ms
alpha = 1 - np.exp(-1 / (tau * fs / hop))
current_ratio = current_ratio + (target_ratio - current_ratio) * alpha
```

**为什么需要平滑？** 如果用户从 ratio=1.0 跳到 2.0，不经过平滑的话，下一帧立即产生 12 个半音的音高跳跃——耳朵会听到"啪"一声（zipper noise）。平滑过渡让音高变化听起来自然。

**线程安全**：`target_ratio_` 是 `std::atomic<float>`。`load(std::memory_order_relaxed)` 是原子读取——主线程（键盘交互）写入 `target_ratio_`，音频线程读取，不需要锁。`memory_order_relaxed` 表示"只保证这个值的原子性，不保证其他变量的顺序"，在这里足够了。

#### 3.5.2 瞬态检测

```cpp
// Step 2: 瞬态检测
// 问题: 鼓声、爆音等瞬态信号在 75% 重叠下会被"抹开"（smearing）
// 方案: 检测到瞬态后，把有效重叠率降到 25%，减少时间模糊

float effective_overlap = config_.overlap;
bool is_transient = detect_transient(frame);
if (is_transient) {
    effective_overlap = 0.25f;   // 从 75% 降到 25% = 只 2 帧重叠
}

// detect_transient() 在哪里实现:
bool Processor::Impl::detect_transient(const float* frame) {
    if (!config_.transient_protection) return false;

    const int N = config_.frame_size;
    const int subband_size = N / 4;          // 1024/4 = 256 采样点

    // 计算 4 个子带的能量
    for (int b = 0; b < 4; ++b) {
        energy_curr_[b] = compute_energy(
            frame + b * subband_size,        // 指针运算: frame + 偏移
            subband_size
        );
    }

    // 比较相邻帧的能量比
    for (int b = 0; b < 4; ++b) {
        if (energy_prev_[b] > 1e-10f) {
            float ratio = energy_curr_[b] / energy_prev_[b];
            if (ratio > 4.0f || ratio < 0.25f) { // 能量突变 > 4x
                return true;                      // 检测到瞬态！
            }
        }
    }

    // 保存当前帧能量为下一帧的"上一帧"
    for (int b = 0; b < 4; ++b) {
        energy_prev_[b] = energy_curr_[b];
    }
    return false;
}
```

**Python 类比**：
```python
def detect_transient(frame, energy_prev):
    subband_size = len(frame) // 4
    energy_curr = []
    for b in range(4):
        segment = frame[b * subband_size : (b+1) * subband_size]
        energy_curr.append(np.sum(segment ** 2) / len(segment))

    is_transient = False
    for b in range(4):
        if energy_prev[b] > 1e-10:
            ratio = energy_curr[b] / energy_prev[b]
            if ratio > 4.0 or ratio < 0.25:
                is_transient = True
                break

    return is_transient, energy_curr  # 返回检测结果 + 更新能量历史
```

**为什么分成 4 个子带？** 瞬态信号（如鼓击）在低频子带有剧烈能量变化。分成多个子带可以捕捉局部频率区域的突变，比全局能量检测更敏感。

#### 3.5.3 加窗 + 抗混叠滤波

```cpp
// Step 3a: Hann 加窗
for (int i = 0; i < N; ++i) {
    frame_in_[i] = frame[i] * window_[i];   // Python: frame_in = frame * window
}

// Step 3b: 抗混叠低通滤波（仅在升调时启用）
// 问：为什么升调需要抗混叠滤波？
// 答：升调 = 频谱向高频拉伸。输入中的高频成分会被推到 > Nyquist，
//     然后"镜子反射"回低频 → 混叠（aliasing）失真
if (config_.anti_alias && current_ratio_ > 1.0f) {
    apply_anti_alias(frame_in_, N);
}
```

**抗混叠滤波器设计**：4 阶 Butterworth 低通滤波器，截止频率 = `0.45 × fs` = 21.6kHz @48kHz。

```cpp
// 滤波器由 2 个级联的 biquad（双二次节 BiQuad）组成
// 每个 biquad = 2 阶 → 级联 2 个 = 4 阶 → roll-off = -24 dB/octave

// Butterworth 4 阶的 Q 值（查表得到的固定值）
const float Qvals[2] = { 0.541196f, 1.306563f };
// Q1 = 1/(2×sin(π/8))  ≈ 0.541196
// Q2 = 1/(2×sin(3π/8)) ≈ 1.306563

// 用 RBJ Audio EQ Cookbook 公式计算 biquad 系数
// 截止频率 ω = 2π × fc / fs
float omega = 2.0f * M_PI * fc / fs;
float cos_omega = std::cos(omega);
float sin_omega = std::sin(omega);

for (int stage = 0; stage < 2; ++stage) {
    float alpha = sin_omega / (2.0f * Qvals[stage]);
    // 低通滤波器系数:
    // b0 = (1-cos(ω)) / (2*(1+alpha))
    // b1 = (1-cos(ω)) / (1+alpha)
    // b2 = b0
    // a1 = -2*cos(ω) / (1+alpha)
    // a2 = (1-alpha) / (1+alpha)
}

// 应用滤波器 — TDF-II (Transposed Direct Form II) 结构
// 优点: 每个 biquad 只需 2 个状态变量，数值稳定性好
// TDF-II 公式:
//   y = b0*x + d1
//   d1 = b1*x - a1*y + d2
//   d2 = b2*x - a2*y
```

**Python 类比**（用 scipy）：
```python
from scipy.signal import butter, sosfilt
# 4 阶 Butterworth，截止 0.45 × fs
sos = butter(4, 0.45 * fs, btype='low', fs=fs, output='sos')
filtered = sosfilt(sos, frame_in)
```

#### 3.5.4 FFT 正变换

```cpp
// Step 4: FFT 正变换
// 实数 1024 → 复数 513 (frame_size/2 + 1)
fft_->forward(frame_in_, spectrum_in_);
// Python: spectrum_in = np.fft.rfft(frame_in)
```

**虚函数调用机制**：
- `fft_` 是 `IFFT*` 类型（抽象接口指针）
- 实际调用的是构造时选定的具体后端（`FFT_stb` / `FFT_pffft` / `FFT_vDSP`）
- 运行时通过 vtable（虚函数表）找到正确的函数地址
- 开销：每次调用 1 次指针解引用，可忽略

#### 3.5.5 频谱包络保留（Cepstrum Lifter）

```cpp
// Step 5: 频谱包络保留
// 目标: 变调时保持共振峰不变，避免"唐老鸭效应"

if (config_.envelope_preservation) {
    // 5a. 对数幅度谱
    //     log(|S(f)|) — 把乘积（滤波器×激励）变成加法
    for (int i = 0; i < num_bins_; ++i) {
        float mag = std::abs(spectrum_in_[i]);    // Python: np.abs(spectrum)
        if (mag < 1e-10f) mag = 1e-10f;           // 防止 log(0) = -inf
        spectrum_tmp_[i] = std::complex<float>(std::log(mag), 0.0f);
        // Python: log_mag = np.log(np.abs(spectrum) + 1e-10)
    }

    // 5b. IFFT → cepstrum (倒谱域)
    //     倒谱 = "频谱的频谱" — 在倒谱域，慢变化（包络）在低 quefrency，
    //     快变化（谐波结构）在高 quefrency
    fft_->inverse(spectrum_tmp_, frame_out_);
    // 注意: 结果存到 frame_out_，复用 buffer

    // 5c. 低通 lifter: 只保留前 20 个 quefrency bin
    //     quefrency = 1/frequency 的倒序
    //     20 bin → 截取约 21ms 以下的倒谱分量 → 对应频谱的慢变化
    const int lifter_cutoff = 20;
    for (int i = lifter_cutoff; i < N; ++i) {
        frame_out_[i] = 0.0f;                   // 清零高频 quefrency
    }

    // 5d. FFT → 平滑频谱包络
    //     从低通 liftered cepstrum 回到频域，得到光滑的包络曲线
    fft_->forward(frame_out_, spectrum_tmp_);

    // 5e. 激励信号 = 原始频谱 / 包络
    //     激励 = 谐波结构（该变的部分）
    //     包络 = 共振峰  （不变的部分）
    for (int i = 0; i < num_bins_; ++i) {
        float mag = std::abs(spectrum_in_[i]);
        float env = std::exp(spectrum_tmp_[i].real());
        // Python: env = np.exp(smooth_envelope[i])
        if (env < 1e-10f) env = 1e-10f;

        // 保存包络幅值（后续 Step 8 乘回去）
        frame_in_[i] = env;  // 复用 frame_in_（此时已不需要原始加窗数据）

        float exc_mag = mag / env;
        if (exc_mag > 1e3f) exc_mag = 1e3f;     // clamp 防止除零爆炸
        float phase = std::arg(spectrum_in_[i]);
        spectrum_tmp_[i] = std::polar(exc_mag, phase);
        // Python: excitation[i] = complex(exc_mag * cos(phase), exc_mag * sin(phase))
    }
}
```

**Python 等价**：
```python
import numpy as np

def separate_envelope(spectrum, N, lifter_cutoff=20):
    num_bins = len(spectrum)

    # a. 对数幅度
    log_mag = np.log(np.abs(spectrum) + 1e-10)

    # b. IFFT → cepstrum
    cepstrum = np.fft.irfft(log_mag, N)

    # c. Low-pass lifter
    cepstrum[lifter_cutoff:] = 0.0

    # d. FFT → 平滑包络
    smooth_log_env = np.fft.rfft(cepstrum)[:num_bins]

    # e. 分离
    envelope = np.exp(smooth_log_env.real)
    excitation_mag = np.abs(spectrum) / (envelope + 1e-10)
    excitation_mag = np.clip(excitation_mag, 0, 1000)
    excitation = excitation_mag * np.exp(1j * np.angle(spectrum))

    return excitation, envelope
```

**为什么是 20 个 quefrency bin？** 这是根据人声共振峰频率范围的经验选择。20 bin @ 1024 FFT ≈ 21ms quefrency → 对应频谱变化的最低频率 ≈ 48Hz。人声共振峰（F1=500Hz, F2=1500Hz, F3=2500Hz）的变化周期 > 20 个 bin，所以 20 足够保留共振峰包络。

#### 3.5.6 峰值检测 + 相位锁定

```cpp
// Step 6: 峰值检测
if (config_.phase_locking) {
    detect_peaks(spectrum_tmp_);
    // 注意: 如果启用了包络保留，这里处理的是激励频谱（已去掉包络的）
}

void Processor::Impl::detect_peaks(const std::complex<float>* spectrum) {
    // 初始化所有 bin 为"未分配"
    for (int i = 0; i < num_bins_; ++i) {
        peak_idx_[i] = -1;
    }

    // 扫描所有 bin（跳过 DC 和 Nyquist），找局部极大值
    for (int i = 1; i < num_bins_ - 1; ++i) {
        float prev_mag = std::abs(spectrum[i - 1]);
        float curr_mag = std::abs(spectrum[i]);
        float next_mag = std::abs(spectrum[i + 1]);

        // 局部峰值: 当前 bin 比左右两边都大
        if (curr_mag > prev_mag && curr_mag > next_mag) {
            peak_idx_[i] = i;                    // 自己就是峰值
            float threshold = curr_mag * 0.5f;   // 半功率点 (-6dB)

            // 向左扩展影响范围
            for (int j = i - 1; j >= 0; --j) {
                if (std::abs(spectrum[j]) < threshold) break;
                peak_idx_[j] = i;  // 归入峰值 i
            }

            // 向右扩展影响范围
            for (int j = i + 1; j < num_bins_; ++j) {
                if (std::abs(spectrum[j]) < threshold) break;
                peak_idx_[j] = i;  // 归入峰值 i
            }
        }
    }

    // 未分配到峰值的 bin 保持独立
    for (int i = 0; i < num_bins_; ++i) {
        if (peak_idx_[i] == -1) peak_idx_[i] = i;
    }
}
```

**相位锁定的意义**：一个基频的各个谐波（1f, 2f, 3f...）如果各自独立做相位修正，会产生不一致的瞬时频率估计，导致"水下回响/金属感"（phasiness）。相位锁定让谐波系列的所有 bin 共享峰值 bin 的相位累加器，保持频率关系一致。

```
例: 440Hz 人声
  bin #9  (421.9 Hz) — 峰值（基频）
  bin #18 (843.8 Hz) — 2次谐波，相位锁定后归入 bin #9 的相位跟踪
  bin #27 (1265.6 Hz) — 3次谐波，同理
  ...
```

#### 3.5.7 频域变调 + 相位修正（核心中的核心）

这是相位声码器的心脏，分为两个 pass：

**Pass 1 — 计算瞬时频率**：
```cpp
// Step 7a: 计算每个 bin 的瞬时频率
for (int i = 0; i < num_bins_; ++i) {
    float mag = std::abs(spectrum_tmp_[i]);
    float phase = std::arg(spectrum_tmp_[i]);  // 当前帧的相位

    // 期望相位推进: 如果频率恰好落在 bin i 的中心，两帧间相位该走多远
    float expected_advance = 2.0f * M_PI * i * H / N;
    // Python: expected = 2*pi * i * hop / N

    // 实际相位差
    float raw_delta = phase - phase_prev_[i];
    phase_prev_[i] = phase;                    // 保存为下一帧的"上一帧相位"

    // 解包裹（unwrap）: 把相位差归一化到 [-π, π]
    float deviation = raw_delta - expected_advance;
    // 解包裹循环: 如果偏差 > π，减去 2π（因为 π ~ -π 是连续的不跳变点）
    while (deviation > M_PI) deviation -= 2.0f * M_PI;
    while (deviation < -M_PI) deviation += 2.0f * M_PI;

    // 瞬时频率 = bin 中心频率 + 频率偏差
    // 频率偏差 = phase_deviation / (2π * hop_time)
    float bin_width   = config_.sample_rate / (float)N;  // 48000/1024 ≈ 46.875 Hz
    float true_freq   = i * bin_width
                      + deviation * bin_width / (2.0f * M_PI * (1.0f - effective_overlap));

    // 相位累加（用变调比缩放）
    // 如果 ratio = 1.5，相位增量放大 1.5 倍 → 频率上升 1.5 倍
    float phase_scale = 2.0f * M_PI * (1.0f - effective_overlap) / config_.sample_rate;

    // 更新相位累加器
    if (config_.phase_locking) {
        if (peak_idx_[i] == i) {
            // 只有峰值 bin 更新累加器
            phase_accum_[i] += true_freq * phase_scale * current_ratio_;
        }
        // else: 成员 bin 不更新，将读取 peak_idx_[i] 的累加相位
    } else {
        // 无相位锁定：每个 bin 独立
        phase_accum_[i] += true_freq * phase_scale * current_ratio_;
    }
}
```

**用具体数字理解**：
```
假设 bin #20, bin_width = 48000/1024 = 46.875 Hz
所以 bin 中心频率 = 20 × 46.875 = 937.5 Hz

期望相位推进 = 2π × 20 × 256 / 1024 = 10π rad (= 5 整圈)
实际观测相位推进 = 12π rad (= 6 整圈)
→ 说明实际频率比 bin 中心高！

频率偏差 = (12π - 10π) / (2π × 256/48000) ≈ 187.5 Hz
真实瞬时频率 = 937.5 + 187.5 = 1125 Hz
```

**Pass 2 — bin 映射**：
```cpp
// Step 7b: 将激励/频谱映射到目标 bin
for (int i = 0; i < num_bins_; ++i) {
    float mag = std::abs(spectrum_tmp_[i]);
    if (mag < 1e-12f) continue;               // 忽略零能量 bin

    // 目标 bin = 源 bin × 变调比
    float target_bin_f = i * current_ratio_;
    int   target_bin   = static_cast<int>(target_bin_f);  // 整数部分
    float frac         = target_bin_f - target_bin;       // 小数部分

    // 超出 Nyquist 的丢弃（升调时可能出现）
    if (target_bin >= num_bins_) continue;
    if (target_bin < 0) continue;             // 降调时可能出现

    // 获取相位（锁定时用峰值 bin 的相位累加器）
    int phase_idx = (config_.phase_locking) ? peak_idx_[i] : i;
    float accum_phase = phase_accum_[phase_idx];

    // 线性插值分配到相邻 bin
    if (config_.spectral_interpolation && target_bin < num_bins_ - 1) {
        spectrum_out_[target_bin]     += std::polar(mag * (1.0f - frac), accum_phase);
        spectrum_out_[target_bin + 1] += std::polar(mag * frac,       accum_phase);
    } else {
        spectrum_out_[target_bin] += std::polar(mag, accum_phase);
    }
}
```

**线性 bin 插值举例**：
```
source_bin = 10, ratio = 1.5 → target_bin_f = 15.0 → frac = 0.0
  → 全部幅度放入 bin 15

source_bin = 9,  ratio = 1.5 → target_bin_f = 13.5 → frac = 0.5
  → 50% 幅度放入 bin 13, 50% 放入 bin 14

如果不用插值 (static_cast<int>(13.5) = 13):
  → 全部放入 bin 13，频率 = 13 × 46.875 = 609.4 Hz
  → 期望频率 = 9 × 46.875 × 1.5 = 632.8 Hz
  → 误差 = 23.4 Hz（最大 0.5 bin 的量化误差）
```

#### 3.5.8 包络回乘

```cpp
// Step 8: 重新应用频谱包络
// 如果启用了包络保留，把之前保存的包络乘回输出频谱
if (config_.envelope_preservation) {
    float inv_ratio = 1.0f / current_ratio_;
    // Python: inv_ratio = 1.0 / current_ratio

    for (int j = 0; j < num_bins_; ++j) {
        float mag_out = std::abs(spectrum_out_[j]);

        // 输出 bin j 对应源端的哪个 bin？
        // src_bin = output_bin / ratio → output_bin × 1/ratio
        float src_bin_f = j * inv_ratio;
        int   src_lo    = static_cast<int>(src_bin_f);       // 取整（向下）
        int   src_hi    = src_lo + 1;
        float frac      = src_bin_f - src_lo;

        // 从保存的包络数组（frame_in_[]）中线性插值
        float env = 0.0f;
        if (src_lo >= 0 && src_lo < num_bins_)
            env += (1.0f - frac) * frame_in_[src_lo];   // 之前 Step 5e 存的值
        if (src_hi >= 0 && src_hi < num_bins_)
            env += frac * frame_in_[src_hi];

        // 回乘包络
        float phase_out = std::arg(spectrum_out_[j]);
        spectrum_out_[j] = std::polar(mag_out * env, phase_out);
    }
}
```

**理解映射关系**：
```
变调比 = 1.5（升调）:
  输出 bin #15 的包络 ← 源端 bin #10 (15 / 1.5  = 10)
  输出 bin #7  的包络 ← 源端 bin #4.67 (7 / 1.5 = 4.67) → 插值

变调比 = 0.5（降调）:
  输出 bin #5 的包络 ← 源端 bin #10 (5 / 0.5 = 10)
  （降调时输出 bin 少，每个输出 bin 对应的源端 bin 更大）
```

#### 3.5.9 IFFT + OLA 归一化

```cpp
// Step 9: IFFT + 归一化 + 加窗

// 9a. IFFT: 复数 513 → 实数 1024
fft_->inverse(spectrum_out_, frame_out_);
// Python: frame_out = np.fft.irfft(spectrum_out)

// 9b. 归一化 + 加窗（为后续 OLA 准备）
for (int i = 0; i < N; ++i) {
    frame_out_[i] *= window_[i] * norm_factor_;
    // Python: output_frame = output_frame * window * norm_factor
}

// 9c. 复制到输出（调用者负责做 OLA 叠加）
std::memcpy(output_frame, frame_out_, N * sizeof(float));
// Python: output_frame[:] = frame_out_
// std::memcpy = 高效内存复制，比手动 for 循环快很多
```

**归一化因子推导**（完整数学链）：
```
总增益 = FFT roundtrip gain × COLA gain × window gain
       = N/2 × cola_gain

归一化因子 = 1 / 总增益
           = 2 / (N × cola_gain)

其中 cola_gain = Σ hann²(idx + k×hop) 在稳态位置计算

对于 N=1024, hop=256:
  cola_gain ≈ 1.498598
  norm_factor = 2 / (1024 × 1.498598) ≈ 0.001303

验证: norm × FFT_gain × COLA = 0.001303 × 512 × 1.498598 ≈ 1.0 ✓
```

**Python 验证归一化公式**：
```python
import numpy as np
N = 1024
hop = 256
hann = 0.5 * (1 - np.cos(2 * np.pi * np.arange(N) / (N - 1)))
test_pos = hop // 2  # = 128
cola_gain = 0.0
for k in range(0, N, hop):
    idx = test_pos - k
    if 0 <= idx < N:
        cola_gain += hann[idx] ** 2
print(f"COLA gain: {cola_gain:.6f}")  # ≈ 1.498598
fft_gain = N / 2  # = 512
norm = 2.0 / (N * cola_gain)
print(f"norm × N/2 × cola = {norm * fft_gain * cola_gain:.6f}")  # ≈ 1.000000
```

### 3.6 流式 vs 离线处理

**离线处理** (`process_offline`) — 一次性处理整段音频：

```cpp
void Processor::Impl::process_offline(const float* input, float* output, int num_samples) {
    // 清空输出
    std::memset(output, 0, num_samples * sizeof(float));

    for (int pos = 0; pos < num_samples; pos += hop_size_) {
        // 提取一帧（末尾不足时补零）
        std::memset(frame_in_, 0, N * sizeof(float));  // 先清空
        int copy_len = std::min(N, num_samples - pos);
        std::memcpy(frame_in_, input + pos, copy_len * sizeof(float));

        // 处理这一帧
        process_frame(frame_in_, frame_out_);

        // OLA 叠加到输出
        for (int j = 0; j < N && (pos + j) < num_samples; ++j) {
            output[pos + j] += frame_out_[j];
        }
    }
}
```

```python
# Python 等价
def process_offline(self, input_data):
    output = np.zeros(len(input_data))
    for pos in range(0, len(input_data), self.hop):
        frame = np.zeros(self.N)
        copy_len = min(self.N, len(input_data) - pos)
        frame[:copy_len] = input_data[pos:pos + copy_len]
        processed = self.process_frame(frame)
        end = min(pos + self.N, len(input_data))
        output[pos:end] += processed[:end - pos]
    return output
```

**实时流式处理** (`process`) — 每次只处理 hop 个采样：

```cpp
void Processor::Impl::process(const float* input, float* output, int num_frames) {
    // num_frames 必须是 hop_size_（miniaudio 保证）
    const int N = config_.frame_size;
    const int H = hop_size_;

    // 1. 滑动输入环形缓冲区
    // 丢弃最老的 H 个样本，剩余部分左移，新数据追加在后面
    // Python: input_ring = np.roll(input_ring, -H)
    //        input_ring[-H:] = new_data
    std::memmove(input_ring_, input_ring_ + H, N * sizeof(float));
    std::memcpy(input_ring_ + N, input, H * sizeof(float));

    // 2. 从环形缓冲区头部取 N 个样本做一帧
    process_frame(input_ring_, frame_out_);

    // 3. OLA 累积到输出环形缓冲区
    for (int i = 0; i < N; ++i) {
        output_ring_[i] += frame_out_[i];
    }

    // 4. 取出 H 个输出采样
    std::memcpy(output, output_ring_, H * sizeof(float));

    // 5. 滑动输出环形缓冲区：丢弃已输出的 H 个，新空间清零
    std::memmove(output_ring_, output_ring_ + H, N * sizeof(float));
    std::memset(output_ring_ + N, 0, H * sizeof(float));
}
```

**环形缓冲区示意图**：
```
输入环形缓冲区 (N + H = 1280):

初始: [ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ... ]  (1280个)
                                                   ↑ N=1024  ←H=256→

第1次: memcpy(new_data → 后256)  → [...... 0,0,...,0 , new256]
    取前1024做FFT(全是0)


第2次: memmove(左移256) + memcpy(new256 → 后256)
     [<- 旧的768个0 →] [<-第1次的256→] [<-新的256→]
     ↑ 取这1024做FFT (含上次的256 + 本次的256个零 + 上次的512个零)
     ...
    逐步填满后，每次取出的1024个都是连续的滑动窗口
```

### 3.7 归一化因子推导（完整数学链，用 Python 验证）

我们已经在 3.5.9 和 Stage 2 的实操中验证过。这里做一个总结：

```
FFT roundtrip factor (stb_fft):    N/2   = 512
Hann² COLA gain (overlap=0.75):    ~1.4986
总增益:                            512 × 1.4986 = 767.25
归一化因子:                        2 / (N × cola) = 2 / (1024 × 1.4986) = 0.001303

验证: 0.001303 × 512 × 1.4986 = 1.0000 ✓
```

### 本阶段避坑

1. **buffer 越界**：`new float[num_bins_]` 分配合 `N/2+1` 个元素。访问 `spectrum[N/2+1]` 是越界，会导致 segfault 或静默数据损坏。每处循环条件必须是 `i < num_bins_`。
2. **FFT 缩放因子**：不同 FFT 库的缩放约定不同。stb_fft 的 roundtrip 是 N/2，pffft 是 N，vDSP 是 N/2（碰巧和 stb_fft 一样）。换后端时必须调整归一化因子。
3. **线程安全**：`process()` 在音频线程运行，`set_pitch_ratio()` 在主线程运行。只有 `target_ratio_` 是 atomic 的。其他任何成员变量（如 Config）不能在 audio callback 运行时修改。

### Stage 3 检查点

- [ ] 理解 PIMPL 模式：头文件只暴露 Impl 指针
- [ ] 理解构造函数中预分配所有 buffer 的原因（实时需求）
- [ ] 能画出 process_frame() 的 9 步管线流程图
- [ ] 理解平滑变调比的一阶低通公式
- [ ] 理解 cepstrum 包络分离的原理（log → IFFT → lifter → FFT）
- [ ] 理解相位修正的核心：相位差 → 瞬时频率
- [ ] 理解 bin 映射和线性插值
- [ ] 理解流式处理的环形缓冲区机制
- [ ] 能推导归一化因子的完整公式

---

## Stage 4: 算法优化深入

### 学习目标
理解每个算法优化解决了什么问题，以及它们之间的取舍。

### 4.1 FFT 后端切换

本项目支持 3 种 FFT 后端，通过编译宏在编译时选择：

| 后端 | 速度（1024点） | 平台 | 依赖 |
|------|---------------|------|------|
| stb_fft | 1x（基准） | 全平台 | 零依赖，单头文件 |
| pffft (SSE) | 4-10x | x86 Windows/Linux | pffft.c，需要 SIMD 对齐 |
| pffft (NEON) | 4-8x | ARM Android/Linux | pffft.c |
| vDSP | 10-20x | macOS/iOS | Apple Accelerate Framework |

**如何切换**：
```bash
# 默认 stb_fft
cmake -B build -G "MinGW Makefiles"

# pffft（SIMD 加速）
cmake -B build_pffft -G "MinGW Makefiles" -DFFT_BACKEND=pffft

# vDSP（仅 macOS/iOS）
cmake -B build_vdsp -DFFT_BACKEND=vDSP
```

**为什么可以换？** 因为 `IFFT` 抽象接口（类似 Python 的 ABC 抽象基类）：
```cpp
// 接口定义（IFFT.h）
class IFFT {
    virtual void forward(const float* in, std::complex<float>* out) = 0;
    virtual void inverse(const std::complex<float>* in, float* out) = 0;
};

// 三个后端各实现一套
class FFT_stb  : public IFFT { /* stb_fft 实现 */ };
class FFT_pffft : public IFFT { /* pffft 实现 */ };
class FFT_vDSP  : public IFFT { /* vDSP 实现 */ };

// Processor.cpp 只知道 IFFT 接口
fft_->forward(frame_in_, spectrum_in_);  // 不关心具体是哪个后端
```

**不同后端的缩放约定差异**：

| 后端 | 正向增益 | 逆向增益 | 总 roundtrip | 归一化调整 |
|------|---------|---------|-------------|-----------|
| stb_fft | 无 | 无 | N/2 | `norm = 2/(N×cola)` |
| pffft | N | 1 | N | `norm = 1/(N×cola)` |
| vDSP | 1 | 2 | N/2 | `norm = 2/(N×cola)`（碰巧同 stb） |

**Python 类比**：就像你可以选 `np.fft`（默认）、`pyfftw`（FFTW 绑定、快很多）、`scipy.fft`（功能更多）——接口都一样，但背后实现不同。

### 4.2 包络保留 vs 不保留的听感对比

| 场景 | 不保留包络 | 保留包络 |
|------|----------|---------|
| 升调人声 | 唐老鸭效应（尖细塑料感） | 自然，只是音调高了 |
| 降调人声 | Darth Vader 效应（闷厚低吼） | 自然，只是音调低了 |
| 器乐 | 通常可接受 | 音色保持更好 |
| 敲击/鼓声 | 不太受影响 | 共振峰结构不同的器乐效果明显 |

**为什么默认关闭？** 包络保留需要 3 次额外的 FFT（inverse → forward → 额外的 inverse 在 cepstrum 路径），增加约 50% 的计算量。对于简单信号或非人声素材，关闭它可降低 CPU 占用的同时音质差别不大。

### 4.3 相位锁定的作用和代价

**相位锁定做什么**：让同一谐波系列的 bin 共享相位累加器，避免金属感/水下回响。

**代价**：
- **额外计算**：`detect_peaks()` 需要扫描 513 个 bin 找峰值并扩展半峰宽
- **可能出错**：对于非谐波信号（如钢片琴、铃铛），峰值间的"强制归属"可能导致错误的相位估计
- **低能量 bin 的问题**：噪声区域的"峰值"实际上是随机波动，锁定它们没意义

**什么时候开/关**：
- 人声、单音乐器 → 开（效果明显）
- 打击乐、噪声 → 关（没意义，反而可能引入 artifact 异常声音）
- 白噪声 → 关（每个 bin 都是独立随机变量）

### 4.4 抗混叠滤波的设计

**为什么升调时需要**：`ratio > 1.0` 时频谱被拉伸。频率 > fs/(2×ratio) 的成分会混叠回可听频段。

```
例: fs=48kHz, ratio=2.0 (升八度)
  Nyquist = 24kHz
  输入中 12-24kHz 的成分 → 升调后 → 24-48kHz → 混叠到 24-0kHz（镜像）
  听感: 尖锐的高频噪声出现在不该有高频的位置
```

**滤波器参数怎么选**：
- **类型**：4 阶 Butterworth（24dB/octave 滚降）
- **截止频率**：`0.45 × fs` = 21.6kHz @48kHz
- **为什么是 0.45 而非 0.5？** 1. 给过渡带留余地（滤波器不是无限的斜坡）；2. 最大升调比 4.0 → fs/4 = 12kHz → 对应的抗混叠截止 12kHz × 4 = 48kHz × 1.0 → 用 0.45 提供安全余量
- **实现**：TDF-II 结构（2 个状态变量/biquad，数值稳定）

### 4.5 瞬态检测 + 保护

**问题**：鼓声、爆破音等瞬态信号持续时间短（< 10ms）。75% 重叠让每个采样被 4 帧平均 = 瞬态被抹平到 4 倍时长（从 10ms 变成 40ms）。

**检测原理**：将帧分为 4 个子带，比较相邻帧的能量比。任意子带能量变化超过 4 倍 → 瞬态。

**保护策略**：检测到瞬态时，`effective_overlap` 从 0.75 降到 0.25。这意味着只有 2 帧重叠（而非 4 帧），瞬态的时间模糊从 4 倍降到 2 倍。

### 4.6 立体声支持的架构

本项目使用**双 mono processor** 架构（而非单 stereo processor）：

```
Interleaved Stereo → Deinterleave → L_proc.process() → Interleave → Output
                     [L0,R0,L1,R1]  → R_proc.process()
```

**为什么这样设计？**
- 每个 Processor 有独立的状态（相位、环形缓冲区、能量历史）
- 左声道和右声道的变调独立，不互相干扰
- 简单：`Config.channels = 1`，每个 Processor 只处理单声道

**代价**：无法做 Mid-Side 处理。对于有强烈侧向信息的立体声信号（如混响丰富的录音），左右独立变调可能导致立体声宽度改变。

### 实操：修改 Config 参数跑测试

修改 `tests/test_processor.cpp` 或新建一个测试程序，使用不同的 Config：

```cpp
pitchshifter::Config cfg;
cfg.sample_rate = 48000;
cfg.frame_size  = 1024;
cfg.overlap     = 0.75f;

// 实验 1: 只改 envelope_preservation
cfg.envelope_preservation = true;   // 切换开关
// → 重新编译运行，对比输出音质

// 实验 2: 改 phase_locking
cfg.phase_locking = false;          // 关闭 → 可能听到金属感

// 实验 3: 改 overlap
cfg.overlap = 0.5f;                // 降低重叠 → 减少延迟但可能降低音质
```

### 本阶段避坑

1. **"锦上添花" vs "雪中送炭"**：
   - 雪中送炭：正确的 COLA 归一化、相位修正（没有这些根本无法工作）
   - 锦上添花：包络保留（人声好但非必须）、相位锁定（减少金属感但非必须）、bin 插值（减少量化噪声但非必须）

2. **过度优化**：在一个实际应用里，不是所有优化都要开。`1ms 的处理时间 vs 2ms 的处理时间` 对于 `21ms` 延迟的系统没有意义。但 `50% 的 CPU 占用 vs 10%` 在移动端就很有意义。

### Stage 4 检查点

- [ ] 理解 3 种 FFT 后端的差异和适用场景
- [ ] 理解包络保留对听感的影响（什么场景需要/不需要）
- [ ] 理解相位锁定的原理和代价
- [ ] 理解抗混叠滤波只在 ratio > 1 时需要的原因
- [ ] 理解双 mono processor 的立体声架构
- [ ] 知道哪些优化是"雪中送炭"、哪些是"锦上添花"

---

## Stage 5: PC 端部署（Windows 实时 Demo）

### 学习目标
从库代码到可运行的实时音频变调程序。理解音频 I/O、callback 机制、编译链接全过程。

### 5.1 miniaudio 是什么？如何初始化？

**miniaudio** 是一个单头文件（single-header）C 库，封装了各平台的音频 I/O：
- Windows: WASAPI（Vista+ 原生低延迟 API）
- macOS: CoreAudio
- Linux: ALSA / PulseAudio
- Android/iOS: AAudio / OpenSL ES / AudioUnit

**初始化步骤**：
```cpp
#define MINIAUDIO_IMPLEMENTATION  // 在一个 .cpp 文件中定义这个宏
#include "miniaudio.h"            // 然后 include → 编译完整实现

// 1. 创建 context（上下文 = 管理所有设备的容器）
ma_context context;
ma_context_init(NULL, 0, NULL, &context);   // NULL = 默认 backend
// Python 类比: p = pyaudio.PyAudio()

// 2. 列出设备
ma_device_info *capture, *playback;
ma_uint32 cap_count, pb_count;
ma_context_get_devices(&context, &playback, &pb_count, &capture, &cap_count);
// Python 类比: p.get_device_info_by_index(i)

// 3. 配置设备
ma_device_config config = ma_device_config_init(ma_device_type_duplex);
config.capture.format     = ma_format_f32;      // 32-bit float
config.capture.channels   = 2;                  // 立体声
config.playback.format    = ma_format_f32;
config.playback.channels  = 2;
config.sampleRate         = 48000;
config.periodSizeInFrames = 256;                // 每次回调收 256 个采样
config.dataCallback       = audio_callback;     // 回调函数指针
config.pUserData          = user_data;          // 传给回调的用户数据

// 4. 初始化设备
ma_device device;
ma_device_init(&context, &config, &device);

// 5. 启动音频流
ma_device_start(&device);
// 之后 WASAPI 驱动持续调用 audio_callback()
```

### 5.2 Audio Callback 机制

**callback 是实时音频处理的核心**。WASAPI 驱动以高优先级线程定期调用你的 `audio_callback` 函数，传入输入数据和输出缓冲区：

```cpp
// 回调签名（由 miniaudio 定义）:
// pDevice: 设备指针
// pOutput: 输出缓冲区（你需要往里写音频数据）
// pInput:  输入缓冲区（包含了麦克风采集的数据）
// frameCount: 每次回调的采样数 = periodSizeInFrames
void audio_callback(ma_device* pDevice, void* pOutput,
                    const void* pInput, ma_uint32 frameCount) {

    float*       out = static_cast<float*>(pOutput);   // 输出缓冲区
    const float* in  = static_cast<const float*>(pInput);  // 输入缓冲区
    // static_cast: C++ 的类型转换，比 C 的 (float*) 更安全

    // 从 userData 取 Processor 指针
    Processor* left_proc = get_from_user_data(0);
    Processor* right_proc = get_from_user_data(1);
    int channels = get_from_user_data(2);

    // === 关键约束 ===
    // 1. 不能 new / malloc（可能触发 heap lock）
    // 2. 不能加锁（可能造成优先级反转 priority inversion）
    // 3. 不能阻塞 I/O
    // 4. 处理时间必须 < frameCount / sampleRate 秒
    //    256 / 48000 ≈ 5.33ms（有充足余量）

    // 处理立体声
    if (channels == 2) {
        // Deinterleave（格式转换）: [L0,R0,L1,R1,...] → L[], R[]
        for (ma_uint32 i = 0; i < frameCount; ++i) {
            left_in[i]  = in[i * 2];         // 偶索引 = 左声道
            right_in[i] = in[i * 2 + 1];     // 奇索引 = 右声道
        }

        left_proc->process(left_in, left_out, frameCount);
        right_proc->process(right_in, right_out, frameCount);

        // Interleave（格式反转换）: L[], R[] → [L0,R0,L1,R1,...]
        for (ma_uint32 i = 0; i < frameCount; ++i) {
            out[i * 2]     = left_out[i];
            out[i * 2 + 1] = right_out[i];
        }
    } else {
        // 单声道：直接处理
        left_proc->process(in, out, frameCount);
    }

    // 函数返回后，WASAPI 把 pOutput 的数据送到声卡播放
}
```

### 5.3 Deinterleave / Interleave（立体声格式转换）

**问题**：音频硬件（WASAPI）提供和接收的是 interleaved 格式 `[L0,R0,L1,R1,...]`。但我们的 Processor 只处理单独的 float 数组。

**解决方案**：
```cpp
// Deinterleave: 交替格式 → 独立数组
// [L0, R0, L1, R1, L2, R2, ...]
//  ↓
// L数组: [L0, L1, L2, ...]
// R数组: [R0, R1, R2, ...]
for (int i = 0; i < n; ++i) {
    left[i]  = interleaved[i * 2];
    right[i] = interleaved[i * 2 + 1];
}

// Interleave: 独立数组 → 交替格式
for (int i = 0; i < n; ++i) {
    interleaved[i * 2]     = left[i];
    interleaved[i * 2 + 1] = right[i];
}
```

### 5.4 编译管线（5 步编译链接）

**理解这个管线是部署的核心技能。**

```
第1步: 源文件 → 目标文件（编译 compile，.cpp → .o）
第2步: 目标文件 → 可执行文件（链接 link，.o → .exe）

具体:
  Processor.cpp       ──compile──→  Processor.o       ┐
  FFT_stb.cpp         ──compile──→  FFT_stb.o         │
  EnvelopeSeparator.cpp ──compile──→ EnvelopeSeparator.o├──link──→ pitchshift_demo.exe
  TransientDetector.cpp ──compile──→ TransientDetector.o│
  main.cpp            ──compile──→  main.o           ┘   (还需 -lwinmm -lole32)
```

**完整命令**（Windows + MinGW-w64）：
```bash
# ===== Step 1: 编译算法模块 =====
g++ -c -O2 -DPITCHSHIFTER_FFT_STB ^
    -I D:/Code/pitchshift/libpitchshifter/include ^
    -I D:/Code/pitchshift ^
    -o D:/Code/pitchshift/build/Processor.o ^
    D:/Code/pitchshift/libpitchshifter/src/Processor.cpp

g++ -c -O2 -DPITCHSHIFTER_FFT_STB ^
    -I D:/Code/pitchshift/libpitchshifter/include ^
    -I D:/Code/pitchshift ^
    -o D:/Code/pitchshift/build/FFT_stb.o ^
    D:/Code/pitchshift/libpitchshifter/src/fft/FFT_stb.cpp

g++ -c -O2 -DPITCHSHIFTER_FFT_STB ^
    -I D:/Code/pitchshift/libpitchshifter/include ^
    -o D:/Code/pitchshift/build/EnvelopeSeparator.o ^
    D:/Code/pitchshift/libpitchshifter/src/EnvelopeSeparator.cpp

g++ -c -O2 -DPITCHSHIFTER_FFT_STB ^
    -I D:/Code/pitchshift/libpitchshifter/include ^
    -o D:/Code/pitchshift/build/TransientDetector.o ^
    D:/Code/pitchshift/libpitchshifter/src/TransientDetector.cpp

# ===== Step 2: 打包静态库（可选） =====
ar rcs D:/Code/pitchshift/build/libpitchshifter.a ^
    D:/Code/pitchshift/build/Processor.o ^
    D:/Code/pitchshift/build/FFT_stb.o ^
    D:/Code/pitchshift/build/EnvelopeSeparator.o ^
    D:/Code/pitchshift/build/TransientDetector.o

# ===== Step 3: 编译 Demo =====
g++ -c -O2 ^
    -I D:/Code/pitchshift/libpitchshifter/include ^
    -I D:/Code/pitchshift/third_party/miniaudio ^
    -o D:/Code/pitchshift/build/main.o ^
    D:/Code/pitchshift/platforms/win_demo/main.cpp

# ===== Step 4: 链接成 .exe =====
g++ -O2 ^
    -o D:/Code/pitchshift/build/pitchshift_demo.exe ^
    D:/Code/pitchshift/build/main.o ^
    D:/Code/pitchshift/build/Processor.o ^
    D:/Code/pitchshift/build/FFT_stb.o ^
    D:/Code/pitchshift/build/EnvelopeSeparator.o ^
    D:/Code/pitchshift/build/TransientDetector.o ^
    -lwinmm -lole32 -lm

# -lwinmm: Windows 多媒体 API（miniaudio WASAPI 需要）
# -lole32: COM 组件初始化（WASAPI 基于 COM）
# -lm:    数学库（sinf、cosf、log2 等）
```

### 5.5 CMake vs 手动 g++ 两种构建方式

| | 手动 g++ | CMake |
|---|---|---|
| 优点 | 每一步可见，理解编译链接过程 | 简洁（2 行命令），跨平台标准化 |
| 缺点 | 文件名长了会出错，多平台重复工作 | 需要学 CMakeLists.txt 语法 |
| 适合 | 学习阶段理解原理 | 部署时自动化 |

```bash
# ===== CMake 方式 =====
cmake -B build -G "MinGW Makefiles"
cmake --build build
# 产物: build/pitchshift_demo.exe

# ===== 带 pffft 后端的 CMake 方式 =====
cmake -B build_pffft -G "MinGW Makefiles" -DFFT_BACKEND=pffft
cmake --build build_pffft
```

### 5.6 键盘交互 + 测试音模式

Demo 启动后的键盘控制：
```cpp
// 预设变调比
按键 '1': 0.50x  (-12 半音，低八度)
按键 '2': 0.75x  (-5.0 半音)
按键 '3': 0.90x  (-1.8 半音)
按键 '4': 1.00x  (0 半音，原调)
按键 '5': 1.25x  (+3.9 半音)
按键 '6': 1.50x  (+7.0 半音，纯五度)
按键 '7': 1.75x  (+9.7 半音)
按键 '8': 2.00x  (+12 半音，高八度)
按键 '9': 3.00x  (+19 半音)

按键 '+' 或 '=': +0.05x  (微调升高)
按键 '-': -0.05x  (微调降低)
按键 '0': 设为 1.00x (恢复原调)
按键 'r': 重置相位状态
按键 'q' 或 'ESC': 退出
```

**测试音模式**：如果检测不到麦克风，自动生成 438Hz 正弦波作为输入（438Hz 而非 440Hz 是为了让频率不完全对齐 bin 中心，测试亚 bin 精度）。

### 5.7 运行和调试

**基础运行**：
```bash
build\pitchshift_demo.exe

# 预期输出:
# === Pitch Shifter - Real-time Demo (Windows/miniaudio WASAPI) ===
# Sample Rate: 48000 Hz | Frame: 1024 | Hop: 256 | Overlap: 0.75 | Channels: 2
# Algorithm latency: 1024 samples (21.3 ms @ 48000 Hz)
# ...
# >>> Audio streaming started. Speak into your mic! <<<
```

**带参数运行**：
```bash
# 44.1kHz 低延迟 (512帧 = ~11.6ms)
build\pitchshift_demo.exe --sample-rate 44100 --frame-size 512

# 单声道
build\pitchshift_demo.exe --channels 1

# 指定输入设备
build\pitchshift_demo.exe --device-id 0

# 查看帮助
build\pitchshift_demo.exe --help
```

### 本阶段避坑

1. **WASAPI 初始化失败**：最常见原因是选择了不存在的设备或设备格式不兼容。`--device-id` 从 0 开始。先用 `--help` 查看可选设备，不加 `--device-id` 使用默认设备。
2. **period size**：`periodSizeInFrames` 必须等于 hop_size。如果 miniaudio 分配了不同的 period size，会导致 `process()` 收到错误大小的数据。
3. **无麦克风**：如果没有麦克风，程序自动进入测试音模式。此时听不到自己的声音但能听到 438Hz 的测试变调效果。
4. **`main.o` 很大（~820KB）**：因为 `#define MINIAUDIO_IMPLEMENTATION` 把 30k 行的 miniaudio 源码全部编译进了 `main.o`。这在发布版本中是正常的。

### Stage 5 检查点

- [ ] 理解 5 步编译管线：`编译 .o × 5 → 链接 .exe`
- [ ] 理解 miniaudio 的初始化流程（context → device → start）
- [ ] 理解 audio callback 的约束（零堆分配、不加锁、不阻塞）
- [ ] 理解 deinterleave/interleave 的作用
- [ ] 能手动 g++ 编译并成功运行 pitchshift_demo.exe
- [ ] 理解了测试音模式的设计意图

---

## Stage 6: 移动端部署入门

### 学习目标
理解从 PC 到移动端的迁移思路。了解 Android NDK、JNI、Oboe 和 iOS Audio Unit 的基础概念。

> **注意**：这是一个概念性的入门。实际的移动端 Demo 尚未实现（项目计划中的 TODO）。本阶段的目标是让你理解"这条路怎么走"。

### 6.1 Android NDK 基础

**NDK（Native Development Kit）**：让 C/C++ 代码在 Android 上运行的工具链。

**为什么需要 NDK？**
- Android 的主要开发语言是 Kotlin/Java（基于 ART/Dalvik 虚拟机）
- 但我们的音频 DSP 代码是 C++ 的
- NDK 提供交叉编译器（cross-compiler），把 C++ 代码编译成 ARM64 机器码
- 在 Android 设备上，这个机器码直接跑在 CPU 上，不需要虚拟机

**概念对应**：
```
PC:   g++ main.cpp → main.exe (x86-64 机器码)
      操作系统直接加载运行

Android: NDK g++ main.cpp → libnative.so (ARM64 机器码)
        Android 通过 JNI 加载 .so 文件，Java/Kotlin 调用 C++ 函数
```

**开发姿势**：
1. 用 Android Studio 创建 NDK 项目
2. C++ 代码放在 `app/src/main/cpp/` 目录
3. `CMakeLists.txt` 配置交叉编译
4. Java/Kotlin 侧通过 `System.loadLibrary("nativelib")` 加载 .so

### 6.2 JNI 桥接概念

**JNI（Java Native Interface）**：Java/Kotlin 和 C/C++ 之间的"翻译层"。

```
Kotlin 侧:                               C++ 侧:
class PitchShifter {                     extern "C"
    external fun process(                JNIEXPORT void JNICALL
        input: FloatArray,               Java_com_example_PitchShifter_process(
        output: FloatArray,                  JNIEnv* env,
        n: Int                               jobject thiz,
    )                                       jfloatArray input,
}                                           jfloatArray output,
                                            jint n)
```

**流程**：
1. Kotlin 调用 `PitchShifter.process(input, output, n)`
2. JNI 层将 Kotlin 的 `FloatArray` 转换成 C++ 的 `float*`
3. 调用实际的 C++ `Processor::process(input, output, n)`
4. JNI 层将 C++ 的 `float*` 结果复制回 Kotlin 的 `FloatArray`

**性能注意**：JNI 调用有开销（每次几百纳秒到几微秒）。对于音频实时处理（每 5ms 调一次），这个开销可接受。但不要每采样调一次 JNI。

### 6.3 Oboe 音频库简介

**Oboe**：Google 官方推荐的 Android 音频库（C++），是 miniaudio 在 Android 上的对应物。

**为什么用 Oboe？**
- 底层自动选择最佳 API：`AAudio`（Android 8+，低延迟）→ `OpenSL ES`（Android 4.1+，兼容性）
- API 设计兼顾低延迟和易用性
- Google 维护，广泛使用

**概念对应 miniaudio**：
```cpp
// miniaudio (PC)
ma_device_init(&context, &deviceConfig, &device);

// Oboe (Android)
oboe::AudioStreamBuilder builder;
builder.setCallback(myCallback)
       ->setFormat(oboe::AudioFormat::Float)
       ->setChannelCount(oboe::ChannelCount::Stereo)
       ->setSampleRate(48000)
       ->openStream(stream);
```

**本项目的 C++ 算法层不变**：`Processor.cpp` 的代码在 Android 上完全复用。只需要替换 `主程序 → miniaudio` 为 `主程序 → Oboe`，其余代码零改动。

### 6.4 iOS Audio Unit / AVAudioEngine 基础

**Audio Unit**：iOS/macOS 的核心音频处理框架（C API）。

**AVAudioEngine**：Apple 提供的 Swift/ObjC 高层封装。

**对应关系**：
```
Windows: miniaudio + WASAPI callback  → Process input → Output
Android: Oboe + AAudio callback       → Process input → Output
iOS:     Audio Unit render callback   → Process input → Output
         (或 AVAudioSourceNode)
```

**iOS 的 C++ 集成**：和 Android 类似，iOS 允许在 Swift/ObjC 项目中嵌入 C++ 代码（.mm 文件 = Objective-C++）。C++ 的 `Processor` 类可以直接在 `.mm` 文件中实例化和使用。

### 6.5 vDSP 后端在 iOS 上的优势

**vDSP** 是 Apple Accelerate Framework 的一部分，在 iOS 设备上免费可用。本项目已经实现了 `FFT_vDSP.cpp`：

- 利用 Apple A 系列的专用 DSP 指令集
- 1024 点 FFT 比 stb_fft 快 10-20 倍
- 功耗更低（硬件加速 vs 通用 CPU 计算）
- 移动设备上功耗是核心瓶颈，vDSP 的优势比在 Mac 上更大

**如何使用**：在 iOS 项目中，CMake 配置 `-DFFT_BACKEND=vDSP`，链接 `Accelerate.framework`。

### 6.6 移动端部署的核心挑战

| 挑战 | 说明 | 应对 |
|------|------|------|
| **权限** | Android 需要 `RECORD_AUDIO` 权限；iOS 需要在 Info.plist 声明 | 运行时请求权限，处理拒绝的情况 |
| **性能** | 移动 CPU 弱于 PC，电池供电 → 功耗敏感 | 用 pffft/NEON 或 vDSP 后端 |
| **延迟** | 移动设备的音频 buffer 可能更大（~10-40ms），受系统版本/硬件影响 | 用 AAudio（Android 8+）或 Audio Unit（iOS）追求低延迟 |
| **音频 session** | iOS 的音频 session 管理（中断、路由切换、后台播放） | 正确处理 `AVAudioSession` 回调 |
| **后台播放** | iOS 对后台音频有严格限制，Android 较宽松 | iOS 需要配置 Background Modes（音频） |
| **NEON vs SSE** | Android ARM 设备用 NEON 指令（类似 x86 的 SSE），pffft 已支持 | 编译时 pffft 自动检测架构 |

### 实操（可选）：Android Studio 创建 NDK 项目框架

```bash
# 用 Android Studio 创建新项目时选择 "Native C++"
# 这会自动生成:
# app/
#   src/main/cpp/native-lib.cpp    ← C++ 代码放这里
#   src/main/cpp/CMakeLists.txt    ← NDK 构建配置
#   src/main/java/.../MainActivity.kt  ← Kotlin 调用 C++ 的地方
```

**在你的项目中集成 libpitchshifter**：
```cmake
# app/src/main/cpp/CMakeLists.txt
add_library(pitchshifter STATIC
    # 把 libpitchshifter/src/Processor.cpp 等所有源文件复制过来
    # 或在 Android Studio 的项目结构中直接引用路径
)

add_library(native-lib SHARED
    native-lib.cpp          # JNI 桥接代码
)

target_link_libraries(native-lib
    pitchshifter            # 链接 libpitchshifter
    oboe                    # Oboe 音频库
    log                     # Android 日志
)
```

### 本阶段避坑

1. **NEON vs SSE**：pffft 在 x86 用 SSE 指令，在 ARM 用 NEON 指令。Android 设备都是 ARM，所以 NDK 编译器会自动选择 NEON 路径。不需要任何代码修改。
2. **音频 session 管理**：iOS 上如果没正确配置 `AVAudioSession`（如设置为 `.playAndRecord`），可能采集不到音频或播放无声。这是 iOS 开发独特的问题，Windows 不需要。
3. **后台播放**：iOS 需要在 Xcode 项目设置的 "Capabilities → Background Modes" 中勾选 "Audio, AirPlay and Picture in Picture"。

### Stage 6 检查点

- [ ] 理解 Android NDK 的角色：把 C++ 编译成 ARM64 机器码
- [ ] 理解 JNI 的角色：Java/Kotlin 和 C++ 之间的桥接
- [ ] 知道 Oboe 是 Android 的 miniaudio 等价物
- [ ] 知道 vDSP 在 iOS 上的性能优势
- [ ] 理解移动端部署的 6 大挑战
- [ ] 知道 C++ 算法核心（Processor.cpp）在移动端完全复用，只需换音频 I/O 层

---

## 附录 A: 术语对照表

| 术语 | 英文 | 通俗解释 | Python 对应 |
|------|------|---------|------------|
| 编译 | Compile | 源码(.cpp) → 目标文件(.o) | —（Python 不编译） |
| 链接 | Link | 多个 .o → 一个 .exe | import 找到 .py 文件的过程 |
| 头文件 | Header file (.h) | 声明函数/类的签名 | `.pyi` 类型存根 |
| 源文件 | Source file (.cpp) | 实现函数的代码 | `.py` 文件 |
| 指针 | Pointer | 存储内存地址的变量 | `id()` 返回的地址 |
| 动态分配 | Heap allocation | `new` 在堆上分配 | Python 一切皆堆 |
| 栈分配 | Stack allocation | 函数局部变量，自动回收 | 无对应（Python 没有栈分配） |
| 虚函数 | Virtual function | 接口定义，子类重写 | ABC 抽象方法 |
| 纯虚函数 | Pure virtual (= 0) | 只声明不实现的虚函数 | `@abstractmethod` |
| 析构函数 | Destructor (~ClassName) | 对象销毁时自动调用 | `__del__` |
| 重载 | Overload | 同名函数不同参数 | `functools.singledispatch` |
| 名字空间 | Namespace | 防命名冲突的模块级隔离 | `import a.b` |
| 静态库 | Static library (.a / .lib) | 编译时链接的库 | 无直接对应 |
| 工厂函数 | Factory function | 根据条件创建不同子类对象 | 返回不同类的函数 |
| 回调 | Callback | 你传一个函数给框架，框架在特定时机调用 | 传入 `lambda` / `def` |
| STFT | Short-Time Fourier Transform | 把信号切片做 FFT | `scipy.signal.stft` |
| OLA | Overlap-Add | 重叠帧相加恢复信号 | `scipy.signal.istft` |
| COLA | Constant Overlap-Add | 窗函数在重叠下叠加为常数 | — |
| Cepstrum | 倒谱 | 频谱的频谱（FFT(log(FFT(x)))) | `np.fft.rfft(np.log(np.abs(spec)))` |
| Biquad | 双二次节 | 2阶数字滤波器 | `scipy.signal.sosfilt` |
| PIMPL | Pointer to IMPLementation | 头文件只暴露指针，实现在 .cpp | 隐藏 `_internal.py` |
| SIMD | Single Instruction Multiple Data | 一条指令同时处理多个数据 | `np.vectorize`（但硬件级） |
| JNI | Java Native Interface | Java ↔ C++ 翻译层 | 无对应（Python 有 CFFI/ctypes） |
| NDK | Native Development Kit | Android 的 C++ 开发工具 | — |

---

## 附录 B: Python ↔ C++ 常用操作速查

### 数值类型

| Python | C++ | 说明 |
|--------|-----|------|
| `0.0` | `0.0f` 或 `0.0` | float 类型，建议用 `0.0f` 明确 |
| `0` | `0` | int 类型 |
| `True / False` | `true / false` | bool 类型（小写） |
| `int(3.14)` | `static_cast<int>(3.14f)` | 类型转换 |
| `x ** y` | `std::pow(x, y)` | 幂运算 |

### 数组和内存

| Python | C++ | 说明 |
|--------|-----|------|
| `arr = [0.0] * 1024` | `float* arr = new float[1024]{};` | 分配并零初始化 |
| `arr[0]` | `arr[0]` | 元素访问 |
| `len(arr)` | （手动保存）| C++ 原始数组不知道自己的长度 |
| `del arr` | `delete[] arr;` | 释放堆数组 |
| `np.zeros((N,))` | `new float[N]{}` | 零初始化数组 |
| `np.copy(src, dst)` | `std::memcpy(dst, src, N*sizeof(float))` | 内存复制 |
| `np.concatenate` | `std::memmove(src, dst, N)` + `std::memcpy` | 移动+追加 |

### 循环

| Python | C++ | 说明 |
|--------|-----|------|
| `for i in range(N):` | `for (int i = 0; i < N; ++i)` | 基本循环 |
| `break` | `break;` | 跳出循环 |
| `continue` | `continue;` | 跳过当前迭代 |
| `for x in arr:` | `for (int i = 0; i < N; ++i) { float x = arr[i]; }` | 没有直接的 range-based for |

### 数学函数 (`<cmath>`)

| Python | C++ | 说明 |
|--------|-----|------|
| `math.sin(x)` | `std::sin(x)` | 正弦 |
| `math.cos(x)` | `std::cos(x)` | 余弦 |
| `math.exp(x)` | `std::exp(x)` | 指数 |
| `math.log(x)` | `std::log(x)` | 自然对数 |
| `math.log2(x)` | `std::log2(x)` | 以 2 为底 |
| `math.pi` | `M_PI` | 圆周率 π |
| `abs(x)` | `std::abs(x)` 或 `std::fabs(x)` | 绝对值 |
| `np.angle(z)` | `std::arg(z)` | 复数相位 |

### 复数

| Python | C++ | 说明 |
|--------|-----|------|
| `1+2j` | `std::complex<float>(1.0f, 2.0f)` | 创建复数 |
| `z.real` | `z.real()` | 实部 |
| `z.imag` | `z.imag()` | 虚部 |
| `abs(z)` | `std::abs(z)` | 模 |
| `np.angle(z)` | `std::arg(z)` | 相位角 |
| `abs(z) * np.exp(1j*theta)` | `std::polar(mag, phase)` | 极坐标构造 |

### 打印

| Python | C++ | 说明 |
|--------|-----|------|
| `print(x)` | `printf("%f\n", x);` | 打印浮点 |
| `print(f"{x:.2f}")` | `printf("%.2f\n", x);` | 打印浮点（2 位小数） |
| `print(f"{n}")` | `printf("%d\n", n);` | 打印整数 |
| `print("hello")` | `printf("hello\n");` | 打印字符串 |

### 编译和构建

| Python | C++ | 说明 |
|--------|-----|------|
| `python script.py` | `g++ script.cpp -o script && ./script` | 编译并运行 |
| `python -c "import mod"` | `g++ -c mod.cpp` | 编译不链接 |
| `pip install .` | `cmake --build build --target install` | 安装 |
| `requirements.txt` | `CMakeLists.txt` (find_package) | 依赖声明 |

---

## 附录 C: 项目文件索引

| 你想找什么 | 去哪个文件 | 具体位置 |
|-----------|-----------|---------|
| API 定义 | `libpitchshifter/include/pitchshifter/Processor.h` | 45 行 |
| FFT 接口 | `libpitchshifter/include/pitchshifter/IFFT.h` | 32 行 |
| 全部算法实现 | `libpitchshifter/src/Processor.cpp` | 712 行 |
| process_frame() 9 步管线 | `Processor.cpp` | `process_frame()` 方法 |
| 构造函数（buffer 预分配） | `Processor.cpp` | `Impl::Impl()` 构造函数 |
| 归一化因子计算 | `Processor.cpp` | `Impl::Impl()` 中的归一化部分 |
| Hann 窗计算 | `Processor.cpp` | `init_window()` |
| 抗混叠滤波器 | `Processor.cpp` | `init_anti_alias()` + `apply_anti_alias()` |
| 瞬态检测 | `Processor.cpp` | `detect_transient()` |
| 包络保留（Cepstrum） | `Processor.cpp` | `process_frame()` Step 5 |
| 相位锁定（峰值检测） | `Processor.cpp` | `detect_peaks()` |
| 频域变调 + 相位修正 | `Processor.cpp` | `process_frame()` Step 7 |
| stb_fft 后端 | `libpitchshifter/src/fft/FFT_stb.cpp` | 52 行 |
| pffft 后端 | `libpitchshifter/src/fft/FFT_pffft.cpp` | 76 行 |
| vDSP 后端 | `libpitchshifter/src/fft/FFT_vDSP.cpp` | 80 行 |
| Windows 实时 Demo | `platforms/win_demo/main.cpp` | 469 行 |
| Audio Callback 实现 | `platforms/win_demo/main.cpp` | `audio_callback()` 函数 |
| 键盘交互 | `platforms/win_demo/main.cpp` | `main()` 的 while 循环 |
| 离线测试（WAV 处理） | `tests/test_processor.cpp` | 162 行 |
| 生成 Golden 正弦波 | `tests/generate_sine.cpp` | 39 行 |
| 顶层 CMake 配置 | `CMakeLists.txt` | 27 行 |
| 库 CMake 配置（FFT 后端切换） | `libpitchshifter/CMakeLists.txt` | 64 行 |
| Demo CMake 配置 | `platforms/win_demo/CMakeLists.txt` | 19 行 |
| 开发技术总结（完整版） | `PitchShifter_Dev_Summary.md` | 1627 行 |
| 已有学习文档 | `learn/code_walkthrough.md` | 739 行 |
| 已有学习文档 | `learn/windows_demo_walkthrough.md` | 574 行 |
| 第三方库参考 | `learn/libs_build_issues.md` | 348 行 |

---

## 附录 D: 进一步学习资源

### C++ 入门

1. **learncpp.com** — 免费的 C++ 在线教程（英文，从零开始）
2. **A Tour of C++ (Bjarne Stroustrup)** — C++ 之父写的薄书（~200 页），快速概述 C++11/14/17
3. **cppreference.com** — 最权威的 C++ 参考手册

### 音频 DSP

1. **The Phase Vocoder: A Tutorial (Flanagan & Golden, 1966 年原始论文)** — 相位声码器的原始文献
2. **Julius O. Smith III, "Mathematics of the Discrete Fourier Transform"** — 斯坦福在线教材，免费
3. **DAFX: Digital Audio Effects (Zölzer 等)** — 全面的数字音频效果器参考书

### 音频 I/O 库

1. **[miniaudio](https://miniaud.io/)** — 本项目使用的 PC 端音频库
2. **[Oboe](https://github.com/google/oboe)** — Google 官方 Android 音频库
3. **[PortAudio](http://www.portaudio.com/)** — 老牌跨平台音频库（比 miniaudio 更成熟但更复杂）

### FFT 库

1. **[stb_fft](https://github.com/nothings/stb)** — 本项目的默认 FFT 后端
2. **[pffft](https://bitbucket.org/jpommier/pffft)** — SIMD 加速 FFT（SSE/NEON）
3. **[FFTW](https://www.fftw.org/)** — 业界标杆 FFT 库（比 stb_fft 快但不适合实时音频，因为 plan 创建慢）
4. **[Apple Accelerate vDSP](https://developer.apple.com/documentation/accelerate/vdsp)** — iOS/macOS 原生 FFT API

---

> **恭喜你读到这里！** 如果你从 Stage 0 到 Stage 6 都实操了一遍，你应该已经：安装了 C++ 开发环境、理解了 C++ 核心概念、
> 消化了相位声码器算法、精读了 Processor.cpp 的每一行、编译并运行了 Windows Demo、理解了移动端部署的思路。
>
> 你离独立开发跨平台音频 DSP 应用只差自己动手的勇气。
