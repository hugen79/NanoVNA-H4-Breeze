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
