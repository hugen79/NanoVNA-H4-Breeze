# Breeze changelog

## 0.5.1 (development)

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
