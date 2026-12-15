# Breeze 0.6.0 — release checkpoint (0040)

## Scope

NanoVNA-H4 only. This audit uses the supplied 0.5.2 source archive, the
separately supplied `breeze_plot_memory.h`, and patches 0029 through 0039
(including 0035a), applied in order. It is not a review of an independently
modified local working tree. Patch 0040 changes documentation, host tests
and the Breeze About header only. The native `version` response remains
1.2.50; Profi, acquisition, calibration, profiles, DSP, ADC, DMA, and memory
layout are unchanged. No speculative Flash optimization was performed.

## Memory checkpoint

Actual H4 build reported by the developer after 0039 (bytes):

| Resource | 0034 | 0039 | Delta |
| --- | ---: | ---: | ---: |
| H4.bin | 167928 | 180112 | +12184 |
| .text | 109872 | 121568 | +11696 |
| .rodata | 57288 | 57776 | +488 |
| .data | 228 | 228 | 0 |
| .bss | 38404 | 38404 | 0 |
| CCM (.ram4_init + .ram4) | 6404 | 6404 | 0 |
| Heap | 1556 | 1556 | 0 |

Firmware partition: 206848 B; remaining after 0039: 26736 B.
SRAM: 40960 B, 39404 B before heap (39400 B in sections plus 4 B alignment).
CCM: 8192 B, 1788 B remaining. The shared workspace is 8020 B; host tests
measure the SWR pair at 2368 B and Response at 4900 B. Response has 3120 B
remaining **within the union**, not additional free SRAM. No new static RAM
is requested by 0040. Rebuild on STM32 for actual post-0040 figures.

## Code and ownership review

- `plot_cache_set_owner()` clears the shared union on owner changes and
  invalidates native coordinates and Stored Trace. Repeated same-owner
  calls preserve the state. Native drawing/search/Stored Trace guards
  are covered by the cache canary harness. SWR and Multi Band share one
  owner; `multi_leave()` checks SWR ownership. Response scale and Memory
  menus preserve the Response owner; exiting to setup returns ownership
  to SWR. The guard and navigation tests exercise these transitions.
- `response_restore_range()` checks Response ownership before accessing
  its state; USB preparation restores a temporary zoom before capturing
  profiles. No new acquisition-time display operation was added.
- `response_line()` / `tune_segment()` and `response_overlay_text()` /
  `tune_graph_text()` have similar rasterization logic. Their behavior is
  not identical (line thickness, blending over existing pixels versus
  palette background, tile dimensions). `response_marker()` and
  `tune_graph_marker()` likewise share marker resources but differ in
  positioning. A common renderer is a candidate for later measured Flash
  savings when the next graph mode needs it; do not merge now without
  pixel/regression tests and an ARM size comparison.
- No functions were removed solely on the basis of a host compilation or
  textual reference search. Target compiler/linker evidence is needed to
  identify emitted dead code and quantify a size saving.

## Stack review and remaining target work

The sweep/UI thread `waThread1` requests a 1024-byte stack in `main.c`;
its whole ChibiOS working area is not equivalent to usable stack. Linker
main/process stack reservations are 256/512 B. The Response renderer has
`labels[3][28]` and `analysis_labels[3][28]` (168 B of explicit local
character arrays); SD theme parsing also uses a local line buffer. The
full call chain, saved registers, interrupt/context usage and compiler
inlining cannot be inferred from these arrays or ELF section sizes.
The build already enables `-fstack-usage`. On the target build:

```sh
find build -name '*.su' -print0 | xargs -0 -r awk -F '\t' 'NF>=3 {print $2 "\t" $1 "\t" $3}' | sort -nr | head -40
```

Review `response_graph_draw`, `response_frame`, `response_scale_action`,
`mode_disk_write`, theme SD load/save, their callers and callees. `.su`
entries are individual frames, not a measured high-water mark. Hardware
stack watermark testing is still needed; the ARM toolchain was not available
for this audit. No stack size change was made.

## Host verification

Run `make -C tools/sim test`. The headless UI, RF/Touchstone, Response math,
cache, navigation, profiles, Bands parser, band controls/layout, keypad,
label formatting, theme schema/IO/menu/rendering, calibration Flash,
CSD/USB and BOT tests passed. The stale Band layout and keypad host stubs
were updated (Breeze paths only, no claim of native keypad hardware coverage).
The archive lacks `doc/bands.ini`; the test falls back to the versioned
fixture in `tests/fixtures/bands-v1.ini`, matching the compiled defaults.
If the real `doc/bands.ini` exists, it is tested instead. The archive also
lacks `tests/test_band_storage_host.py`; the runner reports this as SKIP,
not PASS. No SDL graphical or STM32 build was run here.

## Known limitations and hardware checks

- The developer confirmed all three graph combinations, Zoom, scale menu,
  BPF analysis and Memory Trace on H4. Physical LPF, HPF and BSF tests,
  stack high-water mark, SD power-loss behavior and full hardware theme
  coverage remain open. The initial frozen-measurement symptom recovered
  after reboot; its root cause is not established.
- Auto scale can show a very large SWR span for nearly total reflection.
  Default remains available for matching work. No change in this audit.
- The filter analyzer uses peak S21 minus 3 dB; BSF with unequal passbands
  can have a missing/ambiguous cutoff. No fabricated cutoff or F0 is shown.
- A valid stale SD profile can take priority over a newer Flash fallback.
  No profile/theme format migration or storage policy change here.
- Source `bands.c` has a 60m upper endpoint of 5356500 Hz, while the supplied
  handoff specification states 5365500 Hz. The fixture reflects the actual
  source; neither the compiled band table nor existing SD tables are changed.
  Resolve this discrepancy separately with the developer.
- Keep `mode_flash_scratch` in CCM as previously agreed. Future Antenna
  Analysis, Cable Tools and Components should reuse the shared workspace,
  plotting helpers and existing acquisition, within the remaining Flash.

## Release procedure (local repository)

Apply 0040 after 0039, build and test on H4. Inspect the diff and version in
About before committing. Tag `Breeze-v0.6.0` only after local verification;
this audit does not create a commit or tag in the developer's repository.
