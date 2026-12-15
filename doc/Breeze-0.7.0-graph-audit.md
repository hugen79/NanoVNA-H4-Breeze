# Breeze 0.7.0 — shared graph primitives (0045)

Baseline: supplied Breeze 0.6.0 source archive plus patches 0042–0044.
This patch is a preparatory refactor; it does not add Antenna Analysis or
change the firmware version, profile format, flash map or native Profi UI.

## Audit and decisions

| Existing implementations | Decision |
| --- | --- |
| `tune_pixel` / `response_pixel` | Common tile clipping; keep small mode-specific wrappers. |
| `tune_segment` / `response_line` | Common Bresenham rasterizer with explicit one- or two-pixel thickness. |
| Background and band stripes in `tune_graph` / `response_graph_draw` | Common tile fill and frequency projection. Keep the existing visibility mask, label rules, tile sizes and grid order. |
| `tune_graph_marker` / `response_marker` | Common numeric marker plate/symbol raster, with existing theme contrast and orientation. Keep position selection and overlap handling in each mode. |
| `tune_graph_text` / `response_overlay_text` | Do not merge yet: opaque palette background vs per-pixel alpha blending; preserve font selection and rendering. |
| `response_cut_marker` / SWR numeric markers | Keep L/H/C glyph generation separate. |
| Scale, frequency mapping, dirty tile selection, memory trace, analysis | Keep mode-specific behavior. Revisit only when Antenna Analysis requirements are implemented. |

`breeze_graph.inc` is private to the H4 UI and the headless simulator. It
uses the existing DMA-capable SPI buffer, with no new persistent workspace.
The caller still owns buffer lifetime, DMA synchronization and LCD transfers.
The line primitive currently requires nondecreasing x, as did both old
implementations. A future Smith plot will need a separate or generalized
segment path for arbitrary x direction; it must not use this function with
reversed x coordinates.

## Verification

- Reconstructed the baseline by applying 0042, 0043 and 0044 in order.
- Compared baseline and refactored headless UI selftests using temporary
  instrumentation hashing the RGB565 samples and geometry of every `lcd_bulk`
  call. Both passed and produced the same 64-bit FNV-style rolling hash
  (`f74e9b43d394429c`). This is strong regression evidence for the exercised
  paths, not an exhaustive pixel proof or a hardware test. Instrumentation is
  not shipped in the firmware or the patch.
- Added persistent host tests for line thickness, vertical and degenerate
  segments, tile clipping, normal/reversed marker bitmaps and buffer guards.
- The existing UI selftest exercises SWR dirty redraws, band overlays,
  Multi Band SWR, three Response graphs, scaling, filter analysis, Memory
  Trace, zoom and themes.

## Memory checkpoint

Last target build (0.6.0, after 0043): BIN 180704 B, remaining firmware
Flash 26144 B, SRAM before Heap 39404 B, Heap region 1556 B,
CCM 6408 B used / 1784 B remaining. 0044 is documentation-only.
No new static SRAM/CCM objects or DMA buffers are introduced by 0045.
The instrumented x86-64 headless builds used for the comparison reported
`size` text 151537 -> 150593 B (-944 B), with unchanged data and bss.
This is not a prediction of ARM Flash savings; the final host-only tests
are not included in that size comparison. ARM GCC compilation, target
stack use and redraw timing must be checked before accepting the refactor.

Next step: compare `arm-none-eabi-size -A build/H4.elf`, BIN length and
`.su` stack frames with the 0.6.0 checkpoint, and test the actual H4 plots.
If target size or performance regresses, reconsider the affected helper
before building Antenna Analysis on top of it.
