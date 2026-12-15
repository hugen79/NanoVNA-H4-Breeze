# Breeze 0.7.0 — Antenna Analysis development history

Entries below describe the state at each patch, not the current UI.
For the final behavior and validation status see the [0.7.0 audit](Breeze-0.7.0-audit.md).

## Target checkpoint after 0045

Measured on the user's STM32 build: H4.bin 180540 B, .text 121964 B,
.rodata 57804 B, .data 228 B, .bss 38404 B, SRAM before Heap 39404 B,
Heap region 1556 B, CCM 6408 B used / 1784 B remaining. Firmware Flash
budget is 206848 B; 26308 B remains. 0045 saved 164 B of target Flash
relative to 0.6.0 with unchanged SRAM/CCM. Physical redraw speed is not
measured. This is the baseline, not a measured 0046 target size.

## Setup and persistence

- One independent Antenna Analysis mode reuses the previously disabled R/X
  profile ID 4. Bode and Smith legacy IDs remain reserved; all numeric mode
  IDs, profile version, record size (1720 B), SD/Flash storage and calibration
  layout are unchanged. No migration or extra profile is needed.
- Measurements -> Antenna analysis opens the **same menu table and geometry**
  as Frequency Response: full-width Bands / range and Plot, Graph and Analysis
  in the second row, Back and Calibration in the bottom row. Until 0047 the
  full-width Plot position is labelled Apply and saves the profile without
  opening an unfinished plot. Frequency Response retains its working Plot.
- Analysis cycles directly on the shared setup button: OFF -> Resonance ->
  Min SWR -> RES + MIN -> OFF, like Graph. No submenu or separate selected
  tile colors; the current value is displayed on the button.
  The existing Antenna Analysis view.measure byte stores the choice for all
  four graph types; it is independent of the Response filter selector and
  native Profi measurement settings. New profiles default to RES + MIN;
  an existing valid profile with OFF keeps OFF. The native measure remains
  MEASURE_NONE. Analysis labels and persistence are implemented in 0046a; 0046b replaces
  the selector with a direct cycle;
  numeric RES/MIN computation and marker rendering remain scheduled for 0048.
- Graph cycles R + X, SWR + X, |Z| + Phase, Smith chart. Existing trace
  descriptors select S11 only, with TRC_ZPHASE (impedance phase, not S11
  reflection phase). Smith selects only the first trace; the other two traces
  are always disabled. Smith rendering itself is scheduled for 0050.
- Defaults: R + X, 20m preset where present, 10% expansion, native default
  point count, IF bandwidth 1000 Hz, automatic power, Show bands enabled.
  Calibration references, Sweep Settings and profile storage use the existing
  mechanisms. Existing calibration coefficients are not duplicated; C0-C2
  remain shared physical slots. Native analysis and time-domain mode are off.
- The two existing scale-policy bytes are reserved for future independent
  left/right axes (0..3), as in Response. The store comparator ignores
  temporary marker coordinates for this dedicated mode too.
- Added a distinct plot cache owner, with the same clear-on-owner-change
  and native read/write guards. No new workspace member or buffer is needed
  yet. The future dedicated graph must acquire this owner before accessing
  its workspace and release it on exit; 0046 only displays configuration
  menus, so it does not acquire the new owner at runtime. The shared union
  remains 8020 B; layout of the new workspace is deferred to 0047.
- No changes to acquisition, DSP, ADC, DMA, calibration algorithms or Profi
  menus. No additional mutable static state. New code and constants consume
  Flash; actual target size requires ARM GCC compilation.

## Verification

Reconstructed the source archive with patches 0042–0045. The existing full
host test suite passes; extended tests exercise the real graph-cycle and Apply
callbacks, mode routing, 2x3 hit geometry, saved profiles and SD reload,
Response/Profi independence, and plot cache owner canaries. These are host
checks, not a target build or physical touch/joystick test. The SDL simulator
still exposes the existing completed measurement modes; no Antenna Analysis
plot is implemented in this patch.

Next: 0047 implements the three rectangular S11 graphs with the shared graph
primitives and buffer owner. RES/MIN, detailed impedance and Smith are
subsequent patches. Do not select or claim a rendered Smith plot yet.

## 0046a / 0046b — shared setup and Analysis policy

Use the existing profile and menu machinery, with no extra mutable static
storage or profile format changes. Future analysis operates on the same
completed S11 sweep independent of display graph; RES is a valid zero
crossing of reactance, selecting the candidate with the lowest SWR. MIN is
the minimum SWR in the current measured range. No extrapolation across
invalid data. Analysis never depends on Memory Trace or M1. The reference
plane is the calibration plane. Render RES on X or impedance phase, MIN on
SWR or the corresponding R/|Z| curve, and both at their S11 coordinates on
Smith. Missing results must be shown as --- rather than invented. Actual
algorithms and graph output are not part of this setup patch.

## 0047 — rectangular antenna plots

- The three rectangular S11 graphs share the existing Frequency Response renderer,
  4900 B workspace, axis policy engine, M1, Memory Trace, zoom, screenshot,
  band shading and tile rasterizer. Antenna acquires its own plot owner.
- R/X and impedance magnitude/phase use native trace value callbacks.
  Default axes: R and |Z| 0..300 ohm, X -150..150 ohm, SWR 1..5,
  impedance phase -180..180 deg. All four scale policies remain available.
  Policies persist in Antenna Analysis only, never the temporary zoom range.
- Memory Trace uses the same graph/channel and its saved frequency grid;
  phase seam handling is shared. Leaving the graph releases the workspace.
- Smith remains Apply-only pending 0050; RES/MIN settings persist but do
  not yet calculate or draw results (0048). No filter analysis runs in Antenna.
- No new writable static storage or profile layout changes. The target
  firmware Flash delta and redraw speed must be measured on the H4.
- Host simulation uses mathematical equivalents of native value callbacks,
  not the target's approximations. Native R returns the absolute resistance;
  this patch intentionally preserves that convention.
- Simulate via `tools/sim/breeze_sim --antenna-analysis rx` (or `swr-x`,
  `z-phase`), optionally with `--touchstone antenna.s1p`. The headless binary
  also accepts the new option together with `--screenshot FILE.ppm`.

## 0048 — live RES / MIN and Analysis button

- In Antenna Analysis only, replace Zoom with a two-line Analysis button
  (current choice underneath). Direct cycle OFF / Resonance / Min SWR /
  RES + MIN. The setup menu uses the same profile field; no extra menu.
  The graph redraws from the cached completed sweep without changing its
  frequency range, M1, Memory Trace or scale. Frequency Response and SWR
  modes retain Zoom. Persist a changed selection once on graph Back;
  intermediate clicks do not write SD/Flash. The next Plot also saves it.
- Calculate both results from each completed S11 sweep, regardless of the
  displayed graph or current Analysis visibility, so toggling is instant.
  Reject non-finite, singular and non-passive samples (|Gamma| >= 1).
  RES uses adjacent valid samples with a sign change in X (or exact zero
  adjacent to nonzero X); interpolate X and R linearly and choose the
  crossing with the lowest SWR. A flat X=0 run alone has no unique crossing.
  MIN selects the lowest measured |Gamma|; no sub-point interpolation.
  Ties prefer the lower frequency. Results refer to the calibration plane.
- Mark RES with R on the right X/impedance-phase curve at zero, and MIN
  with M on the first curve at the minimum-SWR sample. Use marker_auto
  from the theme, existing marker plates and the left overlay; show ---
  for unavailable results. Numeric R/X values are in ohms (SI prefixes).
  As with other markers, an off-scale point is not drawn. M1 and memory
  are independent. Smith rendering and marker placement remain for 0050.
- Cache only two result records within the existing shared union. No new
  static buffer or profile format changes; target Flash and actual stack
  high-water mark still require physical-device checks.


## 0049 — M1 detailed antenna measurements

- Target checkpoint after 0048 (user build): H4.bin 182996 B, .text
  124184 B, .rodata 58040 B, .data 228 B, .bss 38404 B, Heap region
  1556 B, CCM 6408 B. Firmware Flash reserve 23852 B of the 206848 B
  limit. The actual 0049 Flash delta is not measured yet.
- Tap the lower-right M1 information block (marked with >) in any of
  the three rectangular Antenna Analysis graphs. Keep Back / Analysis /
  Save / Memory and the existing plot geometry. Back at lower left or
  a joystick click closes details and restores the graph; M1 is fixed
  while details are open. Frequency Response does not open this screen.
- Display frequency, port reference impedance, SWR, positive return
  loss, R, signed X, |Z|, impedance phase, equivalent series L/C and
  reactive type. R/X/SWR reuse the passive S11 conversion from 0048;
  return loss and impedance phase use native trace value callbacks.
  Equivalent L/C describes the measured one-port impedance at M1, not
  the physical antenna components. Exact match has SWR=1 and infinite
  return loss; zero X has no equivalent reactive component. For invalid,
  singular or |Gamma| >= 1 samples display --- and Invalid S11 rather
  than misleading finite values.
- Wait for a completed sweep (request one if continuous sweep is off).
  Never calculate directly from the possibly partially overwritten
  measured array on touch. Update the detail values only in the normal
  completed-sweep dispatch. No new sample array, persistent setting,
  SD/Flash write or additional writable static storage. No modification
  to acquisition or calibration. Workspace remains 4940 B / union 8020 B
  in the host build. Runtime target stack and Flash require verification.
- Headless preview: `tools/sim/build/breeze_headless --antenna-analysis rx
  --antenna-details --screenshot details.ppm` (one shell command).
- Smith Chart detail entry remains for 0050.

## 0050 — Smith Chart

- Graph's fourth selection now opens Plot instead of Apply. The dedicated
  Antenna Analysis owner and Frequency Response tile renderer are reused;
  the classic Profi plot is unchanged. The Smith impedance grid is drawn
  in normalized reflection-coefficient coordinates, centered at Z0, with
  positive reactance above and negative below the real axis. The circular
  plot is on the left, while the existing analysis and M1 data are on the
  right so the text does not cover the trace. Keep the four existing buttons.
- Cache both real and imaginary S11 from completed sweeps in the existing
  live arrays. Draw finite samples with |Gamma| <= 1; skip invalid points
  without joining across gaps. The passive impedance analysis/details still
  reject |Gamma| >= 1. M1 touch chooses the nearest valid plotted sample;
  lever moves by sweep index. M1 panel opens the existing details screen.
- Use the common RES/MIN calculation, mapping RES from interpolated R at
  X=0 and MIN from its measured S11. When close, draw MIN below RES.
  M1 can still coincide with an automatic marker; numerical results remain
  visible. No new analysis algorithm or persistent field.
- Memory has one Store tile and preserves both S11 components. Visibility,
  Clear and Back follow existing behavior. Saved Smith curves display only
  for the same frequency endpoints; no frequency-axis interpolation or
  rectangular trace conversion. Memory is temporary. Band shading and
  independent vertical scale controls apply only to rectangular graphs,
  not the normalized Smith plane. Other graph types retain their settings.
- Shared workspace grows from 4940 to 6544 B (+1604 B for the imaginary
  memory trace), leaving 1476 B inside the unchanged 8020 B union. No
  additional writable static storage or profile-format change. Actual ARM
  Flash consumption, stack high-water mark and redraw speed are unmeasured.
- Host preview: `tools/sim/build/breeze_headless --antenna-analysis smith
  --screenshot smith.ppm` (one shell command). Use `--antenna-details` for
  the details screen. Host tests exercise coordinate orientation, finite
  sample guards, reverse-X raster, touch selection, complex memory, RES/MIN,
  details and the existing rectangular modes.

## 0050a — Full-size S11 views (supersedes the 0050 Smith layout)

- The fourth Antenna Analysis graph is an S11 presentation group. Keep the
  completed complex S11 samples and cycle LogMag -> Smith -> VSWR -> LogMag
  using Graph on the plot. The setup tile changes from Analysis to S11 view
  for this group only. Other graph combinations retain Analysis and RES/MIN.
- Smith is centered at (240,175), radius 139 px: the grid spans y=36..314,
  i.e. 5 px below the 31-px header and a 5-px lower margin. No separate plot
  background, band fill or analysis overlay. Small M1 and range labels in
  the side margins leave the circular grid unobstructed. Rectangular views
  use a single S11 curve with fixed display ranges -60..0 dB and VSWR 1..5;
  M1 reports the actual value even outside these display ranges. Values at
  an ideal match/total reflection use explicit -Inf/Inf labels. VSWR uses
  (1+|S11|)^2/(1-|S11|^2), not the legacy near-unity cutoff. Invalid VSWR
  samples above unity are not connected across gaps.
- Back, Graph, Save, Memory appear on a lower-half touch. The first touch
  in the previously hidden button strip cannot activate a button or move M1.
  Other graph touches retain marker selection. A subsequent lower-half touch
  refreshes the 5-second timeout. The UI one-shot virtual timer requests
  normal UI dispatch at the next measured point via OP_UI_TIMER; no ISR LCD
  operation. The sweep can resume at its existing index. The actual delay
  includes the remaining measurement of one point and UI dispatch latency.
  Draw only above the panel while it is visible; on expiration restore the
  full geometry. Cancel the timer when leaving the plot or opening details
  or Memory. No continuous polling in the measurement kernel.
- M1 and the single complex Memory Trace remain valid across all three
  views. No new acquisition, no RES/MIN calculation in this group. Memory
  still requires matching sweep endpoints. The existing details screen
  opens by tapping M1 text (top right on rectangular views, right margin on
  Smith). No vertical-scale menus or band shading in this S11 group.
- The presentation preference is kept in the fourth disabled antenna trace's
  existing smith-format byte (0 Smith, 1 LogMag, 2 VSWR). Save the changed
  byte on Back; no format migration or profile growth; the preference is
  independent from the RES/MIN setting and other modes.
- Host response workspace: 6552 B, union: 8020 B; internal reserve: 1468 B.
  The only new writable static object is the CPU-only ChibiOS virtual timer
  in CCM (five 32-bit fields, nominally 20 B on STM32; verify the map).
  Actual Flash, stack usage, redraw speed and timer latency on H4 remain
  to be measured. No acquisition/DSP/ADC/DMA/calibration changes.
- Preview with `--s11-view smith|logmag|vswr`; add `--s11-controls` to show
  the temporary button strip. Host regression tests verify geometry, raw
  S11/VSWR conversion, marker and complex memory stability across cycling,
  timer wake and expiry, rollover, refresh, cancellation, panel pixel
  preservation during scans, profile reload and independent Profi settings.

## 0050b — Smith-only view and flicker-free label updates (supersedes 0050a views)

- Remove the duplicate S11 LogMag / VSWR rectangular renderer and view
  selector. Existing LogMag / SWR graphs in other Breeze modes and Profi
  remain unchanged. The fourth Antenna Analysis graph always opens Smith;
  the Analysis tile is empty and not selectable in its setup. Ignore the
  previous disabled-trace presentation byte; no migration or profile growth.
- Keep the 139 px radius, center, uniform background, M1, detailed screen,
  complex Memory Trace and five-second control timeout. Three equally wide
  buttons (Back, Save, Memory) replace the former four-button strip.
- Previously every completed sweep blanked both side margins, then painted
  all text one glyph at a time. Now paint static labels only after full
  screen entry; cache the three formatted M1 rows and MEM state inside the
  existing shared workspace. Compose each changed row with its background in
  the SPI buffer and send it as a single LCD transfer. Do not clear the
  margins during a sweep. Restore only the covered bottom rows on timeout.
- Host regression instrumentation checks zero side-margin writes on identical
  scans, exactly two composed R/X row transfers when those values change,
  no separate clearing or range-label repaint, and pixel-identical recovery
  after values revert and after timeout. Actual LCD flicker/redraw speed
  and Flash usage still require hardware verification. No change to the
  acquisition kernel, native Profi, storage format or overall union size.
- Preview with `--antenna-analysis smith` (or `--s11-view smith`); add
  `--s11-controls` for the temporary control strip.

## 0050c — Smith setup and impedance-axis labels

- Keep the Analysis tile visible but inactive for Smith, with the current
  theme's secondary text, ordinary button fill and border. Touch and lever
  navigation still skip it; the saved RES/MIN selection remains unchanged.
- Move exact Start/Stop frequency labels to the bottom left/right, using
  the same frequency formatter, horizontal alignment and secondary color
  as Frequency Response. Restore them after the temporary controls hide.
- Mark the left/right ends of the real impedance axis with `0 Ohm` and
  the existing infinity glyph, in `graph_grid` color. Keep the chart radius
  and center unchanged. Static side labels remain cached; overlapping
  parts of the frequency labels are composed in the graph tiles.
- No new static SRAM/CCM, profile fields or measurement changes.

## 0050d — Smith SWR=2 reference circle

- Add a fixed, dashed one-pixel SWR=2 guide centered at the Smith origin.
  Its radius is the nearest integer to 139/3 = 46.33 pixels. No fill or
  label, no menu setting. Use the existing `limit_line` theme role mixed
  with `graph_grid` (8/15 limit, 7/15 grid) to keep it understated.
- Compose the guide with the grid into existing LCD tiles before the
  live trace, Memory Trace and M1. No separate LCD transfer, background
  clearing, persistent state or new memory allocation. Other modes and
  Profi are unchanged. Host tests check geometry, gaps, theme updates
  and existing stable redraw behavior; actual H4 speed/Flash need a build.

## 0050e — Clean Smith screenshot

- On Smith Save, cancel the controls timer and restore the covered chart
  tiles and Start/Stop labels through the existing hide/redraw path before
  the normal LCD GRAM-to-BMP capture. The existing capture routine waits
  for the LCD transfer; the panel remains hidden on success or failure.
- No new firmware buffers, persistent fields or changes to the common BMP
  writer, measurement core, other Breeze modes or Profi. Host regression
  compares the saved PPM pixel-for-pixel against the unoccluded chart and
  checks timer cancellation, marker/memory state and the next Back tap.
  Physical H4 BMP capture and Flash size still require verification.

## 0050f — Larger Smith information labels

- Increase the four information blocks (S11/Z0/MEM, M1, Start and Stop)
  from Atkinson 13 to 17. Keep the header, impedance-axis annotations,
  chart center/radius, theme roles and temporary button strip unchanged.
- Use 100-pixel side margins outside the 279-pixel chart. Use Atkinson 13
  only when a long value does not fit in the larger font (for example a
  four-digit MHz marker frequency). Compose both sizes in the same full
  18-pixel row to avoid residue or a separate erase pass. The bottom labels
  use the same larger font in both the margin and central chart tiles.
- Preserve cached redraw, M1 details touch access and clean screenshots.
  No extra static buffers or profile fields. Host tests check the font fit,
  fallback/redraw, unchanged sweep traffic and clean screenshot; H4 build
  and visual verification remain pending.

## 0050g — Smith frequency edge alignment

- Align Start at x=10 and Stop at LCD_WIDTH-10 (right-aligned using
  the actual Atkinson 17 text width), including both margin and chart tiles.
- Preserve the vertical position, font, chart geometry, temporary controls,
  cached redraw and clean screenshot path. No new state or buffers.
