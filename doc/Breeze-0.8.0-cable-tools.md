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

For this S11-only mode the same status header checks measured OPEN, SHORT,
LOAD and enabled correction (ED, ES, ER), calibration range and power.
THRU/ISOLATION are not required. Other modes keep their previous SOLT
status policy. Calibration is not modified by the renderer. Interpolated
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
12.48 m/66%/50-ohm OPEN and SHORT samples, OSL-only calibration (and the
unchanged other-mode policy), interpolation, discarded and partial sweeps,
invalidated range and calibration, unchanged-frame LCD writes, Details,
joystick, Save, Back and plot ownership. The headless test produces three
PPM previews in tools/sim/build. Host tests do not establish on-device RF
accuracy, ARM Flash/stack usage, LCD timing or behavior under concurrent PC
shell control. Hardware and ARM size checks remain required.
