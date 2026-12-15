# Changelog

Versions of `tools/FK1_Viewer` ([Semantic Versioning](https://semver.org);
rules in `README.md`, section "Versioning"). The firmware keeps its own
number (`Core/Inc/AMS_Version.h`, 0.3.1) and does not change with these.

## [Unreleased]

## [1.2.0] — 2026-12-15

Viewer 1.2.0; firmware 0.3.1 in the same release (its own number).

### Firmware (STM32F469I-DISCO) 0.3.0 → 0.3.1 (= AMS_GitHub v0.3.1, same GPS fixes)
- GPS: the USART6 RX DMA is now `DMA_NORMAL` (was `DMA_CIRCULAR`, `.ioc` and
  `stm32f4xx_hal_msp.c`). In circular mode every burst re-sent the 1-2
  previous RMC sentences from the buffer start (GPS rows ×2.7, logged late
  and out of order) and the sentence split where the 256 B buffer wrapped
  was lost (~26 % of the 20 Hz epochs).
- GPS: a refused UART re-arm no longer leaves the GPS dead until reboot.
  `b_AMS_GPS_StartReceive()` returns the HAL result; the GPS task restarts the
  reception when it is not armed or silent for 2 s (one console line on loss,
  one on recovery). The error callback re-arms only when the HAL ended the
  reception.

### Tools
- `tools/FK1_Viewer`: new view «Comparar vueltas» (button, key `V`,
  «Comparar» in the lap tower, `#s=<id>&v=laps`): the laps of one session
  overlaid against the metres from the finish line, each scaled to the
  reference lap's length so corners line up (±15 m on the 12-12 sessions).
  First chart: time difference with the reference (climbs = loses time
  there); then speed, throttle, torque, rpm, battery current, Id and Vbat.
  Reference = fastest lap of normal length (cut laps flagged), changeable;
  up to 7 laps; drag to zoom a stretch; mini map follows the cursor. API
  `GET …/lapcompare?ref=&laps=`.
- `tools/FK1_Viewer`: GPS on the same time as the CAN data. Each GPS epoch is
  kept once (its first arrival; repeated and older epochs dropped) and placed
  at the time it was measured: its UTC on the board clock minus the
  receiver delay (0.13 s, measured against motor rpm). Before, the GPS speed
  and the track point were 0.14-0.18 s late against the CAN channels; now
  within ±0.03 s. Cache version 6.
- `tools/FK1_Viewer`: new chart «Corriente de estator Is» below Id / Iq:
  Is = √(Id² + Iq²) and its target (dashed, new computed channel
  `inverter.is_target_A`); also «Is ref / real» in the cursor strip. Is
  leaves the Id / Iq chart. A chart added in a new version now appears next
  to its neighbour instead of at the end of a saved order. Cache version 5.
- `tools/FK1_Viewer`: new bike setup field «Par pedido a gas 100 %»
  (`torque_cmd_Nm`, the throttle scaling set live on the Sevcon): in the form,
  the sessions table (column «Par ped.»), the setup label (`Par120`) and the
  list of setups used.

## [1.1.0] — 2026-12-11

Viewer only.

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

First tagged version of FK1_repo (until now `Testing_FK1`, repo
`EnekoJL/Testing_FK1`): the image and the viewer for the Circuito FK1 ride of
2026-12-12. The tags v1.0.0 and v1.1.0 also set the firmware number to
1.0.0 / 1.1.0; that was undone after v1.1.0 (firmware stays 0.3.0, the
version is the viewer's only).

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
- 4.2 s boot animation of the team logo, with the firmware version (0.3.0).

### Tools
- `tools/FK1_Telemetry`: SD log to CSV.
- `tools/FK1_Viewer`: telemetry in the browser: summary, lap tower, map,
  charts with shared zoom, session setup (name, DCF, crown), derived
  channels (power, Is, |U|, modulation index, apparent Lq), and the
  "Contra rpm" view: full-throttle pulls against rpm, with Id / Iq and their
  targets, charts that move, fold and go full screen.

### Docs
- `docs/circuit/FK1_test_plan.md`: ride test plan.
