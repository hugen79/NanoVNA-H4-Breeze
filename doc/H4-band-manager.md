# H4 UI 0.3.1 — Band Manager

For the 480 × 320 H4 target. This increment leaves the measurement launcher and
plot geometry unchanged. Open Main menu → Frequency → Bands / range.

- Bands: choose presets. The quick list shows entries with `true`; All bands
  shows the complete list. Next/Prev page navigates lists longer than nine.
- Tap any band to toggle it; no Single/Multi switch. One or more checked
  bands define one continuous sweep spanning the selection, including gaps.
  Clearing the last band keeps the current draft bounds as a custom range.
  Separate sweeps per band are not implemented yet.
- Expansion: integer percentage from 0 to 1000, per side. In Per-band mode,
  expand each selected band's own width and use the minimum start and maximum
  stop. In Total mode, expand the whole combined span. The actual firmware
  FREQUENCY_MIN/MAX constants bound the result.
- Start / Stop: enter manual bounds (Hz, k, M or G keypad). Expansion is not
  reapplied to a manual range until changing the preset selection.
- Apply: validates the draft and applies both endpoints through the original
  sweep/grid update path once. If an enabled calibration does not cover the
  entire new range, it is switched off; enable/calibrate again explicitly using
  the existing Calibration menu. The button warns before applying.
- Back from the band picker returns to the editor. Back from the editor applies
  a valid range and returns to Frequency. Apply returns to the plot. There is no
  separate Plot shortcut in the editor or picker. If calibration would be switched off, use the explicit Apply button in
  the editor after reading its warning. Invalid drafts stay in the editor.
  Cancel leaves without applying. The last applied selection and expansion are
  retained in RAM, not written to SD yet.
- Reload bands: moved to Settings → Expert settings → More. Reloads the file
  and resets the draft to current plot bounds.

## File format

Copy the existing `bands.ini` into the root of a FAT-formatted microSD. It is
read at startup and when Reload bands is pressed in Expert settings → More. Despite its extension this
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

## UI 0.3.1 menu refresh

The full-screen H4 menu compares each visible tile's final label, icon,
focus and color with a small RAM cache. Unchanged tiles produce no LCD pixel
writes. The header and menu body are rebuilt when their content/layout changes;
returning from a keypad or other screen invalidates the cache. Existing plot
rendering, SPI driver and screenshot function are unchanged. Cache capacity is
16 tiles; any additional tiles are drawn without caching.

## UI 0.3.2 — CCM placement

Only new H4 UI static state is moved: menu visibility/cache and the band
manager's table, picker and editing state. Zero-initialized objects use
`.ram4_clear.h4_ui`; nonzero initializers use `.ram4_init.h4_ui`. Existing
ChibiOS startup and linker sections initialize these regions. No linker script,
legacy global, stack, heap policy, ADC/SPI/DMA buffer or measurement algorithm
is modified. SD data is still read through the original SRAM `spi_buffer`;
CCM holds only CPU-parsed entries.

After an ARM build inspect `build/H4.map`: all relocated symbols must be
in 0x10000000..0x10001FFF, and original DMA buffers must remain in
0x20000000..0x20009FFF. Compare `__heap_base__` and `__ram4_free__` with the
previous build; ordinary SRAM addresses may shift due to removed UI objects,
but no legacy memory region or allocation size is intentionally changed.

## UI 0.3.3 — apply and display actual frequency range

The Frequency launcher tile shows the live sweep endpoints (compact formatting);
Frequency submenu shows the applied band name or count and its existing precise
START/STOP values. Back and Plot no longer silently discard valid band edits.
The original sweep update function and all static memory placement are unchanged.

## UI 0.3.4 — keyboard and return navigation

H4 numeric and filename keypads use the same AA fonts and palette as the menu.
Numeric keys retain the existing layout and codes; frequency unit keys show Hz,
kHz, MHz and GHz. The header has Clear and Cancel buttons. Top center remains
reserved for the debug screenshot shortcut. Typing redraws only the field and
pressed key, not the entire screen. Menu-invoked entry restores its existing
menu level and focus on completion/cancellation; plot-invoked entry returns to
the plot. The original file-save completion behavior is preserved. Canceling a
filename entry resumes sweep if the save dialog had paused it.
New navigation state is CCM-only; no legacy SRAM object has moved. The existing
numeric callback and sweep code remain in use. A multiplier that cannot fit in
the input buffer is refused instead of being truncated or overrunning.
Host test: `python3 tests/test_keypad_host.py` (simulated LCD and callbacks).

## UI 0.3.5 — compact Band range

Full-width two-line Bands tile, with selected names and a remaining count when
the list is too long; Expansion / expansion type and Start / Stop beneath it.
Back / Cancel / Apply occupy the bottom row. Reset range is removed; changing
the selection restores automatic calculation. Reload bands remains in Expert
settings → More. Plot is hidden in the range editor and picker, including its
touch hit area. The existing per-tile refresh cache distinguishes this layout
from ordinary eight-tile menus. No new static RAM allocations.
