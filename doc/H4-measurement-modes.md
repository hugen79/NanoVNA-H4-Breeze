# H4-ZK UI 0.4.0 — Measurement Mode Manager

Historical design note. For current Breeze 0.7.0 behavior, see the
[release audit](Breeze-0.7.0-audit.md) and [profile storage](Breeze-mode-storage.md).

Baseline: UI 0.3.5. F303/H4, 480 x 320 only. No changes to the legacy linker
script, stack sizes, sampling, DSP, flash calibration layout or DMA buffers.

## Launcher

Six primary tiles: Frequency response, Antenna SWR, Antenna analysis
(Bode/Smith/R-X), Multi-band SWR (continuous overview), Cable tools
(native cable length analysis and bandpass TDR), Components (Ls/Cs/Q).
Advanced opens the previous launcher at the same stack depth, retaining all
legacy menus. Back from Advanced returns to Measurements; Back on Measurements
returns to the live graph. Settings is available through Advanced. No menu
header has a Plot shortcut. The active preset is outlined in green. Each mode
opens an action menu with direct access to Band range, sweep, markers and
calibration; cable modes add VF and cable-specific settings. Plot shows the
existing measurement display. Band range and Select bands retain their UI
0.3.5 layout, including the absence of the Plot header control.

## Presets and state

| Mode | Default view | Initial expansion |
| --- | --- | --- |
| Frequency response | S21 LOGMAG + S11 LOGMAG; native filter analysis | 30% |
| Antenna SWR | S11 SWR | 10% |
| Antenna Bode | S11 LOGMAG + phase | 10% |
| Antenna Smith | S11 Smith | 10% |
| Antenna R/X | S11 R + X; native resonance analysis | 10% |
| Multi-band SWR overview | S11 SWR; one continuous span | 0% |
| Cable length | S11 LOGMAG; native cable analysis | custom |
| Cable TDR | S11 LINEAR, time domain bandpass | custom |
| Components | S11 Ls + Cs + Q | custom |

Antenna SWR/Bode/Smith/R-X share one range group. Cable length and TDR share
range and velocity factor. The other modes have independent ranges; each of
the nine views separately remembers traces, scales, reference levels, markers,
measurement and transform flags while power remains on. On first entry to
frequency-response/antenna modes use the current applied band selection, or
20m if none. Initial cable span is 100 kHz–100 MHz; choose a different span for
cable length/resolution as necessary. Points and IF BW initially inherit current
settings. Reopening the already active mode does not reset edited settings.
Multi-band overview uses a single continuous sweep; sequential per-band scanning
and results table are NOT implemented in this release.

The manager uses the existing sweep/trace/marker/measure setters. Switching
mode resets the native sweep cursor and requests one fresh sweep even if paused
(continuous pause is preserved). It never changes generator power, electrical
delay, calibration coefficients, or automatically recalls a calibration slot.
If the target range exceeds active calibration, offer explicit Use range (turn
calibration off), Keep current range, or Back (cancel). Compatible ranges keep
existing correction/interpolation. Calibration is never implicitly re-enabled.
Reloading band files clears stored index masks so they cannot refer to a different
row; actual frequencies remain saved as manual ranges.

## Memory and persistence

Profile storage in `modes.c` is `.ram4_clear.h4_ui`; mode IDs in `ui.c` are CCM
zero/init sections. No new static SRAM or DMA buffers. Host test: 1200 bytes for
profiles, plus IDs (up to 8 bytes). The Cortex-M4 object contains 1200 bytes in
the CCM section. Full firmware map is required to verify final placement and
Flash usage. Existing `bands.ini` and debug screenshot shortcut are unchanged.
This section describes the initial implementation. As of 0.5.2/0024,
[profiles use SD with internal Flash fallback](Breeze-mode-storage.md); Antenna Tune
and sequential Multi Band SWR are implemented.

## Host tests

```
python3 tests/test_modes_host.py
python3 tests/test_band_layout_host.py
python3 tests/test_keypad_host.py
cc -std=gnu11 -Wall -Wextra -Werror -I. tests/test_bands.c bands.c -o /tmp/test-bands
/tmp/test-bands /path/to/bands.ini
```

Tests use mock native hardware APIs and actual extracted UI logic, not real
hardware or full firmware. Compile with `make TARGET=F303 -j$(nproc)` and check
`arm-none-eabi-size -A build/H4.elf` before flashing.

Breeze 0.4.1 persistence: see [Breeze-mode-storage.md](Breeze-mode-storage.md).

Breeze 0.4.1.1: menu navigation and band expansion fixes. Mode action-menu Plot
tiles are retained; only header Plot shortcuts are removed.

Breeze 0.4.1.6: each submenu label line selects its own font size; the
Frequency response range tile uses the original plot frequency formatter
(`%q` with Hz suffix), with compact spacing only when needed. Advanced →
Frequency retains the original stimulus controls without a Bands / range tile.
Band Manager remains available in the measurement-mode menus.

### Breeze shared button typography (0054e)

Cable Analysis is the reference for Breeze menu buttons: Atkinson 22 where
it fits, falling back to 17 and 13 as required by the existing tile width
and height. The shared multiline renderer reserves space for each value
line, including three-line calibration and band-range labels. Cable Analysis
settings (frequency, VF, mode, termination and known length) use the ordinary
theme text role, not the green success role. Explanatory connection hints,
disabled controls, selected-band colors and calibration/status colors retain
their separate theme roles. Do not introduce a separate menu style for new
modes. Reuse the shared renderers and preserve partial redraw/cache behavior.
Short graph controls and narrow file browser buttons respect their existing
geometry; a filename that does not fit the available Atkinson fonts or uses
unsupported characters retains the native browser fallback. Profi's native
menus, keypad and service screens retain their original rendering.
