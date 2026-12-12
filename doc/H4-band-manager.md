# H4 UI 0.3.0 — Band Manager

For the 480 × 320 H4 target. This increment leaves the measurement launcher and
plot geometry unchanged. Open Main menu → Frequency → Bands / range.

- Bands: choose presets. The quick list shows entries with `true`; All bands
  shows the complete list. Next/Prev page navigates lists longer than nine.
- Single band / Multi band: select one preset or toggle multiple presets. The
  current implementation uses one continuous sweep spanning the selected bands,
  including gaps. It does not implement a separate sweep per band yet.
- Expansion: integer percentage from 0 to 1000, per side. In Per-band mode,
  expand each selected band's own width and use the minimum start and maximum
  stop. In Total mode, expand the whole combined span. The actual firmware
  FREQUENCY_MIN/MAX constants bound the result.
- Start / Stop: enter manual bounds (Hz, k, M or G keypad). Expansion is not
  reapplied to a manual range until selecting a preset or pressing Reset range.
- Apply: validates the draft and applies both endpoints through the original
  sweep/grid update path once. If an enabled calibration does not cover the
  entire new range, it is switched off; enable/calibrate again explicitly using
  the existing Calibration menu. The button warns before applying.
- Back or Plot: leaves the editor without applying frequency changes. The last
  applied selection and expansion are retained in RAM, not written to SD yet.
- Reload bands: reloads the file and resets the draft to current plot bounds.

## File format

Copy the existing `bands.ini` into the root of a FAT-formatted microSD. It is
read at startup and when Reload bands is pressed. Despite its extension this
file is CSV, with no header:

```csv
"40m",7000000,7200000,true
"30m",10100000,10150000,true
"20m",14000000,14350000,true
```

Fields: name (1–15 printable ASCII characters, no comma or quote), start in
integer Hz, stop in integer Hz, quick-list flag true/false (case insensitive).
CRLF/LF, optional UTF-8 BOM, blank lines and lines starting with # or ; are
supported. Up to 32 unique names, maximum 79 bytes per input line excluding LF.
Out-of-range or malformed rows, duplicates, empty files, I/O errors, and files
exceeding limits fall back to the entire built-in table (24 original rows).
Missing file or card uses the same built-in table. A valid file replaces, rather
than appends to, the default table. The SD file is read-only in this increment.

## PC test

```sh
cc -std=c11 -Wall -Wextra -Werror -I. bands.c tests/test_bands.c -o /tmp/test-bands
/tmp/test-bands /path/to/original/bands.ini
```

This test expects the original supplied file with 24 rows. Firmware build and
physical tests remain separate. The original SD screenshot shortcut is retained.
