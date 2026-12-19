NanoVNA - Very tiny handheld Vector Network Analyzer
==========================================================
DIY的矢量网络分析仪，原项目地址[https://github.com/ttrftech/NanoVNA](https://github.com/ttrftech/NanoVNA),修改了部分电路，增加了电池管理电路，重新设计了PCB。改进了的频率算法，可以利用si5351的奇次谐波扩展支持到900MHz的测量频率，设计了金属屏蔽片，可以减少外部干扰提高测量精度，si5351直接输出的50K-300MHz频段提供优于70dB的动态。最新版本的rev3.5版本硬件可以扩展到1.5GHz以上，更多信息请参考[NanoVNA.com](https://nanovna.com/)。

We remade NanoVNA based on edy555 (https://github.com/ttrftech/NanoVNA) , but  modified some circuits, added battery management circuits, and redesigned the PCB. The improved frequency algorithm can use the odd harmonic extension of si5351 to support the measurement frequency up to 900MHz. The metal shield is designed to reduce the external interference and improve the measurement accuracy. The 50k-300MHz frequency range of the si5351 direct output provides better than 70dB dynamic. The latest version of rev3.5 hardware can be extended to above 1.5GHz. For more information, please refer to [NanoVNA.com](https://nanovna.com/) .



![](doc/NanoVNA-H-2.jpg)


## Breeze 0060

LC Meter uses CH0 with independent three-band OSL and optional two-step fixture correction. See doc/Breeze-user-guide-notes-uk.md for the hardware test procedure.

## Breeze 0059d

Settings, Files and Profi use theme-aware 28×28 icons. Only the launcher omits submenu arrows. Cable Analysis shares the Cable TDR grid, with Calibration at middle right and Measure cable at bottom right.

Frequency Response offers S21 LogMag alone after S21 LogMag + S21 Phase. The profile stores this selection with trace 2 disabled. The left axis controls scaling. Expert settings includes the former More controls. USB commands and /Settings/config.ini remain available after removal of the .cmd browser.

## Settings (0059c)

Save config is first. Screen groups touch calibration, touch test, brightness and Flip display. Firmware contains Dump Firmware and Reset and enter DFU.

## Breeze menus (0059b)

Files opens the Profi screenshot browser. Show bands displays ON or OFF. In measurement setup, Calibration sits beside Sweep Points and Plot sits beside Back.

## microSD (0059a)

Move ordinary .cal files to `/Calibration/`, cable calibration sets to `/CalibrationAdv/` and bands.ini, cables.ini, themes.ini, config.ini and profiles.bin to `/Settings/`. The firmware creates missing directories on startup and leaves old root files untouched. Screenshots, S1P, S2P and firmware dumps stay in the root.

## Breeze 0.8.0 development — Measurements (0058k)

Six 56×40 icons use the active theme. Each icon is decoded in two 20-row
strips using the existing SPI buffer. Original artwork is in tools/Breeze-icons.svg.

## Breeze 0.8.0 development — calibration (0058h)

Cable Analysis and Cable TDR show CAL OK for a valid cable pair. After SOLT,
saving to C0 or microSD returns to Calibration. Cancel or failure keeps Save open.

## Breeze 0.8.0 development — Cable TDR (0058f)

- Measurements > Cable tools > Cable TDR: signed S11 low-pass impulse,
  automatic harmonic grid, 201 bins + two DC probes, FFT512 and three Kaiser windows.
- Continuous acquisition with distance/round-trip-delay marker, display-only
  Zoom x1/x2/x4, Memory Trace and BMP Save. x2/x4 use local windowed sinc (Lanczos-4) with FFT sample
  dots for live and memory; M2 marks the strongest absolute reflection. All graph work uses the existing
  8020-byte shared plot workspace; no framebuffer or additional calibration slots.
- Independent LOW/HIGH/UHF cable calibration. Missing/invalid UHF limits bandwidth
  to 250 MHz where needed; an asterisk after the actual stop frequency indicates
  reduced bandwidth. Missing required calibration prevents fresh results; a
  previous result is marked stale until a successful new sweep.
- Host validation uses simulated RF. Physical TDR accuracy, LCD timing and
  target Flash/stack usage remain to be verified on H4. See the
  [user guide notes](doc/Breeze-user-guide-notes-uk.md).

## Breeze 0.8.0 development — global Sweep and calibration (0056–0057a)

- Settings > Sweep: global calibration point count, bandwidth, output
  power and Enhanced Response (default OFF); measurement profiles retain their own point count. Save Config
  persists global settings. Native Profi settings remain independent.
- The five graphical measurement setups have a direct Sweep Points tile
  (51/101/201/301/401), left of Calibration, for the current profile only. Cable
  Analysis has a separate menu without Frequency range; its adaptive search
  requires both valid SD calibrations. The old fixed-grid fallback is removed
  in 0057a. Cable Loss checks both the ordinary calibration and the cable pair;
  CAL CA takes precedence if the pair is not valid. See the [user guide notes](doc/Breeze-user-guide-notes-uk.md).
- Manual Reload bands removed; bands load at startup.
  The Calibration status tile opens Load calibration:
  C0 appears first on page one only, with up to five SD files. Subsequent
  pages hold six SD files each. File tiles show the filename
  and calibration start/stop frequencies. The current calibration tile shows
  C0, the active SD filename, or RAM. Back / Prev / Next. The separate
  Apply and Recall buttons are removed in Breeze; Profi stays unchanged. See [profile storage](doc/Breeze-mode-storage.md).

## Breeze 0.8.0 development — Flash layout (0058i)

- One internal calibration slot C0, 401 points unchanged. Firmware limit
  234 KiB (239616 bytes), up 16 KiB. A/B profile pages moved; CONFIG unchanged.
- Recalibrate and re-enter profile settings after update. Old internal
  calibrations and profile sets referencing C1 are rejected, without migration.
  SD calibration files and other user files are unchanged. See [Flash layout](doc/H4-flash-layout.md).

## Breeze 0.7.0 (NanoVNA-H4 only)

- Antenna Analysis with four views: R + X, SWR + X, impedance magnitude +
  impedance phase, and fullscreen S11 Smith Chart. The three rectangular
  views reuse the Frequency Response renderer and independent axis policies.
- Optional automatic RES / MIN analysis on the rectangular plots, independent
  of M1 and Memory Trace. Cycle OFF, Resonance, Min SWR and RES + MIN directly
  in setup or on the plot; this replaces Zoom only in Antenna Analysis.
- Tap M1 information to open detailed impedance, SWR, return loss and series
  equivalent L/C at the measurement reference plane.
- Fullscreen Smith: 139 px radius, fixed dashed SWR=2 circle using existing
  theme colors, cached information labels, complex S11 Memory Trace, and
  temporary Back / Save / Memory controls (5 s). Save captures the chart
  without controls. Analysis remains visible but disabled in Smith setup.
- Independent Antenna Analysis profile, shared Bands / range and Calibration /
  Sweep settings, existing 1720-byte profile format and 8020-byte plot union.
  Cable Tools and Components remain disabled; Profi is preserved.
- [0.7.0 release audit and validation status](doc/Breeze-0.7.0-audit.md).

Build for H4 with `make TARGET=F303 -j$(nproc)`. Breeze About shows 0.7.0;
console `version` remains 1.2.50 for client compatibility. Final reported target
checkpoint (0051a): H4.bin 188476 B, remaining firmware Flash 18372 B, Heap
reservation 1556 B, CCM 6428 B used. See the audit for stack validation limits.

## Breeze 0.6.0 (historical)

- Dedicated Frequency Response screen: S21 LogMag + S11 SWR (default),
  S21 LogMag + S11 LogMag, or S21 LogMag + S21 Phase.
- Independent left/right scale policies: Default, Auto Max, Auto Min and
  Auto Min Max; shared across the three graph combinations and persisted
  through the existing Breeze profile storage.
- Independent manual M1, temporary 1x/2x/4x Zoom and BMP screenshots.
- Optional BPF, LPF, HPF and BSF analysis at peak S21 minus 3 dB;
  interpolated cutoff frequencies and bandwidth, without F0 or Q.
- One temporary Memory Trace for comparison, with no markers or analysis
  of the stored curve; no SD or Flash writes for Memory Trace.
- Theme selection, preview, Apply/Back and Reload SD in Settings. Copy
  [themes.ini](doc/themes.ini) to `/Settings/`; the active theme is stored
  in the same file. One built-in Breeze palette is available without SD.
- Select bands uses green/gray tiles, original preset names and Atkinson 22
  with fallback for long names. Profi retains its native UI and palette.
- No new static SRAM/CCM for Frequency Response; the 8,020-byte shared
  plot workspace is reused. Three future measurement groups stay disabled.
- [Release audit and hardware validation](doc/Breeze-0.6.0-audit.md).

Build for H4 with `make TARGET=F303 -j$(nproc)`. The Breeze About header
shows 0.6.0; the native NanoVNA console `version` remains 1.2.50 for client
compatibility. Hardware tests are not a complete RF validation.

## Breeze 0.5.2 (historical)

- Measurements launcher, global Settings and original NanoVNA Profi mode.
- Independent Antenna SWR and Multi Band SWR profiles on microSD, with internal Flash A/B fallback; Profi
  starts from native Flash/RTC state. Shared C0-C2 calibration slots and
  401-point limit. Unfinished modes disabled.
- 202 KiB firmware partition; 4 KiB for A/B Flash profile storage.
  Recalibrate C0-C2; previous internal calibration layouts are not migrated.
- Reuse the 8,020-byte native coordinate cache for specialized Breeze displays.
- [Hybrid profile storage](doc/Breeze-mode-storage.md): automatic changed-only Apply/Plot saves;
  save new calibrations to a slot before switching modes. No old profile migration.
- [Versioned band table](tests/fixtures/bands-v1.ini): 22 defaults, 14 quick entries.
  Missing or incompatible bands.ini is recreated; valid custom tables are retained.

## Breeze 0.5.0 (NanoVNA-H4)

- Antenna Tune: large Atkinson SWR readout, manual M1 and automatic minimum M2,
  automatic amateur-band overlays, bandwidth and antenna-length guidance.
- Temporary Zoom (1x/2x/4x/8x), incremental graph updates and SWR scale/limit
  saved with measurement profiles on microSD.
- Shared calibration and battery header; the standard NanoVNA graph is unchanged.
- USB Mass Storage dialog omits calibration and battery indicators.
- Independent [host simulator](tools/sim/README.md) for UI and Touchstone testing.

See [CHANGELOG](CHANGELOG.md), [profile storage](doc/Breeze-mode-storage.md)
and [UI style](doc/Breeze-ui-style.md).

## Breeze 0.4.2 (NanoVNA-H4)

Breeze adds task-oriented measurement menus, band selection and profiles on
microSD, four internal calibration slots, and USB CDC / Mass Storage switching.
The H4 firmware partition is 190 KiB. USB Mass Storage supports read/write with
exclusive SD ownership and automatic return to CDC after a confirmed eject or
1000 ms of continuous USB Suspend, subject to successful SD synchronization.
Always use safe removal in the host OS: Suspend alone cannot prove its filesystem
cache is flushed. See [USB mode and limitations](doc/Breeze-usb-mode.md),
[measurement modes](doc/H4-measurement-modes.md) and
[Flash layout](doc/H4-flash-layout.md). The MSC VID/PID is for private testing;
use an authorized identity before public distribution.

## 编译
## Build firmware
Breeze supports NanoVNA-H4 (`TARGET = F303`) only. The original upstream
F072 target is not a supported Breeze build.



It is recommended to compile with gcc-arm-none-eabi 8, and exceptions may occur with other versions of the compiler.
Please sync the CibiOS submodule before compiling.

```
$ git submodule update --init --recursive
```



### MacOSX

Install cross tools and firmware updating tool.

```
$ brew tap px4/px4
$ brew install gcc-arm-none-eabi-80
$ brew install dfu-util

```

### Linux

Download arm cross tools from [here](https://developer.arm.com/tools-and-software/open-source-software/developer-tools/gnu-toolchain/gnu-rm/downloads).

```
$ wget https://developer.arm.com/-/media/Files/downloads/gnu-rm/8-2018q4/gcc-arm-none-eabi-8-2018-q4-major-linux.tar.bz2
$ sudo tar xfj -C /usr/local gcc-arm-none-eabi-8-2018-q4-major-linux.tar.bz2
$ PATH=/usr/local/gcc-arm-none-eabi-8-2018-q4-major/bin:$PATH
$ sudo apt install -y dfu-util
```

```
$ make
```



### Windows
Follow [these instructions](https://gnu-mcu-eclipse.github.io/install/)to install gnu-mcu-eclipse.

Existing Code as Makefile Projiect.
Project > Properties > C/C++ Build > Setting:
Confirm that Toolchains is "GNU MCU Eclipse ARM Embedded GCC (arm-none-eabi-gcc)"

Project > Properties > C/C++ Build > Tool Chain Editor:
```
Current toolchain: ARM Cross GCC
Current builder: Gnu Make Builder
```

 Build Project.



当前版本源码基于**[DiSlord](https://github.com/DiSlord)**的源码修改，如果编译失败，请参考[NanoVNA-D](https://github.com/DiSlord/NanoVNA-D)的说明

The source code of the current version is based on the source code modification of **[DiSlord](https://github.com/DiSlord)**. If the compilation fails, please refer to [NanoVNA-D](https://github.com/DiSlord/NanoVNA- D) Description

https://github.com/DiSlord/NanoVNA-D/issues/1#issuecomment-698945620



### Debug use  Eclipse + cmsis-dap +openocd
Debugger Configurations > GBD OpenOCD Debugging, Double click to create a new setting, Select “Debugger“ label, add  config option.
```
-f NanoVNA_DAP.cfg
```





感谢[edy555](https://github.com/edy555)创建了这个项目，所有软件版权归edy555所有。
 Thanks to [edy555](https://github.com/edy555) for creating this project, all software copyrights are owned by edy555
[https://github.com/ttrftech/NanoVNA](https://github.com/ttrftech/NanoVNA)；
感谢[cho45](https://github.com/cho45)对项目做出重大改进。
Thanks to cho45 for making major improvements to the project. [https://github.com/cho45/NanoVNA](https://github.com/cho45/NanoVNA) 

感谢[DiSlord](https://github.com/DiSlord)对项目的持续改进。
Thanks to [DiSlord](https://github.com/DiSlord) for continuous improvement of the project https://github.com/DiSlord/NanoVNA-D.

以下为原项目自述
==========================================================
The following is the original project readme
==========================================================
# About

NanoVNA is very tiny handheld Vector Network Analyzer (VNA). It is standalone with lcd display, portable device with battery. This project aim to provide an RF gadget but useful instrument for enthusiast.

This repository contains source of NanoVNA firmware.

## [](https://github.com/ttrftech/NanoVNA#prepare-arm-cross-tools)Prepare ARM Cross Tools

**UPDATE**: Recent gcc version works to build NanoVNA, no need old version.

### [](https://github.com/ttrftech/NanoVNA#macosx)MacOSX

Install cross tools and firmware updating tool.

```
$ brew tap px4/px4
$ brew install gcc-arm-none-eabi-80
$ brew install dfu-util

```

### [](https://github.com/ttrftech/NanoVNA#linux-ubuntu)Linux (ubuntu)

Download arm cross tools from [here](https://developer.arm.com/tools-and-software/open-source-software/developer-tools/gnu-toolchain/gnu-rm/downloads).

```
$ wget https://developer.arm.com/-/media/Files/downloads/gnu-rm/8-2018q4/gcc-arm-none-eabi-8-2018-q4-major-linux.tar.bz2
$ sudo tar xfj -C /usr/local gcc-arm-none-eabi-8-2018-q4-major-linux.tar.bz2
$ PATH=/usr/local/gcc-arm-none-eabi-8-2018-q4-major/bin:$PATH
$ sudo apt install -y dfu-util

```

## [](https://github.com/ttrftech/NanoVNA#fetch-source-code)Fetch source code

Fetch source and submodule.

```
$ git clone https://github.com/ttrftech/NanoVNA.git
$ cd NanoVNA
$ git submodule update --init --recursive

```

## [](https://github.com/ttrftech/NanoVNA#build)Build

Just make in the directory.

```
$ make

```

### [](https://github.com/ttrftech/NanoVNA#build-firmware-using-docker)Build firmware using docker

Using [this docker image](https://cloud.docker.com/u/edy555/repository/docker/edy555/arm-embedded) without installing arm toolchain.

```
$ cd NanoVNA
$ docker run -it --rm -v $(PWD):/work edy555/arm-embedded:8.2 make

```

## [](https://github.com/ttrftech/NanoVNA#flash-firmware)Flash firmware

First, make device enter DFU mode by one of following methods.

*   Jumper BOOT0 pin at powering device
*   Select menu Config->DFU (needs recent firmware)

Then, flash firmware using dfu-util via USB.

```
$ dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D build/ch.bin

```

Or simply use make.

```
$ make flash

```

## [](https://github.com/ttrftech/NanoVNA#control-from-pc)Control from PC

See [python directory](https://github.com/ttrftech/NanoVNA/blob/master/python/README.md).

## [](https://github.com/ttrftech/NanoVNA#note)Note

Hardware design material is disclosed to prevent bad quality clone. Please let me know if you would have your own unit.

## [](https://github.com/ttrftech/NanoVNA#reference)Reference

*   [Schematics](https://github.com/ttrftech/NanoVNA/blob/master/doc/nanovna-sch.pdf)
*   [PCB Photo](https://github.com/ttrftech/NanoVNA/blob/master/doc/nanovna-pcb-photo.jpg)
*   [Block Diagram](https://github.com/ttrftech/NanoVNA/blob/master/doc/nanovna-blockdiagram.png)
*   Kit available from [https://ttrf.tk/kit/nanovna](https://ttrf.tk/kit/nanovna)

## [](https://github.com/ttrftech/NanoVNA#credit)Credit

*   [@edy555](https://github.com/edy555)

### [](https://github.com/ttrftech/NanoVNA#contributors)Contributors

*   [@hugen79](https://github.com/hugen79)
*   [@cho45](https://github.com/cho45)
