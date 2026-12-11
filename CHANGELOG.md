# Changelog

All notable changes to FK1_repo. Versions follow
[Semantic Versioning](https://semver.org); the rules are in `README.md`,
section "Versioning". Firmware, dashboard and `tools/FK1_Viewer` share one
version.

## [1.1.0] — 2026-12-11

Viewer only; the firmware changes just its version number.

### Tools
- `tools/FK1_Viewer`: modo tele (key `T`, `?tv=150`): the whole viewer at
  150 / 175 / 200 % for a TV in the box, charts sharp, mouse correct.
- `tools/FK1_Viewer`: battery charge and energy used. Summary: Carga gastada
  (Ah and % of the 75 Ah capacity test) and Energía gastada (kWh, Wh/km);
  lap tower: Ah and Wh per lap; new chart «Carga y energía gastadas»
  (running integral, Ah + kWh); sessions table: Ah / kWh per recording
  (counted when it is first opened) and the day total (without SIM
  recordings; charging in between is not known). Net values: regen counts
  down. Link `#s=<id>&v=sessions` opens the sessions page.
- Chart axis labels at a whole 12 px: uPlot scaled only the integer part of
  11.5 px, so with Windows scaling (125 %) or browser zoom they came out
  small (about 9 px).

## [1.0.0] — 2026-12-11

First version of FK1_repo (until now `Testing_FK1`, repo `EnekoJL/Testing_FK1`;
the firmware reported the AMS_GitHub version, 0.3.0). The image for the
Circuito FK1 ride of 2026-12-12.

### Firmware (STM32F469I-DISCO)
- AMS tasks for the bike: CAN2 Sevcon Gen4 (TPDO1–4, 7-byte TPDO4 with the
  heatsink temperature), GPS module on USART6, SD binary logger with the CAN
  frames, BMS LTC6813 at 10 Hz with the 2025 config (5 NTC, BMS_OK PG10
  fail-safe), 12 V ADC, buttons PA0 / PG14, USB mode (microSD as a USB drive).
- Bench simulation mode (`FEATURE_SIM_DATA_ENABLE`) and GPS emulator on
  USART3; both off in this release (SIM 0, GPS on USART6).

### Dashboard (TouchGFX)
- Pages RIDE, BATTERY, POWERTRAIN, MAX and FILES; rider alert banner;
  light / dark theme; 180° screen.
- BATTERY: cell bars on a 2.6–4.25 V axis with max / min marks, NTC
  extremes and delta T.
- 4.2 s boot animation of the team logo, with the firmware version.

### Tools
- `tools/FK1_Telemetry`: SD log to CSV.
- `tools/FK1_Viewer`: telemetry in the browser: summary, lap tower, map,
  charts with shared zoom, session setup (name, DCF, crown), derived
  channels (power, Is, |U|, modulation index, apparent Lq), and the
  "Contra rpm" view: full-throttle pulls against rpm, with Id / Iq and their
  targets, charts that move, fold and go full screen.

### Docs
- `docs/circuit/FK1_test_plan.md`: ride test plan.
