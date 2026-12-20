# 物联网感知技术

> [!NOTE]
> - 固件工程使用 CMake + Ninja 构建，依赖 `stm32f1-spl-platform` 子模块，克隆后需先初始化子模块。

## 目录结构

| 目录 | 说明 |
| --- | --- |
| [`EXP/`](EXP/) | 实验一至六的 STM32 固件工程与实验报告 PDF |
| [`EXP/report(template)/`](<EXP/report(template)/>) | 实验报告 LaTeX 模板（`template.tex`） |
| [`stm32f1-spl-platform/`](stm32f1-spl-platform/) | STM32F1 SPL 平台子模块 |

## 实验索引

| 实验 | 主题 | 固件工程 | 报告 |
| --- | --- | --- | --- |
| [`EXP_1`](EXP/EXP_1/) | 限位检测与振动检测实验 | `CURTAIN_POSITION`、`VIBRATION_DETECTION` | `限位检测与振动检测实验.pdf` |
| [`EXP_2`](EXP/EXP_2/) | 触摸与雨滴感知实验 | `TOUCH_DETECTION`、`RAIN_DETECTION` | `触摸与雨滴感知实验.pdf` |
| [`EXP_3`](EXP/EXP_3/) | 人体红外与继电器实验 | `PIR_RELAY_CONTROL` | `人体红外与继电器实验.pdf` |
| [`EXP_4`](EXP/EXP_4/) | 超声测距实验 | `ULTRASONIC_RANGING` | `超声测距实验.pdf` |
| [`EXP_5`](EXP/EXP_5/) | 编码器实验 | `ENCODER_DETECTION` | `编码器实验.pdf` |
| [`EXP_6`](EXP/EXP_6/) | 温度和湿度感知实验 | `TEMP_HUMIDITY` | `温度和湿度感知实验.pdf` |

## 编译与烧录

### 1. 编译（CMake + Ninja）

需安装 CMake、Ninja、Python 3、Git 和带 Newlib 的 Arm GNU 工具链。先初始化子模块，再进入具体固件工程目录（如 `EXP/EXP_6/TEMP_HUMIDITY`）：

```bash
git submodule update --init --recursive
cmake --preset Release
cmake --build --preset Release
```

各工程的 `CMakePresets.json` 均使用 `Ninja` 生成器与 `Release` 预设，目标芯片为 `STM32F103RCT6`（具体时钟配置见各工程 `CMakeLists.txt`）。

### 2. 烧录（OpenOCD）

在对应固件工程目录下执行（将 `FIRMWARE` 替换为工程名，如 `TEMP_HUMIDITY`）：

```bash
openocd -f stm32f1-spl-platform/tools/openocd/stlink.cfg -c "program build/platform/Release/FIRMWARE.elf verify reset exit"
```

## 报告模板

`EXP/report(template)/` 提供 LaTeX 实验报告模板，可在该目录运行 `tectonic template.tex` 编译，也可配合自带的 `.latexmkrc` 用 `latexmk` 调用 `xelatex` 编译。
