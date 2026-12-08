# 番茄钟 Focus Tomato

一个用 **Qt 6 (C++)** 编写的桌面番茄钟应用，支持任务清单、统计报告、白噪音和专注模式。

## 技术栈

- **语言**：C++17（纯 C++，无其他语言）
- **框架**：Qt 6.5 及以上（Widgets）
- **构建**：CMake 3.16+ / Ninja / MinGW 64-bit
- **白噪音播放**：Windows `mciSendString`（winmm，纯 C++，无需 Qt Multimedia）

> ⚠️ **路径要求**：项目所在路径不能包含中文或括号。Qt 的 `moc.exe` 在非 ASCII 路径下会报
> `Cannot create ... Error: Invalid argument`，导致构建失败。建议放在如 `D:/Qtproject/TomatoTimer` 的位置。

## 功能

### 基础功能
- 计时循环：25 分钟专注 → 5 分钟短休息，每 4 个番茄后 15 分钟长休息（时长可配置）
- 任务清单：列出待办事项，预估每个任务需要的番茄数
- 开始 / 暂停 / 重置 / 跳过：随时控制计时状态
- 提醒通知：时间到有系统提示音 + 弹窗提醒

### 进阶功能
- 任务关联：把当前番茄绑定到具体任务，完成后自动累计该任务的实际番茄数
- 统计报告：今日 / 本周 / 本月专注时长、完成番茄数、中断次数；按月按标签分类统计
- 白噪音 / 背景音：雨声、咖啡馆、海浪（循环播放，支持音量调节）
- 专注模式：窗口置顶，屏蔽干扰
- 标签分类：按工作 / 学习 / 阅读等标签统计
- 数据持久化：任务、统计记录和设置（时长/自动开始/置顶/音量）自动保存为 JSON，重启后恢复

## 目录结构

```
TomatoTimer/
├── CMakeLists.txt         # 构建配置
├── src/
│   ├── main.cpp           # 程序入口
│   ├── mainwindow.h/.cpp  # 主窗口（UI + 逻辑整合）
│   ├── tomatotimer.h/.cpp # 计时器状态机
│   ├── taskmodel.h/.cpp   # 任务清单数据模型
│   ├── statistics.h/.cpp  # 统计报告
│   ├── storage.h/.cpp     # JSON 持久化
│   └── ambientsound.h/.cpp# 白噪音播放
├── sounds/                # 白噪音音频文件（自行放入 雨声.mp3 等，构建时自动拷贝到 exe 同级）
└── build/                 # 构建产物（含 exe 和运行时 DLL）
```

## 编译运行

### 方式一：Qt Creator（推荐）

1. 用 Qt Creator 打开本目录下的 `CMakeLists.txt`
2. Kit 选择 `Qt 6.5.3 MinGW 64-bit`（或你本机对应的 MinGW Kit）
3. 直接点击运行

构建目录请保持默认（会自动生成在项目同级的 `build-...` 目录），不要指向含中文的路径。

### 方式二：命令行

把下面的 `D:/Qt` 换成本机实际的 Qt 安装目录：

```bash
export PATH="D:/Qt/Tools/CMake_64/bin:D:/Qt/Tools/Ninja:D:/Qt/Tools/mingw1120_64/bin:D:/Qt/6.5.3/mingw_64/bin:$PATH"
cd TomatoTimer
mkdir -p build && cd build
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="D:/Qt/6.5.3/mingw_64" ..
ninja
./FocusTomato.exe
```

### 打包成免安装版

编译完成后，用 `windeployqt` 把依赖库拷到 exe 同级，即可脱离 Qt Creator 直接双击运行：

```bash
D:/Qt/6.5.3/mingw_64/bin/windeployqt.exe --release FocusTomato.exe
```

若 `windeployqt` 提示找不到 platform plugin，可手动复制以下文件到 exe 同级：

- `Qt6Core.dll`、`Qt6Gui.dll`、`Qt6Widgets.dll`
- `platforms/qwindows.dll`
- `styles/qwindowsvistastyle.dll`
- MinGW 运行时：`libgcc_s_seh-1.dll`、`libstdc++-6.dll`、`libwinpthread-1.dll`

## 白噪音使用说明

白噪音播放依赖本地音频文件，放在源码的 `sounds/` 目录（构建时会自动拷贝到 exe 同级的 `sounds/`）。
**文件名必须是英文**，因为播放用的是 Windows `mciSendString`，对非 ASCII 路径支持不稳定。

| 界面上显示 | 需要的文件 |
|-----------|-----------|
| 雨声 | `rain.mp3` 或 `rain.wav` |
| 咖啡馆 | `cafe.mp3` 或 `cafe.wav` |
| 海浪 | `wave.mp3` 或 `wave.wav` |

显示名与文件名的对应关系集中定义在 `src/mainwindow.cpp` 顶部的 `ambientSources()` 表里，
新增音源只需在表中加一行。未放入音频文件时，点击该声景会弹出提示，其余功能不受影响。

## 数据存储

数据保存在 `%APPDATA%/FocusTomato/FocusTomato/data.json`（Qt 的 AppDataLocation），包含任务清单和统计记录。
