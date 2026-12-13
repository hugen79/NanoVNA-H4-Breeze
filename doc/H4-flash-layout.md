# Breeze 0.4.1.8 — four internal calibration slots (H4/F303)

The 256 KiB physical Flash is divided into 190 KiB firmware, four 16 KiB
calibration slots and one 2 KiB configuration page. Addresses are end-exclusive.

| Region | Start | End | Size |
|---|---|---|---:|
| Firmware | 0x08000000 | 0x0802F800 | 190 KiB |
| C0 | 0x0802F800 | 0x08033800 | 16 KiB |
| C1 | 0x08033800 | 0x08037800 | 16 KiB |
| C2 | 0x08037800 | 0x0803B800 | 16 KiB |
| C3 | 0x0803B800 | 0x0803F800 | 16 KiB |
| Config | 0x0803F800 | 0x08040000 | 2 KiB |

No migration of old internal calibrations: new C0–C3 occupy the old C3–C6
addresses. The internal Flash checksum tag rejects the old layout without an
automatic erase; recalibrate and save to C0–C3. Config address and format,
SD calibration file format, SRAM and CCM memory map are unchanged. SD files
retain the original checksum convention in RAM. The existing Save/Recall menu
and console slot checks use SAVEAREA_MAX; 4–6 are no longer legal slot IDs.
The linker enforces the new boundary, and compile-time checks guard slot sizes.

Do not use the old firmware's calibration save or config reset with an image
that extends past 0x08023800: those old routines consider the reclaimed pages
calibration space. To downgrade, install the complete older firmware first,
then recalibrate. Never mass erase merely to migrate calibration layouts.

Host verification: `python3 tests/test_cal_flash_host.py` tests the real
storage functions with simulated Flash writes and checks the actual linker
MEMORY declaration with GNU ld and mock section rules. Full ARM build and
physical device validation remain necessary before release.
