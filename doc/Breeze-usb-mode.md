# Breeze 0.4.2 — USB mode (H4/F303 only)

The user confirmed operation on their H4 after testing alpha 6, including
automatic return from MSC. This release removes the temporary exit diagnostics
without changing the USB state machine. Read/write is enabled by default.
The final cleanup still needs a target rebuild and smoke test. Use a backed-up
SD card; do not format it if Windows offers to do so.

## Session behavior

* On host CDC configuration, the USB dialog opens, CDC is selected and the
  existing sweep continues. Plot painting is suppressed while the dialog is
  visible. The original USB console commands for measurements and DFU remain.
  Remote LCD/touch/message commands are not allowed to control this modal.
* CDC has no Cancel button. Unplug the cable to return to autonomous operation.
  On USB suspend/reset the CDC dialog closes; the driver remains attached and
  ready to accept the next host configuration. The manual Reconnect USB item
  is removed. No VBUS sense exists on H4 rev 4.4: a host suspend can also close
  the dialog; host configuration or wake can reopen it. Physical replug
  worked on the user's H4 in alpha 3.
* The original explicit UART console setting is preserved, rather than silently
  overriding that connection type. Select USB in Expert settings.
* A charge-only connection does not enumerate, so it does not open the modal.

## Card ownership

1. Mass Storage blocks new CDC commands and disconnects the CDC queues.
2. The sweep thread waits until the main shell is idle; no new sweep is started.
3. Save existing mode state (if enabled), unmount FatFs, initialize the card,
   read CSD and synchronize it. On failure return to CDC without handing it off.
4. Display the storage screen before starting MSC, then stop CDC and switch to
   a separate USB configuration with one bulk IN/OUT endpoint.
5. The existing first 512 bytes of `spi_buffer` carry all CBW/data/CSW traffic.
   No LCD rendering, local FAT access, shell commands or sweep execution may
   use that buffer until MSC relinquishes ownership. No SD I/O in USB ISR.
6. On SCSI START STOP UNIT eject, acknowledge the CSW, stop USB, sync SD,
   clear the filesystem cache, restart CDC. The firmware includes an automatic
   fallback in both writable and read-only builds: after 1000 ms of continuous
   USB Suspend from a configured MSC session, stop USB and require a successful
   final CTRL_SYNC before returning to CDC. Wake, reset or new configuration
   cancels the timer; no timer starts before MSC configuration. Read-only STOP
   without LOEJ remains supported. **This fallback is a user-selected tradeoff:
   Suspend can also mean PC sleep, and CTRL_SYNC cannot flush unsent Windows
   filesystem writes. Data loss is possible.** Always safely eject in Windows.
   If Windows leaves USB configured, tap Cancel after Windows confirms removal.
   An active BOT command or host PREVENT flag blocks manual exit while online.
   An idle BOT endpoint does NOT prove that Windows has flushed its cache.
   All exits disconnect USB before final CTRL_SYNC; on failure local access
   stays blocked and the screen shows `SD sync failed - retry Cancel`.
   A successful SCSI eject also syncs before acknowledging the CSW. The driver
   latches completed successful eject CSWs in the endpoint callback so an
   immediate USB suspend/reset cannot erase that completion.
7. On returning, reload bands/profiles manually or reboot; profile autosave is
   inhibited to avoid overwriting PC-edited `modes.ini` before explicit reload.

A BOT reset or wake restarts MSC enumeration without returning SD ownership
locally; a brief USB suspend below the timeout does not end MSC. Full USB MSC compliance, Windows safe-removal variants and physical
replug behavior are not yet qualified. Never pull the cable during writes;
use safe removal first. In a writable build, do not press Cancel merely because the PC is asleep.

## Memory / identity

No new normal-SRAM static objects or new DMA buffers; endpoint state and session
state are in `.ram4_clear.h4_ui`. USBv1 PMA is CPU-copied; SD DMA uses normal
SRAM. The CDC unique serial descriptor was moved out of shared SPI scratch
into CCM to avoid asynchronous conflicts. Stack and exact Flash/CCM usage need
the target build and hardware tests. The 190 KiB firmware partition and four calibration slots from 0.4.1.8 are unchanged.
The prototype uses ST demo MSC VID/PID 0483:5720, separate from 0483:5740 CDC.
It is for private testing only; use an authorized VID/PID before distribution.

## Build and tests

```
make clean
make TARGET=F303 -j$(nproc)
arm-none-eabi-size -A build/H4.elf
cc -std=c11 -O2 -Wall -Wextra -Werror -I. tests/test_breeze_bot.c breeze_bot.c -o /tmp/breeze-bot-test
/tmp/breeze-bot-test
python3 tests/test_breeze_usb_host.py
```

The normal build now enables writes. To revert to read-only without reverting
the patch, use `make clean && make TARGET=F303 USE_COPT=-DBREEZE_MSC_WRITE=0 -j$(nproc)`.
Rebuild cleanly without that override to enable writes again. The write path
synchronizes each accepted sector before acknowledging it, advertises WCE=0,
and honors SYNCHRONIZE CACHE and START STOP UNIT eject. This does not disable
host-side filesystem caching. Test copying a file to SD and back (compare
hashes), editing, renaming and deleting a disposable file, then safe removal,
manual Cancel if needed, and reconnecting to verify persistence. Do not use
valuable data until qualified on the real device. A read-only build is available as a fallback.

## Release notes and regression coverage

* Automatic CDC selection, no CDC Cancel or manual reconnect requirement.
* Exclusive SD ownership with read/write MSC and final CTRL_SYNC on exit.
* 1000 ms continuous suspend fallback, including the documented host-cache risk.
* Temporary MSC exit text and six-event journal removed. Normal status and
  actual SD error messages remain visible.

Host tests exercise successful eject even when USB suspends immediately after
CSW, the 999/1000 ms boundary, repeated suspend, wake/reset cancellation, timer
wraparound, final sync failures, and return to the ordinary CDC status text.
If the host sends neither a confirmed eject nor a sustained suspend, use Cancel
only after Windows confirms safe removal.
