# Breeze H4 UI style

Use Antenna Tune as the reference for new measurement screens and menus: dark
header, left-aligned Atkinson title, calibration status on the right, battery
percentage followed by its icon. Reuse the shared `breeze_header_*` functions
in `ui.c`; don't duplicate the renderer. Back buttons stay at bottom left where
applicable. The original NanoVNA plot remains unchanged for now.

## Calibration indication

- `CAL OK`: green text, dark background, exact active full calibration.
- `CAL INT`: yellow text, dark background, interpolation within the calibration range.
- `CAL PWR`: dark text on orange, output power differs.
- `CAL OFF`: dark text on red, correction disabled, calibration incomplete,
  invalid calibration range, or sweep outside that range.

Priority: OFF, PWR, INT, OK. The strict full-calibration indicator requires
OPEN, SHORT, LOAD, ISOLN, THRU and active correction; computed terms are
checked after Done. This is a presentation policy only: existing calibration
algorithms, stored data, and correction-enable behavior are unchanged.

Battery conversion and icon match Antenna Tune. Redraw only changed status
fields, and do not write to the LCD during USB Mass Storage transfers because
MSC and LCD share the SPI buffer. The USB connected dialog shows neither calibration nor battery status. Raw screenshot viewing is unmodified.

## Select bands (0029)

Band tiles use the default Breeze palette: selected background `#20583C`,
selected text `#A6F5C4`, unselected background `#303840`, unselected text
`#E0E5EA`. No checkbox. Joystick focus retains the accent outline independently
of band selection. Band selection participates in the existing tile cache key.
The other controls, page layout, selection mask and frequency logic are unchanged.
These four palette roles are intended for the future SD theme implementation.

## Select bands typography (0030)

Band names retain their original case and spelling from the band table.
Use the existing centered Atkinson AA22 font, falling back to AA17 then AA13
for long names. Other menu labels, colors, layout and band selection behavior
are unchanged.

## Central palette (0031)

`breeze_theme.h` is the single list of 39 RGB565 color roles and one opacity
parameter. The 80-byte palette is initialized with the built-in Breeze
colors, in CPU-only CCM via the existing H4 UI section. No extra font,
framebuffer, native configuration, heap allocation or measurement state.
The role names match Theme Editor 0.2.0. `doc/themes.ini` is the editable
five-theme distribution file, NOT an additional firmware resource.

This patch connects the existing full-screen Breeze menus, band tiles,
keypad, shared status header, USB screen, Antenna Tune and Multi Band SWR
colors to the palette. The existing header uses `background`, matching
Theme Editor 0.2.0 and preserving its previous color. `header`,
`graph_grid`, `trace_2`, `trace_memory` and `overlay_opacity` are retained
for future UI work. The native marker symbol ink and callback palette
stripes still use their original native colors; neither is changed here.
Native Profi palette and drawing remain untouched. Existing SWR thresholds,
calibration flags, layouts, zoom and band selection behavior are unchanged.

No SD parser, theme selection or persistence is enabled yet. A future theme
change must invalidate all relevant menu/measurement caches and force the
shared status header to repaint; the host checks explicitly exercise this
with temporary colors and restore the built-in defaults.

### SD theme loading (0032)

At startup, before drawing Measurements, Breeze reads `themes.ini` from `/Settings/`.
Use the full five-theme file from `doc/themes.ini` or the Theme Editor 0.2.0.
The active name comes from `[settings]` / `active=`; only that section is loaded.
Known omitted keys inherit compiled Breeze defaults; unknown keys are ignored.
The file supports LF/CRLF, optional UTF-8 BOM, ASCII names of 1–23 characters,
`#RRGGBB` values and opacity 0–100. Keys are case insensitive, section names
are case sensitive. Maximum file size is 65536 bytes, line length 127 bytes
(excluding LF). Malformed active values or an absent section fall back to the
compiled palette without overwriting the user's file. The same applies to I/O
errors including close/seek failures. Missing files are created with the single
compiled Breeze palette. An explicitly unsupported version header is replaced
only after a successful complete read and close. No migration.

The UI loads once at startup (no hot reload or theme-selection menu yet). The
existing FatFs workspace and 128-byte SPI scratch area are reused; LCD DMA is
finished before mounting. No SD accesses are attempted while USB MSC owns the
card. The palette stays in CCM if the card is removed. Only the active theme
name adds 24 bytes of static CCM; the parser uses bounded temporary stack space
and a read-only role table. No new SRAM allocation or heap use. Profi colors,
profile storage and calibration are unchanged.

To test on hardware, set `active=Day` (or any other section) in the `/Settings/`
file using a PC, safely eject the card and restart H4. Test no-card fallback
separately. Changing `active=` on the device and Reload SD will come in 0033.

### Shared screen palette audit (0034)

The `header` role is now used by the shared header, including the USB screen;
its default is intentionally the configured `#1C2633` instead of `background`.
The interpolation stripe uses `cal_int`. Marker symbols choose black or white
from the quantized marker fill (integer approximate luminance), so dark custom
and Day markers remain legible. This adds no schema keys.

Shared notices, touch calibration/test, About, DFU message, brightness, and
Breeze-side SD file browser use the active palette. Browser layout, file
operations and existing bitmap fonts are retained. The sweep progress line uses
`accent` and restores the header color, and the developer screenshot feedback
uses `swr_good` / `swr_bad`. Raw screenshot pixels are not recolored. Profi
retains its native configuration palette; shared diagnostic pages invoked from
Profi no longer draw the Breeze status header. Native plot and keypad paths are
unchanged. No calibration or measurement algorithm changes.

`graph_grid`, `trace_2`, `trace_memory`, and `overlay_opacity` remain reserved for
Frequency Response and future graph screens. Theme Editor 0.2.0 still previews
the old header background and should be synchronized separately. No persistent
RAM is added. Hardware validation of color appearance, stack and LCD/SD timing
is still required.

### 0.6.0 completion (0033–0040)

Settings → Theme provides preview, Back, Apply, Reload SD and paged theme
names. `active=` persists in `themes.ini`, with temporary/backup files and
readback verification. Frequency Response uses `graph_grid`, `trace_2`,
`trace_memory` and `overlay_opacity`; no schema additions were required.
Select bands uses theme-selected green and unselected gray tiles, with
Atkinson 22 for names. Profi remains independent. See the
[release audit](Breeze-0.6.0-audit.md) for validation limits.
