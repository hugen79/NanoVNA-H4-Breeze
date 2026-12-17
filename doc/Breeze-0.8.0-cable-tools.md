# Cable Tools — 0052 setup checkpoint

Cable Tools is enabled in the Measurements launcher. Cable Analysis has its
own profile and a four-row 480x320 setup menu; TDR and Cable Loss are reserved
and display Coming later. The Measure cable button saves the setup and shows
Coming later until the measurement implementation is available.

- Geometry: y=37,107,177,247; all tiles are 65 px high. The first is 468 px wide;
  the others are 233 px wide at x=6 and x=241. Termination is on the left,
  Measure cable on the right, and Back at the bottom left.
- Existing Atkinson 22, 17 and 13 fonts are selected independently to fit each
  line. Dynamic values use the active theme's green role; connection hints use
  secondary text. The menu uses the existing tile cache and touch hit testing.
- The independent Cable profile starts at 100 kHz–100 MHz, 401 points, VF 66%,
  Cable length, OPEN, continuous sweep; known physical length starts unset.
  The existing reserved scale/limit bytes encode Measure and Termination (0/1).
  The storage layout, version, 1720-byte record and Flash map are unchanged.
- Start/Stop use the existing keypads with a strict non-CW range in Cable only.
  VF accepts 1–100%, known length must be positive and finite within the numeric
  input bound. Invalid entries leave the previous value unchanged.
- Back returns to Cable Tools and saves changed settings. Calibration and
  Sweep use existing menus. Setup does not invoke native cable analysis or
  native plotting; no new RF algorithm, DSP or FFT is introduced in 0052.

The host suite covers geometry/hit targets, per-line font sizes, selectors,
keypad routing, profile persistence/reload, and previous regression tests.
It does not emulate the full new Cable screen or validate hardware timing.
ARM binary size, stack usage, and on-device verification remain pending.

## 0053 — Cable Quick calculation checkpoint

`breeze_cable_analyze()` in `breeze_response.c` takes a completed, calibrated
frequency-domain S11 sweep and its actual reference impedance, range and
point count. The caller supplies the far-end termination and either VF (%)
or the known length (m). It does not modify samples or allocate arrays,
change sweep settings, use native markers, or change profile storage.
The 28-byte result is caller-owned; its validity bits, rather than zero
values, determine what the eventual display may show.

The legacy `prepare_s11_cable()` finds the first arbitrary Im(S11) zero and
has native marker/display side effects. Breeze uses the same quarter-wave
and eighth-wave principles and the existing rounded frequency mapping, but
validates the low-frequency start and expected zero-crossing direction.
For OPEN, Im(S11) initially falls below zero and crosses towards positive
values at the negative real axis; SHORT is normalized by negating S11.
The first eligible crossing is linearly interpolated. The result gives
f_quarter, electrical length c/(4*f_quarter), one-way delay 1/(4*f_quarter),
physical length or VF, and an estimate of Z0 from |X| at f_quarter/2.
The Z0 estimate is separate from the length result; a known length implying
VF outside (0,100] is flagged independently. No precision OPEN+SHORT pair
or loss measurement is included.

Acceptance heuristics pending hardware validation: starting frequency at
most f_quarter/4; start near the expected real axis with negative normalized
imaginary part; maximum frequency step at most f_quarter/8; magnitude of
S11 between 0.1 and 1.1 at every sample through the crossing; normalized real
part at the crossing at most -0.1. These intentionally reject some usable
measurements rather than silently choose a later resonance. They cannot
prove that a sampled crossing is the first physical resonance: aliasing,
multiple reflections, a nonideal termination and calibration errors may
still yield incorrect results. Reduce start/stop or increase points as
appropriate. Loss changes the quick Z0 estimate, especially for mismatched
lines. The caller must pass the reference impedance matching S11, not just
an arbitrary display normalization. Calibration/plane and sweep freshness
are caller responsibilities.

Host tests synthesize uniform transmission lines with independent complex
reflection transformation, OPEN and SHORT, 25/50/75-ohm characteristic
impedances, a 75-ohm reference, loss, length and VF, exact/interpolated
crossings, all five point presets, invalid data and invalid ranges. They
also check that the original samples are unchanged. No target measurement
accuracy or run-time stack claim is made. The pure calculation is deliberately
not called by the firmware UI until 0054, so Measure cable still displays
Coming later. With link garbage collection, a target build may omit the
unreferenced routine; actual Flash and stack cost must be measured after
integration. No new static SRAM, CCM or profile fields are introduced.

## 0054 — Completed-sweep result screen

Measure cable saves the setup and opens Cable Analysis. This patch adds a
separate Cable owner of the existing 8020-byte plot union (no additional
static sample arrays or profile bytes). It consumes only completed frequency
S11 sweeps; entry/range/input/calibration-state changes invalidate results.
If entry interrupts a sweep, its eventual completion is discarded as well.
The normal sweep enable setting is preserved, and a fresh sweep is requested
when required. The numeric result and Details share one compact snapshot;
opening Details does not read partially updated samples or restart the sweep.
The existing Atkinson Bold raster renderer and tile cache are reused, with
no new font tables. Only changed fields are repainted during acquisition.
Save uses the existing BMP capture. Plot is intentionally disabled until 0055.
Back returns to the preceding screen; joystick selection skips disabled Plot.

At the 0054 checkpoint this S11-only mode accepted OSL. From 0055
all Breeze modes require full SOLT including ISOLATION, enabled correction,
matching power and covered frequency range. Calibration is not modified by the renderer. Interpolated
calibration within its range is allowed; correction OFF/out-of-range or
power mismatch suppresses the computed result and shows a warning. A
nonzero configured electrical delay changes the reference plane, as in the
native sweep; calibrate at the cable input and avoid unintended correction.
The H4 build does not enable impedance renormalization, so the S11 reference
is 50 ohms. Quick Z0 is labelled as an estimate; physical length accuracy
also depends on the entered VF (or vice versa). Missing valid results display
`---`; the input VF or known length may still be displayed on the main screen.
The bold numeric field uses a dot and up to six glyphs; very short cable
lengths use mm. The graph, Memory and graphical Zoom remain for 0055.

The host regression suite exercises actual renderer code with synthetic
12.48 m/66%/50-ohm OPEN and SHORT samples, full calibration (from 0055),
interpolation, discarded and partial sweeps,
invalidated range and calibration, unchanged-frame LCD writes, Details,
joystick, Save, Back and plot ownership. The headless test produces three
PPM previews in tools/sim/build. Host tests do not establish on-device RF
accuracy, ARM Flash/stack usage, LCD timing or behavior under concurrent PC
shell control. Hardware and ARM size checks remain required.


## 0055 — Cable Loss

Cable Loss uses the unused Bode profile ID 2. Existing 1720-byte version-2
profile records, 218 KiB firmware partition and two calibration slots remain
unchanged. The active mode has independent sweep, method (S11/S21), length
mode (Not set/Manual/Auto), manual length and VF including tenths of a percent.
There is no migration or change to the original Profi measurement algorithms.
The 480x320 setup matches Cable Analysis; the four-row length menu cycles
Not set/Manual/Auto in one tile, enables only the relevant value tile, and
reuses the existing length/VF keypads and SD cable picker. Back exits to setup;
Plot captures the settings. All fonts, colors and geometry use existing roles.

S11 reflection requires an OPEN or SHORT far end; one-way loss is
-10 log10 |S11|. S21 transmission uses both ports; one-way insertion loss is
-20 log10 |S21|. Both assume the appropriate full calibration at the cable
reference plane. S11 estimates attenuation for well-matched cables; mismatch,
nonideal terminations and noise can distort it. Negative readings from
calibration overshoot are not silently clipped. Zero/nonfinite samples are
invalid and leave a gap in the graph. Use zero electrical delay and S21 offset
for an unmodified cable measurement.

Auto runs on the first completed usable sweep on plot entry, and reuses the
existing quarter-wave S11 estimator or streaming unwrapped phase regression
for S21. It does not require reconnecting the cable, allocating sample arrays,
or applying a second transform. S21 uses L = c * VF * group delay, without
factor 2. Adjacent phase rotations larger than 2.5 rad, weak samples or
strongly curved phase are rejected. The displayed Phase limit is the theoretical
unambiguous length c*VF/(2*max_frequency_step), not a verified cable length.
The estimator cannot detect all whole-turn aliases on a single uniform sweep;
use a sufficiently narrow span / more points before relying on an automatic
length. No auxiliary sweep is performed in this first implementation. If no
length is obtained, loss in dB remains available; normalized loss is hidden.
Re-enter Plot after changing the cable or VF. Manual length is accepted from
1 mm to 1e9 m; 0 means no entered length.

The shared rectangular renderer draws one curve with dB on the left and, if
length is available, proportional dB/100 m on the right, M1, estimated length,
auto vertical scale, Zoom, Save BMP and a single raw-dB Memory Trace. Zoom does
not recalculate length, and Back restores the original sweep. Memory lives only
within this plot session. No band overlays, new font tables, or new static
sample arrays. The response workspace remains within the 8020-byte union;
all static layout checks and the 1720-byte profile check remain in place.
Host tests exercise the loss formulas, phase fit at all point presets, invalid
samples, phase-wrap limit, UI, profile isolation, memory, zoom and calibration
rejection. Real RF accuracy, ARM size and hardware rendering time are not yet
verified. TDR and Components remain future work.

## 0055b — Experimental two-file adaptive S11

Prepare both files in the SD root using the NEW firmware's existing full
OPEN/SHORT/LOAD/ISOLN/THRU calibration and Save to SD Card:

| File | Calibration range | Points |
| --- | --- | ---: |
| CABLOW.CAL | 50 kHz–5 MHz | 401 |
| CABHIGH.CAL | 4–250 MHz | 401 |

Use the same generator Power as the Cable mode, a 50-ohm LOAD and the same
reference plane for both. The Save name keypad appends `.cal`; if Auto Name
is enabled, rename the generated files on the PC. Reset calibration before
collecting each new set. No C0/C1 save or recall is necessary for the adaptive
Cable Analysis experiment. Old SD files may have stale checksums: recreate
these two with 0055b. All ordinary `.cal` saves on H4 now refresh the original
rotate/add checksum; the legacy file layout and normal load path are unchanged.

If both files are absent (or SD cannot be mounted), the existing Quick
completed-sweep path is used. If one file is missing, a required file cannot
be read, or size, magic, original checksum, full correction, exact calibration
range, point count, 50-ohm load or generator power is wrong, the experimental
path fails closed (`SD CAL error`). A file is fully verified before its
coefficients are used, so the high file is checked only if needed. No writes
or deletes of the two files, no internal calibration slot writes, no migration,
no replacement of `current_props` or its calibration array. The existing
profile-save behaviour on entering a measurement remains unchanged.

Cable Analysis automatically uses this path when the files are installed.
Select Length with known VF (or VF with known length), connect an OPEN or
SHORT cable and press Measure cable. It repeats the adaptive search and updates
the report (including Details), SD CAL INT, number of attempted RF points and
elapsed milliseconds (includes SD operations, excludes screen drawing). UI
input is serviced between searches; cancellation preserves the last completed
report. Persistent SD errors are retried after 250 ms. Back stops acquisition. Search ignores the configured ordinary frequency range
and Sweep Points; those remain saved for Quick mode. No user-adjusted
frequency range or E-delay is applied to the separate SD search; the SD
calibration plane is the reference. Remove/rename both files to return to Quick.

The S11 search uses 50 kHz–250 MHz, frequency increment 6.25%, the first
clockwise half-turn, bounded phase jumps, nine-point linear refinement
under one calibration, a post-crossing check and an eighth-wave sample for
estimated Z0. The overlapping 4–5 MHz calibration ranges allow the entire
refinement bracket to stay within one file. Initial normalized phase limit
is 60 degrees (allows impedance mismatch at 120 m/50% VF), with a final
start-frequency <= quarter-wave/4 guard. Search is designed for 0.4–120 m
and VF 50–95%, not a guarantee of valid measurement throughout the range.
Nonuniform, mismatched and lossy lines, imperfect termination, phase noise,
wrong VF or calibration errors can still invalidate or bias the result.
Interpolation across a generator harmonic transition is rejected, not
extrapolated. An input event aborts acquisition at the next check; a long SD
operation may delay cancellation until it returns.

The two files stay on SD, never copied to C0/C1. On the sweep/UI thread the
existing `measured` array (6416 B) temporarily caches up to 256 points of the
three S11 error terms (6144 B). No second calibration array or new static
sample buffer. File data are checked in chunks, then coefficient blocks are
read only as needed. LCD/FatFs share SPI workspace; no LCD drawing while the
file is open. The single-point RF adapter uses the existing frequency setter,
ADC/DSP acquisition and native CH0 error-term correction, and does not change
the native sweep/calibration algorithms. On completion/abort the scratch is
cleared and the normal sweep cursor reset; normal live trace data are not
available in the adaptive report, and a fresh ordinary sweep is
requested on exit. Normal sweep enable state is unchanged.

Cable Loss S11 Auto also uses the search (if present) once before its own
regular sweep; normal full calibration for the actual loss-plot range is
still required. The result is used only for dB/100 m; a failed adaptive
search leaves the ordinary dB graph usable without normalized loss. S21 Auto,
Manual, Not set and all other modes keep their existing algorithms.

Host verification: actual C estimator and SD reader with mocked RF/FatFs,
360 lossless combinations and 720 lossy combinations, checksum and partial
read errors, boundary, cancellation, unchanged active properties, same
8020-byte shared union, same 6656-byte response workspace, cyclic Analysis UI and
fresh normal Loss sweep. On-device timing, stack headroom, accuracy and ARM
binary size still need measurement. Host RF-point counts and SD byte counts
are not hardware speed measurements.


## 0057a — Mandatory independent cable calibration pair

The 0055b Quick fallback described above is historical and is no longer
available in Breeze. Both CABLOW.CAL and CABHIGH.CAL are required for
Cable Analysis and for S11 Auto length in Cable Loss. The pair is checked
on entering cable setup/plot; the adaptive search validates both full files
before any RF sample, even for a long cable whose search stays within LOW.
The already verified file header is reused within one search; no additional
coefficient buffer. The native Profi cable algorithm is not changed.

Cable Analysis shows green CAL for a valid pair, inverse red CAL CA for
missing/unusable files. It does not depend on the ordinary calibration.
Cable Loss gives CAL CA priority when the pair is unusable, and otherwise
retains its ordinary CAL OFF/OK/INT/PWR status. Ordinary full calibration
is still required for the loss plot. Without the pair, S11 Auto length and
dB/100 m are unavailable, but total loss in dB can still be displayed.
S11 Manual/Not set and S21 modes keep their algorithms. Status in a running
Cable Loss plot is cached from entry/automatic length search, not read on
header redraw; reopen Plot after SD changes. The independent dual-range
SOLT procedure and menu are not implemented yet (0057b/c).

Full validation of HIGH on every adaptive search adds SD traffic compared
with the previous LOW-only fast path. Host checks confirm the two checksums
are verified before RF, but hardware cycle time remains to be measured.


## 0057b — Independent dual SOLT backend

- Native acquisition, ideal SOLT equations shared with the main calibration;
  never use `current_props._cal_data` as scratch. Restore the original grid,
  points, bandwidth and sample function after each raw standard sweep.
- Each standard is collected in LOW then HIGH into two full-size TMP files.
  The 128-point / five-complex-term block needs 5120 bytes of the existing
  6416-byte measured array. No second coefficient buffer. No open FatFs file
  or mount during a raw sweep. Session bookkeeping is six bytes (alignment
  may increase the section footprint).
- After all standards, finalize in-place, reject nonfinite/degenerate data,
  compute native rotate/add checksum, verify both TMP files and only then
  publish a journal (`CABPAIR.NEW` renamed to `CABPAIR.TXN`). Back up old CAL
  files, install both new files, verify both, delete journal, then backups.
  Recovery runs on the next cable calibration check or search and rolls back
  a pending transaction. A damaged journal fails closed; FAT corruption and
  media loss cannot be made atomic by this protocol.
- Backend only. 0057c must wire begin/collect/done/discard to the separate menu,
  manage input/USB/media interruption and refresh status; do not expose service
  files as ordinary selectable calibration files. Target tests still required.
