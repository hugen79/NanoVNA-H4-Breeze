# Cable Analysis (0054c)

- Cable length keypad: remove kilo (`k`) and milli (`m`); enter metres with OK. Native Profi is unchanged.
- Velocity factor: one decimal percent (1.0–100.0), both manual and measured;
  enter `%` to accept. Cable and `%` each span half of the right column.
- Copy the supplied `doc/cables.ini` to the root of microSD. It contains
  quoted cable names and dimensionless velocity factors, e.g. `"RG-316", 0.695`.
  The picker reads six valid entries per page in file order. A selected preset
  immediately confirms the VF via the normal keypad callback and returns to
  Cable Analysis settings. Back without selecting preserves the previous keypad
  input. Focus movement redraws only the old/new items; paging updates the list
  and affected footer controls, not the header or entire screen. Missing/unreadable file or invalid lines do not
  prevent manual entry. Names up to 63 bytes, lines up to 127 bytes; extra VF
  decimals in the file round to the nearest 0.1 percentage point. No SD writes
  to the cable list, no deletion or migration. The list is not a calibration
  standard; verify manufacturer VF for the actual cable.
- Only numeric results and Details, no Cable Analysis plot. Back / Details /
  Save on the result screen. TDR and Cable Loss remain separate future modes.
- The profile record stays 1720 bytes; the Cable-only unused expansion field
  stores the fractional digit. The picker uses the existing 8020-byte shared
  plot union and SPI scratch; FatFs is closed/unmounted before LCD rendering.
  No extra static SRAM or CCM arrays. Host tests do not establish ARM flash,
  nested stack usage, actual SD timing, or RF accuracy.

## Shared Breeze UI style

New Breeze modes and dialogs use the existing themed UI: shared header,
`grid_tile_frame` (normal border 1 px, focused accent border 2 px), existing
Atkinson fonts and `band_tile_font` for fitting text. Keep Back at bottom left.
Do not introduce a separate palette, font or arbitrary button style.
The cable picker uses standard menu margins and gaps, with full-width rows
for cable names and a separate VF column. Cable Analysis keeps the unboxed
large Atkinson digits on the measurement background; secondary values and
Details use Antenna Details-style numeric tiles. Preserve agreed screen
geometry and functionality; update only changed regions, including focus.
Reuse shared rendering helpers in later TDR, Cable Loss and Components modes.

Lever pagination (0054d): Next/Prev retains focus after a page change. At
the first/last page the now-disabled control retains its focus outline;
repeated clicks do nothing. Moving the lever skips disabled controls.
Touch pagination retains its previous behavior; unchanged footer controls
and the header are not repainted.
