# Breeze host simulator (0.7.0)

Independent PC build. It uses the firmware's `antenna_tune.inc` and `frequency_response.inc`, marker
bitmaps, fonts and extracted UI/format/SWR functions from the working tree.
The Band Manager state machine, range validation, input callbacks, menu tables,
tile geometry and label drawing are extracted directly from `ui.c`.
Nothing is added to the STM32 build. GPL-3.0-or-later; existing source licenses
are retained. Inspired by NanoVNA-DipStick's host simulation approach, without
copying its simulator code.

## Ubuntu / WSL2 (WSLg for the interactive window)

From the firmware root:

```sh
sudo apt install build-essential python3 pkg-config libsdl2-dev
make -C tools/sim
./tools/sim/build/breeze_sim
```

Run the independent headless tests without SDL2 or a graphical display:

```sh
make -C tools/sim test
./tools/sim/build/breeze_headless --screenshot /tmp/breeze.ppm
```

Preview the four Antenna Analysis views (headless or interactive):

```sh
./tools/sim/build/breeze_headless --antenna-analysis rx --screenshot /tmp/rx.ppm
./tools/sim/build/breeze_headless --antenna-analysis swr-x --screenshot /tmp/swr-x.ppm
./tools/sim/build/breeze_headless --antenna-analysis z-phase --screenshot /tmp/z-phase.ppm
./tools/sim/build/breeze_headless --antenna-analysis smith --screenshot /tmp/smith.ppm
```

Preview the actual Cable TDR graph renderer with a synthetic signed impulse
and the real frequency/distance planner (not a physical RF acquisition):

```sh
./tools/sim/build/breeze_headless --tdr-preview --tdr-zoom 4 --screenshot /tmp/tdr.ppm
```

The TDR selftest exercises continuous updates, marker, zoom, Save, Memory,
joystick, cancellation and stale results, reduced bandwidth and cache ownership.
Sinc tests verify exact FFT nodes, constants, signed values, boundaries,
accuracy against the Lanczos reference and reconstruction of a sampled sine; zoom tests cover
FFT sample dots and the maximum-magnitude automatic marker.
The real SD reader, FFT and Kaiser functions are tested independently by
`tests/test_cable_adaptive_sd_host.py` using simulated RF.

Add `--s11-controls` to preview the Smith button strip. The Smith-only view
has no separate S11 LogMag or VSWR graph. Smith Save hides the controls before
capturing the simulated screen. In Antenna Analysis, the rectangular views
cycle Analysis instead of Zoom.

The tests cover Antenna Analysis graph combinations, resonance and minimum SWR,
M1 details, Smith geometry, complex Memory Trace, stable label redraw, themed
SWR=2 guide, control timeout and clean capture, plus all four Frequency Response graphs, axis policies,
filter analysis, Memory Trace, zoom and ownership transitions. The band
fixture in `tests/fixtures/bands-v1.ini` is used if `doc/bands.ini` is absent.
A missing standalone band storage test is explicitly reported as SKIP.
The tests compare incremental and full Antenna Tune renders pixel by pixel,
exercise marker moves, all zoom levels, Band Manager multi-selection and Apply,
synthetic RF models, Touchstone parsing and interpolation, Multi Band SWR cyclic scanning and redraw, and the shared
calibration/battery header (including status precedence and unchanged redraw).
A separate navigation test compiles the actual Measurements / Settings / Profi
transition callbacks, menu tables, disabled mode checks, cache ownership
transitions and launcher hit geometry with hardware stubs.
The native sidebar, keypad and browser rendering still require hardware testing.

## Controls

- From Antenna Tune, Back opens its setup; Back again opens the host Measurements
  launcher. Choose Antenna SWR or Multi Band SWR, then Plot. Antenna SWR always
  opens the aggregate graph; Multi Band SWR always opens the overview (even
  for one band). An empty selection shows a message instead of scanning.
- In Multi Band SWR: Up/Down (keys or buttons) select and scroll, Enter/Open
  opens detail; click a row to select, click again to open. Esc returns.
- Mouse: firmware Antenna Tune buttons and host-rendered Antenna SWR / Band Manager menus.
- Left/right or down/up: move M1 (keyboard repeat supported).
- Z: zoom; B: bands; Esc: Back / Measurements.
- S: cycle SWR scale; L: cycle SWR limit.
- M: cycle antenna, band-pass filter, open cable, open, short and 50-ohm load.
- [ / ]: shift model resonance; - / =: change antenna feed resistance.
- T: host-only S11/S21 log magnitude preview; T or Esc to return to Antenna Tune.
- F: return to last successfully loaded Touchstone file (resets the sweep to its range).
- F5: compare current incremental Antenna Tune render with a forced full redraw.
- F12 or Save: save `breeze-screenshot.ppm` in the current directory.
- In Band range: select one or several bands; Quick/All and pages follow
  firmware callbacks. Use digits, Backspace, Enter or Escape in the host numeric
  input, or click the on-screen keys. Frequency input is integer Hz, expansion
  is integer percent. Default expansion is the firmware's 30%.

## Touchstone and band presets

```sh
./tools/sim/build/breeze_sim --touchstone /path/to/antenna.s1p
./tools/sim/build/breeze_sim --touchstone /path/to/filter.s2p
./tools/sim/build/breeze_sim --bands /path/to/bands.ini
```

Options can be combined; SDL also accepts dropped files where supported by the
window system. Touchstone v1 S1P/S2P, 50-ohm reference, RI/MA/DB, Hz/kHz/MHz/GHz,
strictly increasing frequency, at least two records. S2P reads S11 and S21 in
standard 2-port order; no S12/S22 display. Complex interpolation is linear;
values outside the file's range are unavailable, never extrapolated. The sweep
starts at the file range clipped to instrument limits. Zoom interpolates the
file, it cannot create additional measured frequency resolution. Touchstone v2,
noise data and other reference impedances are not supported.

`bands.ini` uses the real firmware parser and requires `# Breeze bands v1`
as the first line (see `tests/fixtures/bands-v1.ini`). An invalid file falls back to built-in
bands. The simulator never rewrites the supplied host file; firmware storage
replacement is tested separately with mocked FatFs.

## Scope and limits

The complete Antenna Tune, Multi Band SWR and Frequency Response screens use firmware code. The Antenna SWR and Band
Manager screens reuse real callbacks, tables and tile geometry; their host
menu drawing, numeric keypad and calibration-status toggle are adapters.
Other firmware menus and the original standard plot UI are not yet integrated.
The T view is an independent diagnostic plot, not the firmware's response UI.
Synthetic models are illustrative, not calibration or RF metrology references;
model resonance is tied to the selected band's nominal center. Calibration,
battery, USB, microSD hardware, SPI/DMA timing and sweep timing are not emulated.
Save writes PPM rather than using the firmware BMP driver.

The simulator is not a hardware performance benchmark. The host build does not change the firmware binary. The extraction script intentionally fails if shared source
anchors change; update it when refactoring these firmware functions.

The shared plot workspace tests use the actual typed union. The cache harness
checks all 8,020 bytes, zeroing on ownership changes, preservation on repeated
Breeze calls, Stored Trace invalidation and native rebuild. The SWR harness
checks both states coexist during band detail and guards cleanup when the
native owner holds the memory. Host sizes are checked independently of the
STM32 linker map.

The profile tests exercise the production UI adapter with mocked acquisition
and two emulated Flash pages plus mocked FatFs calls (independent SWR/Multi/Profi settings, calibration
references, CW, changed-only Apply/Plot saves, interrupted writes and A/B recovery). The real
Flash codec rejects unknown versions, corrupted CRC and invalid fields, and
handles sequence wrap. The interactive SDL renderer is a limited UI/RF simulator; it does not emulate physical Flash or microSD persistence.
The UI adapter additionally verifies SD priority, changed-only saves, invalid-file
recovery, Flash fallback, USB MSC exclusion and profile resets.
