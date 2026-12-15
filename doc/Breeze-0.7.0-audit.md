# Breeze 0.7.0 — release audit (0051 / 0051a / 0051b)

Scope: supplied 0.6.0 source archive reconstructed by applying 0042–0050g in
order. Each patch was checked before application. 0051 updates the About
version and documentation only; the native console version remains 1.2.50.
No RF acquisition, DSP, ADC, DMA, calibration algorithms, Flash partition,
profile format or Profi UI changes in 0051.

## Final UI contract

- Measurements enables Frequency Response, Antenna SWR, Multi Band SWR and
  Antenna Analysis. Cable Tools and Components are future work.
- Antenna Analysis uses the existing Frequency Response setup table and
  geometry: Bands / range, Graph, Analysis, Plot, Back, Calibration.
- Graph cycles R + X, SWR + X, |Z| + impedance phase, Smith. Analysis cycles
  OFF, Resonance, Min SWR, RES + MIN, without a submenu. In Smith the tile
  remains visible in theme secondary text, is not selectable, and preserves
  the saved Analysis choice.
- The three rectangular views reuse the Response renderer and axis policies.
  Analysis replaces Zoom on these antenna plots; other modes keep Zoom.
  RES selects the lowest-SWR valid reactance zero crossing, using interpolation;
  MIN selects the lowest valid measured SWR. Neither depends on M1 or Memory.
  These are measurements at the calibration plane, not proof of radiation
  efficiency or resonance at the far end of an uncorrected feedline.
- M1 details show SWR, return loss, R, X, |Z|, impedance phase, equivalent
  series L/C and reactance type. Details are opened by touch on the M1 block.
- Smith is centered at LCD (240,175), radius 139 px. Uniform background;
  fixed 1 px dashed SWR=2 guide at radius 46 px, mixed limit/grid theme color.
  No RES/MIN markers, no extra LogMag/VSWR views, no vertical scales or band
  shading in Smith. M1 and complex S11 Memory Trace remain available.
- Smith controls Back / Save / Memory appear after a lower-half touch and
  hide after 5 s; an existing sweep/UI thread handles redraw after timer wake.
  Save hides controls and restores range labels before normal LCD capture.
  Cached text rows prevent an erase/repaint sequence on unchanged sweeps.
- Smith information labels use Atkinson 17 with compact fallback for long
  side values; Start and Stop at x=10 and right edge=LCD_WIDTH-10 respectively.
- Profiles: 1720-byte record, unchanged format and shared C0–C2 slots;
  separate Antenna Analysis settings, no new profile migration. Memory Trace
  remains temporary, not saved to SD or Flash. Existing palette roles reused.

## Measured target memory history

User-reported ARM build results, not estimates. Final reported target
checkpoint: 0051a. No individual sizes are available for 0050d–0050g.

| Patch | H4.bin (B) | Firmware reserve (B) | Delta vs previous (B) |
| --- | ---: | ---: | ---: |
| 0044 (0.6.0) | 180704 | 26144 | — |
| 0045 | 180540 | 26308 | -164 |
| 0048 | 182996 | 23852 | +2456 |
| 0050a | 189804 | 17044 | +6808 |
| 0050b | 188084 | 18764 | -1720 |
| 0050c | 188224 | 18624 | +140 |
| 0051a (0.7.0) | 188476 | 18372 | +252 |

Final reported 0051a sections: .text 129264 B, .rodata 58440 B, .data 228 B,
.bss 38404 B, .mstack 256 B, .pstack 512 B, .ram4_init 120 B, .ram4 6308 B,
.heap 1556 B. Firmware limit 206848 B (202 KiB). SRAM before Heap 39404 B
(includes 4 B alignment); the Heap is a reservation, not measured runtime
free memory. CCM 6428/8192 B, reserve 1764 B. Net firmware increase vs 0.6.0
7772 B (7.59 KiB) at 0051a, within the 5–8 KiB target budget. Shared union
8020 B; host workspace 6648 B, internal reserve 1372 B (not extra system
SRAM). The user supplied the ARM build sizes and compiler stack-usage report;
0051b only records these results and does not change compiled sources.

## Compiler stack-usage checkpoint

| Function | 0.6.0 frame (B) | 0.7.0 frame (B) |
| --- | ---: | ---: |
| cmd_dump | 408 | 408 |
| response_graph_draw | 320 | 384 |
| tune_update | 368 | 384 |
| mode_apply | 280 | 288 |
| menu_draw | 264 | 272 |
| response_s11_draw | — | 216 |
| ui_tune_frame | 104 | 160 |
| Thread1 | 112 | 112 |

The reported maximum individual static frame is 408 B. These are compiler
`.su` values, not cumulative call-chain or runtime stack high-water values.
Thread1 has a 1024-byte configured stack; runtime margin is unverified.
No claim of stack overflow safety is made from the frame sizes alone.

## Source audit / decisions

- `frequency_response.inc` shares the rectangular renderer for Frequency
  Response and Antenna Analysis. Smith has its own complex-coordinate
  rendering, timer and label cache; the removed S11 rectangular renderer
  and view selector are absent. `--s11-view smith` remains a simulator-only
  compatibility alias.
- Shared primitives in `breeze_graph.inc` reuse the existing SPI buffer.
  `response_smith_grid` and native `smith_grid` still have similar integer
  geometry but differ in radius and boundary treatment. Do not merge during
  release freeze: changing the native renderer would risk Profi regressions.
- Keep separate opaque/alpha text paths and mode-specific scale / redraw
  policies. Future Cable Tools / Components may reuse common primitives
  and the plot union, without adding an independent full framebuffer.
- Do not silently change the 60m preset (5.3515–5.3565 MHz in code and
  doc/bands.ini). A prior specification listed a different stop frequency.
- Existing USB MSC documentation warns that the prototype VID/PID is for
  private testing only; an authorized identity is needed before distribution.

## Validation and release checklist

The complete `make -C tools/sim -j2 test` suite ran to completion with exit
code 0 after the About version update. Band storage ran (not skipped); UI,
Smith capture/redraw, profile isolation, calibration storage, themes,
USB and BOT regression tests passed. Host tests are not RF metrology,
LCD/SPI timing or stack high-water tests.
User reports that the flicker disappeared after 0050b, that 0050e clean capture
works, and subsequently that the reported wide-range Smith issue no longer
occurs. No root cause was established; repeat a 10 MHz–1.2 GHz sweep on H4
before release, with several completed scans. The user reports the remaining
stage can be concluded. Final ARM size and individual stack frames are now
reported above. Runtime stack high-water and full hardware coverage remain
unverified.

Run from the target source tree:

```sh
make -C tools/sim test
make TARGET=F303 -j$(nproc)
arm-none-eabi-size build/H4.elf
arm-none-eabi-size -A build/H4.elf
stat -c '%s bytes' build/H4.bin
find build -name '*.su' -print0 | xargs -0 -r awk -F '\t' 'NF>=3 {print $2 "\t" $1 "\t" $3}' | sort -nr | head -40
```

`.su` values are individual frames, not maximum nested stack use. Confirm
all four antenna graphs, M1, memory, theme, profile isolation, Smith timer,
clean SD screenshot and native Profi on hardware. Commit only intended source,
doc and test files; tag the verified revision `Breeze-v0.7.0` on breeze-dev.
This audit does not create a commit/tag/push in the user's repository.
