# Circuito FK1 — track day notes

Preparation of the test ride with Testing_FK1. Values marked **TODO** are
placeholders: fill them in with the real data. Images in [`img/`](img/).

## Circuit

| | |
|---|---|
| Name | Circuito FK1 |
| Location | Ctra. Comarcal 602, km 48, Villaverde de Medina (Valladolid) |
| Layout ridden | **Trazado 3** (Layout 3) |
| Lap length | **2950 m** |
| Corners | **TODO** (left: TODO, right: TODO) |
| Direction | **TODO** (clockwise / anticlockwise) |
| Longest straight | ~600 m (user estimate, 2026-11-29) |
| Start / finish line (GPS) | **TODO** lat, **TODO** lon (two points across the track) |
| Surface / width | **TODO** |
| Track rules (noise, max speed, flags) | **TODO** |

## Corners

| # | Name / description | Direction | Gear / speed target | Notes |
|---|---|---|---|---|
| 1 | TODO | TODO | TODO | TODO |
| 2 | TODO | TODO | TODO | TODO |

## Ride plan

Detailed test plan (runs, DCFs, energy budget, run sheet), in Spanish:
[`FK1_test_plan.md`](FK1_test_plan.md). The table below is the short version.

| Run | Goal | Laps | Throttle / power limit | What to watch on the dashboard |
|---|---|---|---|---|
| 1 | Shakedown: check every reading, brakes, steering | TODO | TODO | All chips green, BMS OK, no FAULT |
| 2 | TODO | TODO | TODO | Cell min / max, NTC max, motor temp |
| 3 | TODO | TODO | TODO | TODO |

## Checklist before each run

* [ ] Pack voltage in the header plausible (BATTERY page: 28 cells, 5 NTCs).
* [ ] **BMS chip green** and **BMS OK (PG10): OK** on the BATTERY page.
* [ ] GPS chip green (fix) before leaving the pits.
* [ ] INV and IVT chips green; POWERTRAIN page shows live values.
* [ ] SD card in; **hold the Aux button 1 s → REC chip red** (amber blinking = no card).
* [ ] 12 V battery on the SYSTEM page above **TODO** V.

## After each run

* [ ] Hold the Aux button 1 s to stop the recording (closes the file).
* [ ] Note lap times, rider feedback, max cell temperature (BATTERY page).
* [ ] Copy the `.bin` log from the SD card (AMS log decoder).
