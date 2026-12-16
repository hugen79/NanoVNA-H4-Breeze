# Breeze 0.5.2 — independent measurement profiles (0028)

The 0.5.2 baseline below is historical. In 0.6.0, Frequency Response
also has an independent profile; graph, filter analysis and both axis
policies are persisted in the existing 1720-byte record. Axis Apply saves
only the policies, not temporary Zoom or Memory Trace. See the
[0.6.0 audit](Breeze-0.6.0-audit.md).

In 0.7.0 Antenna Analysis reuses the reserved R/X profile ID without changing
record size or version. Graph, axis policies and RES/MIN setting are independent
of other modes. In Smith setup Analysis is disabled, not reset. Changes to
Analysis on a rectangular plot are saved on Back when changed. M1, Memory Trace
and the Smith control timer are temporary. See the [0.7.0 audit](Breeze-0.7.0-audit.md).

Cable Analysis (0054a) stores its VF to 0.1 percentage point: the existing
`vf` byte holds whole percent and the otherwise-unused Cable `expansion`
field holds the fractional digit 0..9. For this mode band expansion is not
applicable. Native Profi VF and other profile fields remain unchanged; the
1720-byte layout and version remain unchanged. The Cable picker reads
`cables.ini` without writing it, stores only the numeric VF on Measure/Back,
and does not store the cable name. See [Cable Analysis](Breeze-0.8.0-cable-analysis.md).

## Use

- Measurements always opens on boot. A valid `profiles.bin` on microSD is
  authoritative; otherwise use the newest valid internal Flash profile record. Profi still starts from the
  original CONFIG, C0/Recall and RTC boot state, with a RAM snapshot when
  switching interfaces. It is never stored in the Breeze profile record.
- Antenna SWR and Multi Band SWR retain independent range, band mask, points,
  IF bandwidth, output power, sweep pause, traces, markers, corrections,
  smoothing, velocity factor, SWR scale/limit and calibration-slot references.
  The unfinished modes retain their independent RAM profiles but are disabled.
- Mode transitions, leaving setup/plot, and USB preparation capture the live
  parameters in RAM only. Temporary zoom and multi-band sweeps keep the
  existing base-range restore behavior. No periodic or per-sweep profile writes.
- Explicit **Apply** in Bands / range and **Plot** in SWR setup save the
  complete changed Breeze profile set automatically, before temporary sweeps.
  Invalid Apply, Cancel, Back, mode transitions, Zoom, marker movement and
  opening multi-band detail do not write profiles. Repeating Apply/Plot without
  changed settings does not write the selected store, even when switching between already
  saved modes or moving SWR markers. The last active mode is recorded when
  settings actually change. The separate Mode profiles menu is removed.
  A failed SD write falls back to Flash A/B; a failed Flash write reports an
  error and leaves the previous valid page available. If neither source is
  valid, startup uses defaults.
- MicroSD is optional. Old modes.ini, modes.bak and modes.new are no longer
  read or written, and are not migrated or deleted automatically. The band
  table is still loaded independently from the versioned bands.ini; see
  [Band Manager](H4-band-manager.md).
- C0-C1 are shared. Breeze Save/Recall update only calibration data; native
  Profi Save/Recall keep their original full-record behavior. Profiles refer
  to a slot and correction options, never coefficients. Save a newly measured
  calibration into C0-C1 before switching modes; unsaved coefficients cannot
  be retained across modes. Incompatible or missing calibration is not applied.
- Global Settings and the original CONFIG/RTC persistence remain unchanged.
  `Settings > Expert settings > Reset` offers four confirmed operations:
  Reset HW CONFIG (CONFIG only), Clear calibration (all C0-C1 records),
  Reset profiles (both Breeze A/B pages and `profiles.bin` on the mounted SD),
  Factory reset (all internal saved settings, five measurement backup registers
  and `profiles.bin`). Each restarts the device. The clock/calendar, bands.ini
  and all other SD files are untouched. A removed card cannot be reset; a card
  that does not respond to initialization cannot be distinguished from absence.
  Clearing C0-C1 also removes the native parameters saved in those records;
  retained Breeze profiles referencing empty slots cannot apply calibration.
  The original protected console `clearconfig 1234` retains its existing
  CONFIG + calibration erase behavior and manual restart requirement.

## SD priority and fallback

The SD file `profiles.bin` is exactly one record, identical in format to the
Flash record below. At startup, a valid SD record wins regardless of sequence.
Missing, incompatible or CRC-invalid files are replaced from the latest valid
Flash page, or a fresh default record if neither page is valid. An I/O error
is not proof of an invalid format: do not delete an unreadable file. No legacy
migration. Boot recovery may create a file even before Apply/Plot.

Apply/Plot reads and compares the selected SD record, writes changed settings,
closes it and verifies readback. A successful SD save does not touch Flash;
when no usable SD exists, save changed settings to Flash A/B instead. An SD
I/O error other than a nonresponding card is reported when falling back to
Flash. The SD file is a single FAT file, not a power-fail-atomic A/B pair.
An interrupted SD overwrite can invalidate it; the next boot falls back to
Flash. If an SD write fails but its old valid file survives, that file still
wins on the next boot with that card inserted. Flash is an independent
fallback, not a synchronized mirror. Removing or swapping cards does not
reload live profiles until reboot; an explicit Apply/Plot writes the current
RAM profiles to the available destination. USB Mass Storage excludes profile
access while the computer owns the card.

## Flash format and recovery

The two pages at 0x08036800 and 0x08037000 are 2048 bytes each. A record is
1720 bytes: six 32-bit header words (magic, version, record size, sequence,
band hash, last active mode), nine 188-byte Breeze profiles, and a final
CRC-32/ISO-HDLC word. It contains no Profi record. Each profile is a 68-byte
range and a 120-byte view. Version 2 rejects previous slot mappings and version-1 records; the existing
recovery path creates defaults without migration. Future incompatible layouts must bump the version;
there is no legacy decoding or migration. The reader validates version, size,
CRC and field ranges before installing anything. Changed band tables clear
stored selection masks while retaining the explicit sweep endpoints.

When saving to Flash, the first changed Apply/Plot writes A; subsequent changed saves alternate A/B,
choosing the page other than the latest valid record. Unchanged payloads need
not be rewritten. A sequence counter (with wrap-around comparison) identifies
the newest valid page. The existing Flash driver erases the destination page,
programs its record, including the CRC last, and the UI checks the entire
record on readback. The previous valid page is not erased by this operation.
A torn record normally fails CRC and the earlier page is used. This is not a
guarantee against arbitrary electrical faults or simultaneous damage to both
pages. No calibration or CONFIG page is programmed by Apply/Plot.

The existing CPU-only 1720-byte staging buffer in CCM remains unchanged.
SD I/O uses the front of the existing SPI buffer (DMA-accessible SRAM),
with a compile-time overlap check for FATFS/FIL at its end. No additional
static RAM or DMA buffers. The STM32 build and hardware tests are required to confirm final
memory use, programming reliability and power-failure behavior.

## Host tests

```
make -C tools/sim test
python3 tests/test_cal_flash_host.py
```

The profile codec tests cover CRC, incompatible versions, field validation,
sequence wrap, every truncated halfword write, changed band hashes and Profi
isolation. The UI adapter uses emulated Flash pages and mocked FatFs calls, tests changed-only
Apply/Plot saving, SD precedence, recovery, I/O fallback and MSC exclusion.
Automatic mode changes do not write either store.
