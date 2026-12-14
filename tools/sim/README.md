# Breeze host simulator (Multi Band SWR)

Independent PC build. It uses the firmware's `antenna_tune.inc`, marker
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

The tests compare incremental and full Antenna Tune renders pixel by pixel,
exercise marker moves, all zoom levels, Band Manager multi-selection and Apply,
synthetic RF models, Touchstone parsing and interpolation, Multi Band SWR cyclic scanning and redraw, and the shared
calibration/battery header (including status precedence and unchanged redraw).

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

`bands.ini` uses the real firmware parser; an invalid file falls back to
built-in bands. The file is read at simulator startup, not from a real microSD.

## Scope and limits

The complete Antenna Tune and Multi Band SWR screens are firmware code. The Antenna SWR and Band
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
