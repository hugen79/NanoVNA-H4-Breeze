# Breeze changelog

## 0.8.0 development

- 0060a keeps confirmed LC calibration and button focus on interrupted SD reads. Idle scans reuse verified OSL checksums for up to nine retries.
- 0060 adds the S11 LC Meter, independent OSL, adapter correction, automatic frequency selection and SRF search. Plot Q remains disabled.
- 0059d: add three launcher icons, simplify Expert settings, remove .cmd loading, align Cable Analysis with TDR and add a single S21 LogMag graph.
- 0059c: place Save config first, group display controls in Screen and consolidate firmware actions in Firmware.
- 0059b: open screenshots via Files, unify Breeze menu spacing and arrows, display Show bands status and move Plot to the bottom right.
- 0059a: separate /Calibration, /CalibrationAdv and /Settings. No root fallback or migration. Screenshots, Touchstone and firmware dumps stay in the root.
- 0058k: replace the six 32x24 launcher bitmaps with antialiased 56x40
  theme-aware icons. Keep tile geometry, labels and focus behavior.
- 0058j: show C0 once as the first Load tile. Save places C0 and Save to SD CARD
  in the top row with Back at bottom left.
- 0058i: retain only C0 for Breeze and Profi. Move A/B profile pages,
  extend firmware to 234 KiB and reject old internal calibrations. Back up
  profiles.bin and export calibrations before flashing. CONFIG stays in place.
- 0058h: unify green CAL OK labels. Return one level after a successful
  Breeze calibration save to Flash or SD, keeping Save available for retry.
- 0058g: hide calibration status in Cable tools and during cable-file checks.
  Restore a selected compatible full calibration in Breeze when switching
  modes; distinguish power mismatch from CAL OFF. A fresh full SOLT saved
  to a shared slot enables correction for a compatible native sweep, and
  an empty slot starts with the calibrated sweep/power and default native
  traces. Preserve an occupied slot's native sweep settings; incompatible
  correction stays disabled. No changes to calibration formats/checksums.

- 0058f: replace PCHIP by local eight-tap windowed sinc (Lanczos-4) at
  TDR x2/x4, for both Live and Memory. Read-only lookup table; no new
  plot workspace. Preserve FFT sample dots, marker values, x1, themes
  and manual Distance range. Sinc can introduce intermediate overshoot;
  it does not increase physical resolution.

- 0058e: TDR x2/x4 display uses monotone PCHIP and trace-colored FFT sample
  dots for live and memory curves; x1 retains linear interpolation.
  M2 uses the themed automatic marker and strongest absolute FFT sample
  inside the configured distance range, ignoring the DC-distance bin only.
  No RF, FFT, calibration, range or storage format changes.

- 0058d: replace TDR diagnostic Plot with the continuous signed low-pass impulse
  graph, distance/round-trip delay marker, display-only x1/x2/x4 zoom, Memory
  Trace, BMP Save, touch and joystick controls. Separate TDR owner of the
  unchanged 8020-byte workspace; preserve published data on abort and mark
  stale results on errors. No RF, FFT, calibration, profile-format or Profi
  changes. Host validation; ARM build and physical measurements pending.

- 0057b: dual-range cable SOLT backend, ten raw sweeps with the native
  minimum calibration averaging, bounded 128-point blocks in measured[],
  shared native ideal SOLT equations, original .cal layout/checksum.
  Stage both TMP files and verify before replacing CAL, journal + backups
  for recovery at next cable access. Do not overwrite active calibration or
  C0/C1. Backend host tests; dedicated UI and target validation pending 0057c.

- 0057a: require the two SD cable calibrations for adaptive S11 length/VF,
  verify both full checksums before RF sampling, remove the Breeze fixed-grid
  fallback. Independent Cable Analysis CAL OK / CAL CA; Cable Loss CAL CA
  takes precedence over ordinary CAL states. No changes to native Profi
  estimator, calibration slots or file format. S21 Auto and ordinary loss
  in dB remain available with valid main calibration. Add living user guide
  notes; automatic two-range calibration and its separate menu are pending.

- 0056e: center the single-line Calibration caption in graphical mode setup;
  hide only CAL on the Measurements launcher, keep the battery indicator.
  Breeze SOLT skips Done in RAM in the shared menu; Back takes its place. Preserve
  native Profi SOLT controls, calibration callbacks and point restoration.

- 0056d: show the active SD calibration filename (or C0/C1, RAM) in the
  Calibration status tile, preserving point count and frequency lines.
  Runtime-only source name in CCM, cleared when coefficients are replaced;
  no file format or profile persistence changes.

- 0056c: replace Breeze Recall with Load calibration, fixed C0/C1 and
  four SD .cal files per page. Back / Prev / Next; show file name and exact
  calibration frequencies. Read only headers while listing; verify the
  original checksum before loading coefficients into their existing buffer.
  Preserve mode and global settings; native Profi browser remains unchanged.
  The 184-byte page cache lives in CCM. Older files with a stale checksum
  must be recreated; no migration or change to the .cal format.

- 0056b: put Enhanced Response in global Settings > Sweep (default OFF,
  CONFIG bit 22 enables it). Four equal tiles, Back at bottom left. Breeze
  calibration status opens existing Recall; remove separate Recall, Apply and
  Enhanced Response tiles, retain Save, Reset and Standard Load R. Native
  Profi keeps independent controls; no file/record size or Flash map change.

- 0056a: add a quarter-width Sweep Points tile on the left of Plot in the
  five graphical measurement setups. Cycle 51/101/201/301/401 in place;
  only the active mode's measurement points change. Calibration continues
  to use global Settings > Sweep. Cable Analysis has a separate layout
  without Frequency range; retain the existing adaptive search and fallback.

- 0056: move Sweep to Settings, remove the manual Reload bands tile. Global
  Breeze points for calibration, IF bandwidth and output power use the three
  reserved CONFIG bytes; only measurement points remain in mode profiles.
  Restore the mode point count on leaving SOLT, preserve native Profi settings
  and the existing minimum calibration averaging. Fix 9-bit bandwidth restore.
  No changes to calibration file formats, C0/C1 or the Flash map.

- 0055c: repeat adaptive Cable Analysis searches, update changed fields and
  dynamic footer without full-screen redraw, preserve Details/focus and handle
  cancelled searches. Cable Loss still determines length once per entry.

- 0055b: experimental adaptive S11 length/VF search, two existing-format
  SD calibrations (CABLOW.CAL and CABHIGH.CAL), overlapping frequency bands,
  original checksum verification and read-only coefficient block cache in
  the existing measured array. No changes to C0/C1, active calibration or
  Flash map. Cable Analysis snapshot reports point count and elapsed time;
  Cable Loss S11 Auto reuses the result and runs its ordinary loss sweep.
  S21 and legacy Quick fallback remain available. Target testing required.

- 0054l: reclaim 16 KiB Flash by reducing internal calibration slots from
  three to two. Relocate A/B and calibration slots, keep CONFIG fixed,
  reject old internal calibration checksum and profile version; no migration.
  SD .cal format, 401 points, SRAM and CCM unchanged.

## 0.7.0

- 0045: shared graph pixel, segment, background and marker primitives.
- 0046/0046a/0046b: independent Antenna Analysis profile; reuse Frequency
  Response setup geometry; cycle Graph and Analysis without submenus.
- 0047: R + X, SWR + X and impedance magnitude + impedance phase; independent
  axes; reuse the rectangular renderer and temporary Memory Trace.
- 0048: RES/MIN analysis, interpolated reactance zero crossings and minimum
  measured SWR; replace Zoom with live Analysis selector in Antenna Analysis.
- 0049: M1 details including equivalent series L/C and impedance phase.
- 0050–0050b: fullscreen Smith Chart, complex Memory Trace, five-second
  temporary controls, remove duplicate LogMag/VSWR views; cache changed
  information rows to avoid clearing and visible text flicker.
- 0050c–0050g: disabled themed Analysis tile, impedance-axis annotations,
  bottom range labels, dashed SWR=2 guide, clean BMP capture, larger
  Atkinson 17 information labels with fit fallback, 10 px edge alignment.
- 0051: release audit, About version 0.7.0 and documentation; no measurement,
  rendering, calibration, storage-format or Flash-layout changes.
  See [audit](doc/Breeze-0.7.0-audit.md) for the measured checkpoint and
  outstanding target validation.

## 0.6.0

- 0029–0030: replace band checkboxes with selected/unselected color tiles;
  preserve original names and use Atkinson 22 with long-label fallback.
- 0031–0034: central palette, SD `themes.ini`, theme preview and selection,
  changed-only Apply, file recovery, shared-render palette audit.
- 0035/0035a: independent Response workspace within the existing 8020-byte
  union; three owner families, phase interpolation and macro collision fix.
  Limit temporary Breeze Zoom to 1x/2x/4x.
- 0036: enable Frequency Response, real S21/S11 measurements, M1, BMP and
  two curves with independent axes.
- 0037: persistent shared left/right scale policies, hysteresis, clipping
  and tile redraw improvements.
- 0038: independent BPF/LPF/HPF/BSF analysis at peak minus 3 dB, cutoff
  interpolation, minimal result overlay, OFF.
- 0039: Memory Trace store/show/hide/clear, frequency-aligned comparison,
  no analysis or persistence of the stored trace.
- 0040: release version in Breeze About, documentation and repair of
  host test harnesses; no measurement, calibration, layout or storage
  algorithm changes. See [audit](doc/Breeze-0.6.0-audit.md).
- 0041: shared Band range Show bands toggle with independent per-mode
  persistence; use theme colors for automatic amateur-band overlays in
  Antenna SWR, Multi Band detail and Frequency Response, including Zoom.
  Reuse the former reserved profile byte without changing the format.
- 0042: expose Sweep points, IF bandwidth and Power via Breeze Calibration /
  Sweep; reuse native setters and existing per-mode profiles. Keep Back at
  lower left; omit Pause sweep; leave Profi unchanged.
- 0043: Breeze Sweep points offers presets only (51/101/201/301/401);
  keep native manual entry in Profi and reuse the existing preset table.

## 0.5.2 (development)

- Boot directly to Measurements; retain the six existing measurement groups.
- Settings opens the existing system settings; no global Calibration or Advanced tile.
- Profi restores native graph, sidebar menus, keypad and SD browser; Back replaces CONFIG.
- Save/Recall use three calibration slots C0-C2 and 401-point limit.
- Save the active Breeze profile before entering Profi; native changes do not replace it.
- USB disconnect returns to Measurements or the native graph according to the active UI.
- Temporarily disable the four unfinished Breeze measurement groups; retain
  their launcher tiles and profiles. Native functions remain available in Profi.
- Guard the native coordinate cache: only Profi may read or rebuild it.
  Leaving Profi invalidates Stored Trace; re-entry rebuilds the native cache.
- Overlay Antenna Tune and Multi Band SWR state on the existing 8,020-byte
  native cache in SRAM; both SWR states coexist during band detail. Clear the
  shared workspace on owner changes, preserve it for same-owner calls, and
  guard SWR cleanup in Profi. No separate SWR state allocation in CCM.
- Independent profiles for Antenna SWR, Multi Band SWR and Profi: range,
  points, bandwidth, power, correction options, smoothing, SWR scale/limit,
  pause, traces and markers. Keep system settings and C0-C2 slots shared.
- Profile format 3 with backward reading of versions 1/2, isolated per-mode
  RAM state and transactional microSD persistence. Restore calibration from
  the referenced saved slot only; unsaved coefficients are not carried
  between modes. No change to acquisition code.
- 0022: native boot state from original CONFIG/C0/RTC is authoritative for
  Profi. SD records cannot replace it; Profi does not trigger SD writes,
  and new v3 writes contain an empty reserved Profi record. RTC writes
  of measurement data occur only in Profi, including explicit capture on leaving it. CONFIG
  saves preserve native measurement options and sync only global RTC fields.
- Three calibration slots (new checksum tag; no migration); reserve two
  2 KiB profile pages and enforce a 202 KiB firmware partition. The pages
  are not used until the Flash profile storage patch.

- 0023: Breeze internal Save/Recall copy calibration only; preserve the
  native slot's sweep, traces, markers and options. Empty slots get native
  defaults. Native Save/Recall and the physical slot format are unchanged.
  Console Save/Recall follow the active UI; Breeze labels show calibration
  endpoints. No extra full properties buffer or static RAM allocation.

- 0024: replace SD profile storage and all legacy text profile readers with
  versioned internal Flash A/B records (1720 bytes per record). Explicit Save
  profiles only; mode transitions capture RAM state without erasing Flash.
  CRC-32, readback verification and previous-page fallback. No migration of
  modes.ini or native Profi settings. Independent calibration slots and CONFIG
  remain unchanged.

- 0025: separate confirmed resets for CONFIG, C0-C2, Breeze A/B profiles,
  and all internal settings. Factory reset also clears RTC measurement backup
  registers; SD and calendar stay untouched. Readback check and immediate
  restart avoid resaving stale RAM settings. Original console clearconfig
  retains its existing semantics.

- 0026: use the supplied 22-band defaults (14 quick entries). Version the
  bands.ini service file; create missing files and replace incompatible or
  malformed files, without migration. Keep existing files on read errors.
  Old SD profile decoders were removed in 0024; current Flash validation
  remains. No user measurement files are touched.

- 0027: persist changed Breeze profiles automatically on valid Band Apply
  or SWR Plot, before temporary scans. Remove the manual Mode profiles
  screen. Unchanged settings, navigation and SWR marker positions do not
  trigger Flash writes. A/B format and memory allocation remain unchanged.

- 0028: use a versioned binary profiles.bin on SD in preference to Flash A/B.
  Seed missing/incompatible/corrupt files from Flash or defaults, without
  migration. Changed Apply/Plot saves to SD or falls back to Flash on error;
  successful SD writes never mirror to Flash. Check SD readback, do not delete
  unreadable files, exclude access during USB MSC. Reset profiles and Factory
  reset also remove the SD profile file. Reuse existing SPI and CCM buffers.

## 0.5.1

- Multi Band SWR: independent cyclic sweeps of selected nominal bands,
  compact minima, five fixed quality segments, HIGH at SWR >= 5.0.
- Reuse the Antenna SWR setup, with detail view and return to the overview.
- Plot follows the active measurement mode, not the number of selected bands:
  Antenna SWR opens the aggregate graph; Multi Band SWR opens the overview.
- Separate scan highlight and selection, automatic scrolling until manual
  navigation, touch and lever controls, host simulation tests.

## 0.5.0

- Added Antenna SWR / Antenna Tune with native Atkinson Bold SWR digits,
  manual M1, automatic minimum M2, bandwidth and length guidance.
- Added temporary 1x/2x/4x/8x Zoom, automatic amateur-band overlays,
  partial graph updates and three-dash unavailable SWR indication.
- Added shared calibration/battery header (except standard NanoVNA plot
  and USB connected dialog).
- Persist SWR scale and limit in version 2 mode profiles; read version 1
  with default SWR settings.
- Added a separate host simulator with Band Manager, RF models, Touchstone
  input and pixel comparison of incremental/full Antenna Tune rendering.

## 0.4.2

- USB CDC / Mass Storage switching, SD read/write and synchronization.

## 0.4.1.8

- Persistent mode profiles, band manager, UI improvements and extended Flash.
