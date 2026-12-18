# Cable Analysis (0054c)

- Cable length keypad: remove kilo (`k`) and milli (`m`); enter metres with OK. Native Profi is unchanged.
- Velocity factor: one decimal percent (1.0–100.0), both manual and measured;
  enter `%` to accept. Cable and `%` each span half of the right column.
- Copy the supplied `doc/cables.ini` to `/Settings/` on microSD. It contains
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
Details follow the original 0054 unboxed report layout (restored in 0054g). Preserve agreed screen
geometry and functionality; update only changed regions, including focus.
Reuse shared rendering helpers in later TDR, Cable Loss and Components modes.

Lever pagination (0054d): Next/Prev retains focus after a page change. At
the first/last page the now-disabled control retains its focus outline;
repeated clicks do nothing. Moving the lever skips disabled controls.
Touch pagination retains its previous behavior; unchanged footer controls
and the header are not repainted.

## 0054f — Automatic far-end termination

- No manual Termination selector. Measure cable spans the third row,
  with the OPEN / SHORT connection hint. The former profile selector byte
  remains reserved/ignored in Cable Analysis; storage layout is unchanged.
- Determine the sign from low-frequency Re(S11), retain the existing
  initial-phase, reflection, frequency-range and sampling checks, and
  publish OPEN or SHORT only after accepting the quarter-wave crossing.
  Both length and VF use the same path. A loaded or nonuniform cable is
  not supported by this estimator. This is an inference, not proof of the
  physical far-end condition: aliasing, loss and other discontinuities can
  mislead it. No valid crossing or invalid calibration gives Unknown.
- The measurement screen and Details show the inferred termination. The
  original 0054f footer placement is superseded by 0054g below.
- Host regression includes OPEN/SHORT transitions within the same active
  sweep mode, stale/manual profile flags, invalid data and calibration,
  and the new setup geometry. Hardware accuracy and ARM size remain to
  be verified.

## 0054g — Report layout

- Restore the unboxed 0054 parameter layout on the main screen and Details;
  use the current theme's text, secondary text and background roles. Keep
  current Back / Details / Save controls and the large numeric readout.
- Display inferred OPEN / SHORT / Unknown to the right of the Cable length
  or Velocity factor title, using the largest fitting existing Atkinson font.
  Footer retains sweep range and point count. Update the termination field
  independently; clearing its fixed rectangle prevents stale glyphs.
- Regression checks verify a termination-only change leaves every pixel
  outside its rectangle unchanged, including transitions through Unknown.

## 0054h — Measurement screen spacing

- Place the inferred termination at the vertical center of the large
  numeric result, in a separate right-hand field. Use the existing
  largest fitting Atkinson font; reserve width so long values cannot
  collide with the termination. Center the title over the numeric area.
- Move both parameter columns down by 9 px. Place the S11 status at the
  same height as the sweep range and point count, centered in their gap.
  Long diagnostics may be abbreviated on the main screen; Details retains
  the full diagnostic. Theme roles and the Details layout are unchanged.
- Host regression covers independent updates of the termination and
  footer, including long frequency labels and a six-digit result.

## 0054i — Details screenshot and spacing

- Details has two equal footer buttons, Back and Save (native BMP capture),
  operable by touch and lever. Save stays in Details.
- Nine rows use a 27 px pitch across the available height. Omit the redundant
  S11 diagnostic text in Details; the header calibration status and the main
  measurement screen diagnostic remain unchanged.
