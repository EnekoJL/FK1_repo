# Testing_FK1 dashboard — TouchGFX GUI

Dashboard of the STM32F469I-DISCO screen (the bike's dashboard and the
MotoStudent **D.7.2 voltage display**). On the board it shows the real
firmware data (Data Broker, BMS safety output, SD logger); in the simulator it
feeds itself with animated demo data. Project overview, firmware, pins and
build: [`../../README.md`](../../README.md).

The dashboard **only displays** data. It sends no command to the vehicle
(MotoStudent **B.10.2.1**); the Aux button only changes page and starts /
stops the SD recording.

## Screens

Two screens: **`Splash`** (boot animation, start screen, below) and
**`Dashboard`** = fixed header + 5 pages in a `SwipeContainer`.

| Page | Content |
|---|---|
| Header (every page) | Pack voltage, big (`---` in red when BMS data is stale, D.7.2.4) · chips GPS / BMS / INV / FAULT / REC (+ SIM with invented data) · page dots · **rider alert banner** over the chips and dots (below) · GPS time in **Spanish local time** (UTC + `DASH_LOCAL_UTC_OFFSET_h`, now 1 = winter; set 2 by hand in summer) |
| 1. RIDE | **Big** rev counter 0–7000 rpm (outer radius 250 px, centred on the screen, rpm / speed digits 112 / 70 pt; torque bar removed 2026-12-06, torque is on POWERTRAIN) (zones normal / amber ≥ 4500 / red ≥ 6000, smoothed, red flashing frame ≥ 6000) · rpm digits · **GPS speed** (`---` without fix) · throttle (% on top, bar with regen zone below) · right column (short labels, 120 px), top to bottom: **BATTERY** (hottest pack NTC temperature), **MOTOR** (temperature), **SEVCON** (inverter heatsink temperature; colours: table below), **AUX BATTERY** (12 V on PB1, amber ≤ 10.0 V / red < 9.0 V, `---` when the ADC vehicle data is stale; added 2026-12-06). Power is on BATTERY and POWERTRAIN |
| 2. BATTERY | Layout of 2026-12-07 (user: only what matters, bigger): pack V · cell mean, max and min (cell number in the label, label in the colour of that cell's bar), spread Δ (mV) · 28 cell bars on a **2.6–4.25 V axis** (ticks 2.6 / 3.0 / 3.5 / 4.0 / 4.25, thin lines across the bars) with the **cell number 1–28 under each bar**; **highest cell light blue (`RGB_MARK_HIGH`), lowest deep blue (`RGB_MARK_LOW`)**, never red / green (user: those mean danger / OK; amber / red voltage thresholds still win; no mark when all equal) · **5 pack NTC tiles** (2025 BMS board), **hottest framed red, coldest framed blue** (`RGB_MARK_LOW`), **ΔT** = hottest − coldest valid NTC · **BMS OK (PG10)** OK / OPEN. No current, power, SOC, thermal max / min / mean, fault flags or PEC errors any more (current and power stay on POWERTRAIN). Marks: pure `DashboardFormat::rgbForCellBar` / `tempExtremes` (host-tested) |
| 3. POWERTRAIN | CAN data from the Sevcon, one row per colour group, same colours and grid as MAX (2026-12-06): **motor** pink (throttle, torque demand / actual, motor RMS current) · **battery** blue (DC bus voltage, battery current, power) · **temperatures** violet (motor, inverter heatsink) · **dq control** teal, 2 rows (Id / Iq target and actual, Ud / Uq). Group colours: `DashboardStyle` `RGB_GROUP_*` |
| 4. MAX | Extremes **since the dashboard was switched on** (for a quick look back in the box), 17 values in 5 rows, one colour per group (6 px stripe on the left + label colour; never green / amber / red, which are for the values): **battery** blue (pack V max / min, cell max / min with cell #, cell delta max, 12 V min) · **temperatures** violet (pack max with NTC #, motor, inverter) · **motor** pink (GPS speed, rpm, torque, power) · **currents** teal (battery I max, regen I max, largest \|Id\| and \|Iq\| with the sign kept). `---` = not seen yet; values in the same colours as the live ones. Reset = power-cycle |
| 5. FILES | The **8 newest log files** on the SD card (`.bin`), newest first: date and start time in **local time** (the name is UTC; same `DASH_LOCAL_UTC_OFFSET_h` as the clock, day rollover included), duration, size (KB / MB, 1 MB = 1024 × 1024 B). The file being recorded on top, **red, "REC"**, size and duration growing. Duration: exact = FAT modification time − start in the name (2 s steps; needs a fresh GPS time when the file was written, else `~`), **grey `~`** = estimated from the size at 6 KB/s (files written before 2026-12-06, or without GPS date), `---` = unknown (empty). `SESSION #007` = `session_007.bin` (no GPS time). Footer: SD logger OFF / NO CARD / REC, SD errors / dropped records, files on the card. The card folder is read at power-on and again at every recording start (a swapped card is seen then). Rows are rebuilt only when the list changes (one `memcmp` per frame otherwise). Replaces SYSTEM (removed 2026-12-06: 12 V and MCU temperature not shown; 12 V min stays on MAX) |

| RIDE | BATTERY | POWERTRAIN | MAX |
|---|---|---|---|
| ![RIDE](img/ride.png) | ![BATTERY](img/battery.png) | ![POWERTRAIN](img/powertrain.png) | ![MAX](img/max.png) |
| **FILES (recording)** | **Inverter data stale** | **RIDE, alert banner** | **RIDE, light theme** |
| ![FILES](img/files_rec.png) | ![POWERTRAIN stale](img/powertrain_stale.png) | ![RIDE alert](img/ride_alert.png) | ![RIDE light](img/ride_light.png) |

The BATTERY capture is from 2026-11-28 (header clock still in UTC there).

### Boot animation (`Splash`)

At power-on the team logo plays for **4.2 s**, then the dashboard opens on
RIDE (user, 2026-12-06). It always plays in full: no skip, the Aux button is
ignored, no pack voltage on it. Only the screen waits: data, BMS, CAN and SD
logging run from power-on, and `Model::tick()` keeps reading the firmware, so
the dashboard has data at once. The theme switch goes straight to the
dashboard (no replay).

![Boot animation](img/splash.gif)

| Time | What moves |
|---|---|
| 0.0 s | Black |
| 0.2 s | The **green contour** of the bike and the AMS letters is traced clockwise from 12 o'clock (green outline image uncovered by a shrinking black canvas pie) |
| 1.3 s | The logo fills in white while the contour fades |
| 1.8 s | `ARABA MOTORSPORT` slides up, a green line grows from the centre, then the firmware version `v0.3.0` (`FW_VERSION_STRING` of `Core/Inc/AMS_Version.h`) |
| 3.8 s | Fade to black → dashboard at 4.2 s |

Team colour (user, 2026-12-06): **Kawasaki green `#66CC33`**
(`SplashView.hpp` `TEAM_GREEN`, same value in `make_logo_assets.py`); the
logo stays white. A pink (racing fuchsia) glint was tried and removed (user:
shorter, simpler).

**Why code and not a GIF / video:** one 800 × 480 frame is 768 KB, so 6 s at
30 fps would be ~138 MB (QSPI = 16 MB); the F469 has no hardware JPEG, so
MJPEG video decodes at a few fps on the CPU. The animation moves 2 images
(logo and green outline; 1.3 MB ARGB8888 in QSPI) and one canvas pie with
integer easing, at 60 fps. Times are in frames (60 per second): a
board slower than 60 fps would stretch it.

* Images: `python3 TouchGFX/tools/make_logo_assets.py` builds
  `assets/images/splash_*.png` from `logos/AMS Logo Blanco.png` (sizes it
  prints must match `SplashView.hpp`); then generate.
* Timeline and easing: `gui/*/common/SplashTimeline.*` (pure, host-tested).
* Designer generates a `goto` only for the start screen, so
  `FrontendApplication::gotoDashboardScreenNoTransition()` is hand-written.
* **Open regulation point:** D.7.2.5 asks the voltage display to show the
  pack voltage *always*; for these 4 s at power-on it does not (user choice).
  Review before scrutineering.

### Chips in the header

| Chip | Green | Amber | Red | Grey |
|---|---|---|---|---|
| GPS | fix | no fix | — | GPS data stale |
| BMS | BMS data fresh and BMS_OK HIGH | — | **BMS_OK (PG10) LOW**: safety loop open | BMS data stale (and BMS_OK HIGH) |
| INV | Sevcon data fresh | — | — | stale |
| FAULT | — | — | `ui32_fault_flags != 0` | no fault |
| REC | — | **blinking**: recording requested, logger not running (no / bad card) | recording | off |

### Rider alerts (header banner)

While an alert is active a red banner, blinking at 2 Hz, covers the chips and
page dots (pack voltage and clock stay). Only the most important alert is
written; `+N` = N more are active. It stays at least 3 s after its cause is
gone (`DASH_ALERT_MIN_SHOW_TICKS`), so it does not flicker. Pure logic in
`gui/*/common/DashboardAlerts.*` (host-tested).

| Priority | Text | When |
|---|---|---|
| 1 | `BMS OK OPEN` | BMS_OK (PG10) LOW, also with stale BMS data, or BMS fault bit `SAFETY_OPEN` |
| 2 | `CELL VOLTAGE FAULT` | BMS fault bit, fresh BMS data |
| 3 | `BMS TEMP FAULT` | BMS fault bit, fresh BMS data |
| 4 | `BATTERY HOT 56 °C` | hottest pack NTC red (≥ 55 °C) |
| 5 | `MOTOR HOT 112 °C` | motor temperature red (≥ 111 °C) |
| 6 | `INVERTER HOT 81 °C` | heatsink red (≥ 80 °C) |
| 7 | `12 V LOW 8.7 V` | 12 V red (< 9.0 V) |

Same limits as the red colour of the values (one source: `rgbFor*` +
`DashboardLimits.hpp`). Amber values and stale data (`---`) raise no alert
(user, 2026-12-06). **On a bench without the BMS, BMS_OK stays LOW, so
`BMS OK OPEN` is always shown.**

### Light / dark theme

**Tap the header** (or key **T** in the simulator) to switch. Always boots in
dark (nothing stored in flash). Every colour goes through
`DashboardStyle::color()`, which maps each `RGB_*` role to its light colour
(`DashboardStyle.cpp`); the switch rebuilds the screen on the same page (the
Model keeps the page, the data and the MAX extremes).

### Navigation: Aux button (PG14)

* **Short press** → next page (after FILES comes RIDE again).
* **Hold 1 s** → start / stop SD recording (REC chip, FILES page).
* Simulator: keys **D** (next) / **A** (previous). Swipe also works, but it
  is not needed on the bike (gloves).

Firmware path: `AMS_Algorithms_Task` debounces PG14 (`AMS_io_driver`, 30 ms),
classifies it (`AMS_button_press`, 1 s), posts a short press to
`AMS_UiEvents` and toggles the logger on a long one (`AMS_record_control`);
`Model::tick()` turns each new short press into `goNextScreen()`.

## Build and run

TouchGFX 4.27.0, canvas 800 × 480 landscape (panel 480 × 800 rotated),
**RGB565 16 bpp**, software vector rendering + DMA2D.

**Mounted upside down on the bike:** `DISPLAY_ROTATE_180` in `Core/Inc/main.h`
(default 1) makes the LCD controller turn the image 180° (MADCTL MY | MX after
the panel init in `main.c`, no CPU cost) and mirrors the touch. Set it to 0 to
see the DISCO the right way up on the desk. The simulator is never rotated.

1. After changing `Testing_FK1.touchgfx` or `assets/` (texts, fonts):
   `C:\TouchGFX\4.27.0\designer\tgfx.exe generate -p C:\TouchGFXProjects\Testing_FK1\TouchGFX\Testing_FK1.touchgfx`
   (Designer closed). It also adds new `gui/` files to the CubeIDE `.project`.
2. Simulator: `tools/build_simulator.sh` in the TouchGFX shell
   (`C:\TouchGFX\4.27.0\env\MinGW\msys\1.0\bin\bash.exe`), then
   `build/bin/simulator.exe`. Demo data is on (`DASHBOARD_DEMO_DATA` = 1 with
   `SIMULATOR`). **F2** highlights the redrawn areas, **F3** saves a screenshot.
3. Target: see the project README (CubeIDE or `tools/build_target.sh`).
4. Screenshots: `tools/capture_simulator.ps1` (`fb=name` = framebuffer shot
   with F3, works with the screen locked; never focus changes or key presses
   to other windows).

## Code

Hand-written GUI code is in `gui/`, texts and fonts in `assets/`.

| File | What it does |
|---|---|
| `gui/include/gui/model/DashboardData.hpp` | **The data interface**: POD struct `DashboardData_t`, Broker names and units |
| `gui/*/model/DashboardAdapter.*` | Target only: `AMS_Data_t` (+ BMS_OK, logger, Aux button) → `DashboardData_t`, never blocks |
| `gui/include/gui/model/DashboardLimits.hpp` | Every threshold / scale, with its source |
| `gui/*/model/DemoDataSource.*` | Deterministic demo data (simulator) |
| `gui/*/model/PeakTracker.*` | Extremes since power-on for the MAX page (`DashboardData_t.peaks`), fed by `Model::setDashboardData()` |
| `gui/*/model/Model.*`, `ModelListener.hpp` | `tick()`: demo or firmware at 20 Hz, Aux button → page; `setDashboardData()` |
| `gui/*/dashboard_screen/DashboardView.*`, `DashboardPresenter.*` | Screen: header + `SwipeContainer`, canvas buffer, keys |
| `gui/*/containers/HeaderBar.*`, `RidePage.*`, `BatteryPage.*`, `PowertrainPage.*`, `StatsPage.*` (MAX), `FilesPage.*` | Header and pages |
| `gui/*/containers/RpmGauge.*` | Rev counter (canvas `Circle` + `Line`, no images) |
| `gui/*/common/ValueText.*`, `Bar.*`, `DashboardFormat.*`, `DashboardStyle.*` | Widgets, presentation rules, palette and themes |
| `gui/*/common/DashboardAlerts.*` | Rider alerts of the header banner (pure) |
| `gui/*/splash_screen/SplashView.*`, `SplashPresenter.*`, `gui/*/common/SplashTimeline.*` | Boot animation (start screen) and its timeline |
| `gui/*/common/FrontendApplication.*` | `gotoDashboardScreenNoTransition()` (end of the splash, theme switch) |
| `tools/make_logo_assets.py` | Splash images from the team logo (Pillow + numpy) |
| `tools/gui_host_tests.sh`, `tools/host_tests/` | Host tests (PC g++) of `DashboardFormat`, `DashboardAlerts`, themes, `SplashTimeline` |

`.touchgfx` holds only the screens `Splash` (start) and `Dashboard`, each with
a black background box;
every widget is created in code (so the Designer canvas shows only black: use
**Run Simulator**). Font: **Barlow Semi Condensed** (SIL OFL).

## Data interface: `DashboardData_t` ← firmware

`DashboardAdapter::read()` (called from `Model::tick()` every 3 frames = 20 Hz)
copies field by field; names are the same on both sides.

| `DashboardData_t` | Source |
|---|---|
| `powertrain.*` (rpm, throttle, torque demand / actual, motor I RMS, motor temp, **heatsink temp** (TPDO4 `0x5100 4`), DC bus V, battery I, Id / Iq target and actual, Ud / Uq) | `AMS_Data_t.powertrain` (Sevcon TPDO1..4) |
| `bms.*` (pack V, SOC placeholder, fault flags, PEC errors, cell stats, 28 cells, 5 NTCs) | `AMS_Data_t.bms` |
| `thermal.*` | `AMS_Data_t.battery_stats.thermal` |
| `sensors.i32_mcu_temp_cC` (not shown) / `sensors.ui32_battery_12v_mV` (RIDE, MAX 12 V min) | `AMS_Data_t.sensors` / `AMS_Data_t.vehicle` |
| `gps.*` (fix, speed, UTC time: header chip / clock and RIDE speed only) | `AMS_Data_t.gps` |
| `system.b_bms_safety_ok` | `b_BMS_IsSafetyOutputOk()` (level of PG10) |
| `system.b_record_armed` / `b_recording` | `b_UiEvents_IsRecordArmed()` / `b_Logger_IsRecording()` |
| `system.ui8_sd_write_errors` / `ui32_sd_dropped_records` | `ui8_Logger_GetWriteErrors()` / `ui32_Logger_GetDroppedRecords()` |
| `files.*` (8 newest log files, total on the card) | `vd_Logger_GetFileList()` (`LogFileList_t`, short critical section, never blocks) |
| `fresh.*` | `AMS_Data_t.safety` (Broker freshness) |
| `peaks.*` | **Not from the firmware**: `PeakTracker` in the GUI, from each snapshot (20 Hz on the board: a spike shorter than 50 ms can be missed) |

The Broker is read with `b_Broker_TryGet_AllData()` (try-lock, timeout 0): a
domain whose mutex is busy keeps its last copy for one frame, the freshness
flags are always recomputed, so the GUI never waits on a mutex.
`static_assert`s in the adapter check that cell / NTC counts, the NTC sentinel
and the fault bits match the firmware.

## Display rules

* **Stale domain → `---`** in the dim colour, never the last value. Pack
  voltage `---` in **red** (D.7.2.4).
* **NTC = −27315 cC** (open / short) → `---`.
* **BMS OK (PG10)** is shown even with stale BMS data: it is the level of the
  pin, always current.
* No IVT-S on this bike (2026-11-28): battery current and power come from the
  Sevcon (TPDO3). Power = Sevcon DC bus voltage × Sevcon battery current;
  discharge > 0 assumed (**sign to confirm on the bike**).
* Cell / NTC numbers are 1-based (`#7` = id 6).
* GPS speed is `---` without fix.
* RIDE speed = GPS ground speed only: the Sevcon TPDO4 carries the heatsink
  temperature (byte 6, int8 whole °C, 7-byte frame; AMS `957d9c1` +
  `763c51c`), not the vehicle speed.

## Thresholds (`DashboardLimits.hpp`)

Colours only. What opens BMS_OK is in the firmware (`AMS_BmsConfig.h`).

| What | Value | Source |
|---|---|---|
| RPM amber / red / scale | 4500 / 6000 / 7000 rpm | Motor guide §3.1 |
| Motor temperature white / amber / red | ≤ 89 / 90–110 / ≥ 111 °C | User, 2026-12-06 (motor guide max 130 °C; Sevcon cutback from 110 °C, test plan) |
| Inverter heatsink white / amber / red | ≤ 60 / 61–79 / ≥ 80 °C | User, 2026-12-06; 80 °C = Sevcon derating (team, 2026-11-28) |
| Cell red / amber | ≤ 2.50 or ≥ 4.25 V / < 3.0 or > 4.2 V | BAK 50D2 datasheet (**check the 2025 pack cell**) |
| Battery (pack NTC) temperature white / amber / red | ≤ 40 / 41–54 / ≥ 55 °C | User, 2026-12-06 (BAK Tcm 45 / Tdm 60; BMS fault > 60 °C). Same on BATTERY and MAX |
| (all temperatures) | compared in whole °C, the shown value rounded | colour always matches the digits |
| Pack red / amber | ≤ 70.0 or ≥ 126.0 V / > 117.6 V | 28 S; D.1.1.1 |
| 12 V battery amber / red | ≤ 10.0 V / < 9.0 V | User, 2026-12-06 |

## Performance (target 60 fps)

Only the visible page is updated; texts redraw only when the shown text or
colour changes; the gauge arc invalidates only the changed slice; no images
on the dashboard (the splash has 2, in QSPI).
Target image (2026-12-07, with the splash): RAM 45.4 %, internal flash 15.1 %,
QSPI 1.3 MB (7.9 %). **Frame rate not
measured on the board** (TBS GPIOs `RENDER_TIME` PA6 / `FRAME_RATE` PA1 with a
scope).

## Demo data (`DemoDataSource`, simulator)

~21 s lap repeated (red zone, regen braking, hairpin); cell #7 sags under load;
NTC #3 runs hot, NTC #5 reads open 5 s every 40 s; GPS loses fix 4 s every
50 s; every 20 s one domain goes stale for 3 s (powertrain, BMS, ADC, vehicle,
GPS, none); heatsink 45–85 °C over 110 s (red from 80 °C); SD: off → waiting for card (5–8 s) → REC (8–50 s)
every 60 s; BMS_OK opens 6 s every 90 s (70–76 s).
