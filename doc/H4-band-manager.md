# H4 UI 0.3.1 — Band Manager

For the 480 × 320 H4 target. This increment leaves the measurement launcher and
plot geometry unchanged. Open Main menu → Frequency → Bands / range.

- Bands: choose presets. The quick list shows entries with `true`; All bands
  shows the complete list. Clean on page one clears all selected bands, retaining
  the current draft frequencies. Next page/Back navigates the list, including
  a second page with the filter control for short custom lists.
- Tap any band to toggle it; no Single/Multi switch. One or more checked
  bands define one continuous sweep spanning the selection, including gaps.
  Clearing the last band keeps the current draft bounds as a custom range.
  Separate sweeps per band are not implemented yet.
- Expansion: integer percentage from 0 to 1000. In Per-band mode,
  add that percentage of each selected band's own width on each side, then
  use the minimum start and maximum stop. In Total mode, increase the complete
  combined span by that percentage, splitting the added width equally between
  both sides (rounded to Hz). The actual firmware
  FREQUENCY_MIN/MAX constants bound the result.
- Start / Stop: enter manual bounds (Hz, k, M or G keypad). If bands are selected,
  changing the expansion percentage or algorithm restores automatic bounds.
  With no bands selected, expansion settings do not change manual frequencies.
- Apply: validates the draft and applies both endpoints through the original
  sweep/grid update path once. If an enabled calibration does not cover the
  entire new range, it is switched off; enable/calibrate again explicitly using
  the existing Calibration menu. The button warns before applying.
- Back on later picker pages returns to the previous page; Back on page one returns to the editor. Back from the editor applies
  a valid range and returns to Frequency. Apply returns to the plot. There is no
  separate Plot shortcut in the editor or picker. If calibration would be switched off, use the explicit Apply button in
  the editor after reading its warning. Invalid drafts stay in the editor.
  Cancel leaves without applying. The last applied selection and expansion are
  retained in RAM. From 0027, explicit Apply or Plot persists changed
  Breeze profiles to SD (or Flash A/B if unavailable); Back and Cancel do not write profiles.
- Reload bands: moved to Settings → Expert settings → More. Reloads the file
  and resets the draft to current plot bounds.

## File format

As of 0026, `bands.ini` is a versioned CSV file in `/Settings/` on a FAT-formatted
microSD. The first line must be `# Breeze bands v1`. The exact 22 default
entries are in [bands.ini](bands.ini) (14 quick-list entries). The firmware
creates this file from its built-in table if missing, at boot or Reload bands.

```csv
# Breeze bands v1
"40m",7000000,7200000,true
"30m",10100000,10150000,true
"20m",14000000,14350000,true
```

Fields: name (1–15 printable ASCII characters, no comma or quote), start in
integer Hz, stop in integer Hz, quick-list flag true/false (case insensitive).
CRLF/LF, optional UTF-8 BOM, blank lines and lines starting with # or ; after
the version header are supported. Up to 32 unique names, maximum 79 bytes per
input line excluding LF. A valid file replaces, rather than appends to, the
built-in table. A missing/wrong version, malformed rows, duplicates, empty
file or values outside the allowed limits cause the service file to be deleted
and recreated from the built-in table. There is no migration or conversion.
Copy the current versioned template to preserve a custom list; older
unversioned files will be replaced. On I/O failure or no card, use the built-in
list without deleting the existing file. User measurements are not touched.
Saved profile band masks are cleared if the table hash changes, retaining
explicit sweep endpoints.

## PC test

```sh
cc -std=c11 -Wall -Wextra -Werror -I. bands.c tests/test_bands.c -o /tmp/test-bands
/tmp/test-bands doc/bands.ini
python3 tests/test_band_storage_host.py
```

The first test compares all 22 rows with the compiled table. The second runs
firmware storage functions against a mocked FatFs. Hardware tests remain
separate.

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

### Breeze 0.4.1.2: expansion diagnostics

For 40m + 30m + 20m and Expansion=30%, Per-band gives 6940000–14455000
Hz and Total gives 4795000–16555000 Hz. The algorithm tile explains equal
results (no selected bands, zero expansion, one band, or equal bounds).
On a calculation error, the previous algorithm and bounds are retained and
Apply is blocked until a valid edit is made. Only changed endpoint tiles
are explicitly invalidated; no full-screen clear is needed.

### Breeze 0.4.1.3: expansion semantics and picker navigation

Total now means the percentage added to the **whole** sweep width, split
between the two edges; Per-band remains a percentage added per edge. This
applies to any nonempty selection, including a single band. For 20m at 30%,
Per-band is 13895000–14455000 Hz; Total is 13947500–14402500 Hz. For
40m + 30m + 20m, Per-band is 6940000–14455000 Hz; Total is
5897500–15452500 Hz. The older 0.4.1.2 Total values above are historical.
Saved explicit endpoints remain intact until the next automatic calculation.
With no selected bands, the algorithm button is dimmed and does nothing.
At zero expansion or when clamped/rounded to the same endpoints, results may
still coincide. The picker header shows live exact draft START/STOP in Hz;
only its right part changes when needed, using an unused existing cache slot.
Back on page two returns to page one (on any later page, the preceding page).
No new static RAM allocations or changes to measurement code.


### Breeze 0.4.1.4: absolute frequency expansion

One full-width Expansion tile replaces both former algorithm controls.
For selected bands, let lo be the smallest original START and hi the largest
original STOP. With percentage p, the effective sweep starts at lo-lo*p/100
and ends at hi+hi*p/100 (rounded to Hz and clamped to hardware limits).
Example: 10–15 MHz at 30% becomes 7–19.5 MHz. Zero restores the exact preset
edges. A manual START/STOP edit remains possible; selecting bands or editing
Expansion recomputes from the original presets, not the previously expanded
endpoints. With no selected bands, Expansion edits only its stored percentage.
The full-width Bands tile displays selected names and the original frequency
interval on the third line, independent of Expansion or manual edits. Long
lists abbreviate the names with a remaining count rather than losing the
frequency line. The final sweep endpoints remain in the START/STOP tiles.
Stored profiles retain their actual endpoints until the next preset/Expansion
edit. As of 0028, profiles use profiles.bin on SD or internal Flash A/B, not modes.ini.
The former reserved per_band byte is now show_bands (0041). It controls only
automatic amateur-band graph overlays, independently per mode, and is saved
with Apply/Plot. Existing profile layout is unchanged. The Band range editor
has Expansion on the left and a green/grey Show bands tile on the right.
Cancel discards the draft, while Back retains the existing implicit-apply
behavior. Zoom uses the visible span; the overlay never changes acquisition.

Breeze 0.4.1.7: Band range (raw Bands endpoints and draft Start/Stop) and
Select bands (header draft range) use the native integer-Hz `%q` formatter,
with automatic units and full 1 Hz precision. Font sizes and geometry are
unchanged.
