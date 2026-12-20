# Breeze for NanoVNA-H4（简体中文版）

**固件 0.9.0-0066 · 仅 NanoVNA-H4 · STM32F303 · 480 × 320 屏幕**

[English README](README.md)

本工作副本在 [ozzysv/NanoVNA-H4-Breeze](https://github.com/ozzysv/NanoVNA-H4-Breeze) 的 0.9.0-0066
源码基础上，为 Breeze 界面加入简体中文显示和中文字库。它是社区汉化版，不是上游官方发布。
原版的经典 NanoVNA 界面和 USB/PC 连接能力仍然保留；在首页选择 **专业** 可进入原版界面。

> [!IMPORTANT]
> 本构建仅适用于 **NanoVNA-H4（STM32F303）**。不要刷入 NanoVNA-H（STM32F072）、NanoVNA-H4
> 的其他硬件版本，或任何其他设备。固件版本号仍为 0.9.0-0066，请用文件名中的 `zh_CN` 区分中文构建。

## 下载

- 预编译固件：[`dist/NanoVNA-H4-Breeze-0.9.0-0066-zh_CN.bin`](dist/NanoVNA-H4-Breeze-0.9.0-0066-zh_CN.bin)
- 中文使用说明书：[`doc/NanoVNA-H4-Breeze_User_Guide_CN.pdf`](doc/NanoVNA-H4-Breeze_User_Guide_CN.pdf) · [DOCX 可编辑版](doc/NanoVNA-H4-Breeze_User_Guide_CN.docx)
- 英文原版说明：[`README.md`](README.md)

## 汉化范围

已完成简体中文的主要范围：

- 首页（测量方式选择）、六个测量模式：频率响应、天线驻波比、天线分析、多频段驻波比、线缆工具、LC 测量。
- Breeze 菜单、参数页、快捷键、校准步骤和提示框。
- 天线调谐、多频段驻波比、频率响应、天线详情、线缆分析、线缆 TDR、线缆损耗、LC 测量和 LC 曲线。
- 文件浏览器按钮、microSD 提示、USB 连接对话框、关于页。
- 专业模式（原版经典界面）的菜单和大部分设置项。

仍然保留英文或技术简称的部分：

- 专业经典界面中的部分测量读数、图形标注、标记格式名称（例如 `R + jX`、`R + L/C`）以及
  `plot.c`/`measure.c` 中的技术缩写。
- 串口终端、诊断信息、版本/硬件信息和调试输出。
- 用户数据：频段名称、主题名称、线缆预设、校准文件名、microSD 文件名等。
- 通用单位和公式，例如 kHz、MHz、GHz、dB、S11、S21、M1、M2、Z0、TDR、Smith。
- 中文只使用内置界面字符集。SD 卡上的任意中文文件名或用户自定义中文主题名不一定能完整显示。

## 构建与字库信息

- F303 目标改用 `-Os` 编译，以容纳中文字库；当前中文构建的代码区占用约 233 KiB，
  在 234 KiB 的 `flash0` 中剩余约 1 KiB。若继续增加界面文字，请先检查 Flash 余量。
- 中文字库使用 Fusion Pixel Font 12px（SIL OFL 1.1），生成表为 `cjk_font.c` / `cjk_font.h`。
- 只嵌入固件字符串实际使用的字符。当前为 358 个字形，每字 18 字节，另有码表和简单索引。
- 字库按 1 倍（12px 字体）和 2 倍（22px 字体）整数倍绘制；12px 字库只取实际有墨的 11 行，
  以匹配原有字体行高。
- 字体许可见 [`tools/FusionPixel-OFL.txt`](tools/FusionPixel-OFL.txt)；使用的 TTF 子集见
  [`tools/fusion-pixel-12px-subset.ttf`](tools/fusion-pixel-12px-subset.ttf)。
- 主线程栈从 0x200（512 字节）增至 0x300（768 字节），为中文 AA 文本渲染留出余量；RAM 仍然足够。

## 测量界面

| 主界面 | 天线调谐 |
| :---: | :---: |
| ![测量方式选择](doc/breeze-zh/measurements.png) | ![天线调谐](doc/breeze-zh/tune.png) |
| 按测量方式进入；触摸或摇杆选择。 | 比较目标驻波比、最低驻波比和 2:1 带宽。 |

| 天线分析 | 频率响应 |
| :---: | :---: |
| ![天线分析](doc/breeze-zh/antenna-analysis.png) | ![频率响应](doc/breeze-zh/response.png) |
| 查看电阻、电抗、阻抗、相位或史密斯圆图。 | 查看 S21 幅度、S11 驻波比、S21 相位和滤波器分析。 |

| 线缆分析 | LC 测量 |
| :---: | :---: |
| ![线缆分析](doc/breeze-zh/cable-analysis.png) | ![LC 测量](doc/breeze-zh/lc.png) |
| 测量长度、速度因子、阻抗、传播时延和终端状态。 | 测量电感、电容和自谐振频率，并可绘制 Q 曲线。 |

以上截图由仓库自带的 `tools/sim` 主机模拟器生成；模拟器用于检查界面布局和部分测量流程，
不代表实际硬件的测量精度。

## 安装

**先确认型号。** 本构建面向带有 STM32F303 的 NanoVNA-H4。

1. 备份当前固件和 microSD 卡。如果已经安装 Breeze，可使用 **设置 → 固件 → 导出固件** 将固件镜像保存到 SD 卡。
2. 取得 H4 固件镜像。发布包中已提供 `dist/NanoVNA-H4-Breeze-0.9.0-0066-zh_CN.bin`，也可以按下方说明自行构建。
3. 使用 USB 数据线连接仪器。在 Breeze 中选择 **设置 → 固件 → 重置并进入 DFU**。首次安装时，按当前固件的 DFU 流程操作。
4. 运行 `dfu-util -l`，确认目标设备显示为 `0483:df11`，内部 Flash 位于 `0x08000000`，且 alternate setting 为 0。写入前断开其他 DFU 设备。
5. 写入固件并等待传输完成后再断开 USB。

```sh
dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D dist/NanoVNA-H4-Breeze-0.9.0-0066-zh_CN.bin
```

重启后，在 **设置 → 版本** 中核对版本，然后重新校准准备使用的测量模式。

## microSD 卡设置

推荐使用 microSD 卡。插入卡可启用专用线缆/LC 校准、线缆预设、自定义主题、保存的配置和截图等完整功能。

新卡请在根目录创建 `Settings` 文件夹，并从本仓库复制以下文件：

| 仓库文件 | microSD 位置 | 用途 |
| --- | --- | --- |
| [`doc/cables.ini`](doc/cables.ini) | `/Settings/cables.ini` | 线缆工具使用的线缆名称和速度因子 |
| [`doc/themes.ini`](doc/themes.ini) | `/Settings/themes.ini` | 五套显示主题及其校准颜色 |

首次开机前插入卡。Breeze 会在缺少时自动创建校准文件夹和默认的 `/Settings/bands.ini`；复制提供的
`themes.ini` 可获得全部五套主题。

### 卡内目录

| 位置 | 内容 |
| --- | --- |
| `/Calibration/` | 通用校准文件 |
| `/CalibrationAdv/` | 专用线缆和 LC 校准数据 |
| `/Settings/` | 频段定义、线缆预设、主题和测量配置 |
| 卡根目录 | 截图和固件镜像 |

升级前请备份现有卡。保留自定义设置，并准备在存储格式变化时重新校准。

## 频率范围与限制

以下范围只是设计参考，并未在整个范围内验证精度。

### 线缆分析

| 参数 | 设计范围 |
| --- | ---: |
| 线缆长度 | 0.4–120 m |
| 速度因子 | 50–95% |

这些范围适用于自动线缆分析。高衰减、阻抗不连续或开路/短路器不理想会影响结果，甚至导致检测失败。
测量长度前请先确认线缆的速度因子。

### LC 测量

| 参数 | 建议范围或限制 |
| --- | ---: |
| 电感 | 10 nH–500 µH |
| 电容 | 5 pF–200 nF |
| L/C 测量扫描范围 | 50 kHz–100 MHz |
| 自谐振频率 (SRF) 搜索 | 最高 900 MHz |

这些元件值范围只是建议工作范围。Breeze 可能显示超出范围的值，但读数可能不可靠。900 MHz 上限仅适用于
自谐振频率搜索。

- 接入 CH0 前请先给电容放电。
- 使用短而硬的触点；更换夹具后重新进行开路/短路补偿。夹具的寄生参数会影响接近下限时的读数。
- 元件损耗过大时，读数可能不稳定，或难以检测谐振。

## 校准

引导式校准时，绿色表示已完成的步骤，黄色表示下一个标准件。例如开路和短路完成后，下一步是连接负载。
改变频率范围或测试连接后，请检查校准状态。

如果继续使用专业模式（原版经典界面），校准、扫频和绘图方式与上游 NanoVNA-H 相同。Breeze 的专用线缆和 LC
校准数据保存在 microSD 的 `/CalibrationAdv/` 目录。

## USB 连接

使用 USB 数据线将仪器连接到电脑。在 **USB 已连接** 屏幕中选择模式：

- **串口 / CDC**：兼容的 NanoVNA 上位机可通过串口控制仪器并读取测量数据。
- **大容量存储**：将 microSD 卡作为 USB 磁盘访问。可以在不取出卡的情况下复制截图，或更新 `/Settings/` 中的文件。

大容量存储模式会暂停测量和串口通信。切换模式或拔出数据线前，请先在电脑上弹出该磁盘。

## 从源码构建

需要安装 GNU Make 和 Arm GNU 嵌入式工具链（`arm-none-eabi-gcc`）。源码包中的 `ChibiOS.7z`
需先解压到 `ChibiOS/`；如果已经解压则可跳过。预生成的 `cjk_font.c` 已包含在源码中，
普通构建不需要 Python；只有修改界面文字后才需要重新生成字库。

```sh
# 仅在源码包未包含展开的 ChibiOS/ 目录时需要
7z x -y ChibiOS.7z

# 可选：修改了中文界面文字后重新生成字库
# 需要 Python 3 和 Pillow
python3 tools/gen_cjk_font.py

make TARGET=F303 -j"$(nproc)"
arm-none-eabi-size build/H4.elf
```

生成的镜像为 `build/H4.bin`。开发分支版本可能比截图中的版本更新，请以 `breeze_version.h` 为准。

### 修改中文界面文字

1. 修改源码中的中文字符串。
2. 如果新字符串包含当前子集 TTF 没有的字，请用完整的 Fusion Pixel 12px 字体重新生成子集：

   ```sh
   python3 tools/subset_fusion_font.py /path/to/fusion-pixel-12px-proportional-zh_hans.ttf
   ```

3. 生成嵌入式字库：

   ```sh
   python3 tools/gen_cjk_font.py
   ```

4. 重新构建并检查 Flash 余量。生成器会在字体缺字时报错，避免固件出现方框。

## 主机测试

Breeze 自带的主机模拟器和测试可用于验证布局、数据处理和部分界面逻辑：

```sh
make -C tools/sim test
```

测试不模拟真实 SPI、DMA、USB 或射频时序，也不能代替在真实 NanoVNA-H4 上验证。

## 许可与致谢

Breeze 基于 [hugen79/NanoVNA-H](https://github.com/hugen79/NanoVNA-H) 1.2.50 及
[原版 NanoVNA](https://github.com/ttrftech/NanoVNA)（Tomohiro Takahashi / edy555）的工作。
感谢 DiSlord 和所有 NanoVNA 贡献者。

固件按 [GNU GPL v3 或更高版本](https://www.gnu.org/licenses/gpl-3.0.html) 分发。内置的 Fusion Pixel Font
12px 字体按 SIL Open Font License 1.1 授权，许可文本见 `tools/FusionPixel-OFL.txt`。
本文档中的中文翻译和汉化代码是在上述许可证下提供的社区补充。
