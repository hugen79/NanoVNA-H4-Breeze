# Breeze 0.8.0 development — one internal calibration slot (H4/F303)

The 256 KiB physical Flash is divided into 234 KiB firmware, 4 KiB of
Breeze profiles (A/B), one 16 KiB calibration slot and a 2 KiB CONFIG page.
Addresses are end-exclusive.

| Region | Start | End | Size |
|---|---|---|---:|
| Firmware | 0x08000000 | 0x0803A800 | 234 KiB |
| Profiles A | 0x0803A800 | 0x0803B000 | 2 KiB |
| Profiles B | 0x0803B000 | 0x0803B800 | 2 KiB |
| C0 | 0x0803B800 | 0x0803F800 | 16 KiB |
| CONFIG | 0x0803F800 | 0x08040000 | 2 KiB |

0058i moves A/B into the former C0 region. C0 occupies the former C1
address. The internal checksum tag rejects old calibrations without migration.
Back up calibrations before upgrading. Recalibrate or load a compatible SD
file and save it to C0. CONFIG and SD calibration formats are unchanged.
Profiles referencing C1 fail validation. Back up profiles.bin before updating.
The original console clearconfig still erases only calibration slots and CONFIG. The linker
protects the profile and calibration areas; compile-time checks guard the
slot sizes and addresses. Save/Recall and console checks use SAVEAREA_MAX.

Do not run older firmware storage routines over the expanded firmware area.
Install a complete older image before downgrading, then recalibrate. Never
mass erase merely to migrate calibration layouts.

Host verification: `python3 tests/test_cal_flash_host.py` tests the real
storage functions with simulated Flash writes and checks the real linker
MEMORY declaration and overflow with GNU ld. ARM build and physical device
validation remain necessary.

0023: internal Save/Recall are mode-dependent. Profi retains the original full
properties record operations. Breeze saves the new coefficients and calibration
metadata into a slot while preserving its existing native non-calibration
header byte for byte; empty slots receive the real native defaults. The native
ER option is retained; APPLY is not enabled for an incompatible replacement
calibration. Breeze Recall preserves its active measurement header and enables
correction only when the stored data are usable and range/power match. Slot
labels in Breeze show calibration endpoints, not the native sweep endpoints.
The save path uses a 208-byte header backup on the stack, restores it after
programming, and checks the written checksum. It does not allocate another
16 KiB record. The original slot erase/program sequence is not power-fail
atomic; interrupting a save can invalidate that slot. Console save/recall
follow the active UI. SD .cal import/export remains the original full-record
format and behavior; this patch only changes internal slots.

0024/0027: changed Apply/Plot alternates the two 2 KiB profile pages; each
record is 1720 bytes with a version, size, sequence and CRC-32. The prior
valid page remains untouched until a later save. Startup selects the newest
valid record, without reading or migrating SD profiles.

0025: confirmed UI resets at Settings > Expert settings > Reset. Reset HW CONFIG
only erases CONFIG; Clear calibration erases the C0 record (including
native saved parameters); Reset profiles erases both A/B pages. Factory reset
erases the three data partitions and clears RTC backup registers 0-4, leaving
firmware, clock/calendar and SD files untouched. All UI operations restart the
device and verify erased contents first; an erase error is reported before
restart. Individual resets leave the other Flash partitions untouched.

0028: valid SD profiles.bin takes precedence over Flash A/B; missing or invalid
files are seeded from the latest valid Flash record or defaults. Changed Apply/Plot
saves to SD when possible, without mirroring to Flash. Flash A/B remains the
fallback. Reset profiles and Factory reset now also delete profiles.bin on
the mounted card, leaving bands.ini and other files untouched. No layout change.
