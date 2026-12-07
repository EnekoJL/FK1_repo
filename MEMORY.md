# MEMORY.md — Testing_FK1 (bike firmware + dashboard for the FK1 track day)

Project memory for agents and people. Read it before working here; update it
after every change (state, learnings, next steps). Project overview:
[`README.md`](README.md).

## 1. Current state (2026-12-07)

* **What:** one STM32F469I-DISCO image for the test ride at Circuito FK1 =
  dashboard of `Test_Lunes` + AMS_GitHub firmware subset (CAN, GPS, SD
  logger, Broker, BMS, 12 V ADC, blue PA0 + Aux PG14 buttons) + 2025 BMS config
  (ProgramaAlcañiz_2025: SPI2 pins, 5 NTCs, BMS_OK PG10). Location
  `C:\TouchGFXProjects\Testing_FK1` (symlink `~/workdir/Testing_FK1` in WSL).
* **Verified:** gcc/Makefile ARM build and STM32CubeIDE headless Debug build
  (0 errors, 0 warnings); simulator (0 warnings) + screenshots of the 5 pages;
  388 Ceedling tests pass (2026-11-28); RAM 41.9 %, flash 14.4 %, heap 70.6 %.
* **2026-11-28:** GPS UART selectable (`GPS_UART_SELECT`; was 3 = PC
  emulator on the bench, **now 6 = GPS module** in the working copy, used in
  the 2026-12-03 test, not committed yet; the user
  set `FEATURE_SIM_DATA_ENABLE` back to **0** on 2026-11-28 to record the GPS
  emulator); console
  off (`AMS_CONSOLE_ENABLE 0`); `defaultTask` / `GPS_Task` stacks 512;
  Sevcon heatsink (AMS `957d9c1`) ported; no IVT-S on screen; RIDE speed =
  GPS; new MAX page (extremes since power-on); 180° screen. Committed 2026-11-28.
* **USB mode (2026-11-28, not committed yet):** AMS USB recovery mode ported
  (PC reads the microSD on CN13, MSC device; the user calls it "USB host").
  Hold PA0 / PG14 3 s at power-on; works without the display. Builds (gcc +
  CubeIDE) 0 warnings, 424 Ceedling tests pass; RAM 42.8 %, flash 14.7 %.
  **Works on the board (user, 2026-11-28):** drive seen on the PC, two .bin
  copied and decoded OK. Rest of the §G checks pending (README "USB mode").
* **On the board (2026-11-27):** flashed (STM32CubeProgrammer CLI, see
  section 3), boots, dashboard shows. VCP: only the two BMS PEC warnings (no
  BMS board on the bench). Blue button PA0 added the same day (it was dropped
  when the IO table was trimmed): short = next page, 1 s = REC, same as PG14.
* **Bench simulation (2026-11-27):** `FEATURE_SIM_DATA_ENABLE` in
  `AMS_task_config.h` (default 0, NEVER 1 on the bike): `AMS_Sim_Task` +
  `AMS_sim_lap` (restored from AMS history 5fc9c43^, adapted: FK1 lap
  placeholder, powertrain like the GUI demo, 28S / 5 NTC, only the FK1 ADC
  fields) + `AMS_sim_can` (Sevcon / IVT-S frames into the REAL CAN task queue
  via `b_CAN_RxQueue_Post`, CAN task started with `vd_CAN_Task_InitNoBus`).
  ADC / GPS / BMS tasks exit; PG10 stays LOW on purpose. Amber SIM chip,
  `FW_BUILD_FLAG_SIM_DATA` in the SD file header. SIM image flashed and boots
  (console: only the `[SIM]` line).
* **CAN on the SD (2026-11-27):** the CAN task logs every received frame raw
  (record 0x10, `LOG_CAN_FRAMES_ENABLE`); before, powertrain / IVT-S were not
  on the SD at all (not in AMS either).
* **SD → CSV:** `tools/FK1_Telemetry` (`python3 main.py -i FILE.bin`), copy of
  the AMS_Parser idea extended to every FK1 record (gps, adc, bms, inverter,
  ivt, can_raw, logger_stats). 13 pytest tests; `test_log_format.py` checks the
  Python layouts against `AMS_log_format.h` and `AMS_BmsConfig.h`.
  2026-11-28: TPDO4 bytes 6–7 decoded as `heatsink_temp_C`; 2026-12-03: the
  real Gen4 sends TPDO4 with 7 bytes, byte 6 = heatsink int8 °C (AMS
  `763c51c`, ported to parser, sim and decoder; 8-byte TPDO4 of old SIM files
  still decodes as int16 1/16 °C); every run also
  writes `studio/` (adc_sensors / bms_battery / inverter_can.csv) for AMS
  Telemetry Studio (`AMS_GitHub/tools/AMS_Telemetry`, `python3 run.py`): drop
  the .bin + those 3 together (the .bin alone = GPS + Motorland sample data!).
  Recordings live in `logs/` (git-ignored). 15 pytest tests.
* **FK1_Viewer (2026-11-28, not committed):** `tools/FK1_Viewer`, own localhost
  telemetry ("pit wall" dark, Spanish UI). `python3 run.py` → :8050. Upload / import
  `.bin` → `logs/YYYY-MM-DD_HH-MM-SS/` (bin + CSVs via `convert()` + summary +
  session.json + npz cache). uPlot shared zoom + synced cursor + server min/max
  decimation, maximize, Leaflet track by speed (offline, optional Esri satellite),
  HUD. One unit per panel (dataviz rule: no dual axes). 42 pytest tests; screenshots
  OK with headless Chrome; drag-zoom / maximize NOT clicked by me (no CDP from WSL).
  `LogWriter` moved to `FK1_Telemetry/tests/logwriter.py` (shared).
  Redesign 2026-11-28 ("Alta tensión", user chose it; Anthropic frontend-design skill
  downloaded from anthropics/skills into ~/.claude/skills): slate + HV orange, Saira
  variable font bundled, summary (Ah out / regen, Wh, Wh/km, km, temps, cells) + lap
  tower (purple best, green PB) + sticky cursor strip. Laps: auto finish line (point
  that gives most laps) or "Mover meta" (click, saved in session.json `gate`),
  crossings in riding direction ±15 m, min 15 s. Maximized chart z-index 3000 + deck
  `isolation:isolate` (Leaflet controls showed through). `FK1_Viewer.bat` = Windows
  Python + .venv (first run installs requirements.txt). 49 tests.
  2026-11-28 (later): summary trimmed to what the user wants (km, moving time, v max,
  rpm max, I max, pack V start→end, Wh/km, max temps motor / heatsink / NTC, max cell
  imbalance); without the map it fills the width with big tiles. "＋" on any chart
  adds any recorded channel (other unit → right axis, max 2 units) and "Añadir
  gráfica" creates custom charts (layout.extra / layout.custom in localStorage).
  User then found Saira "childish" and the sizes too big: switched to IBM Plex Sans
  (bundled), 13 px base, summary = data list beside the map / tile grid without it,
  layout breakpoint 1000 px (the user's Windows scaling pushed the old 1250 px one).
  Map: speed ramp blue→green→red (user choice); map rotation (CSS rotate of a square
  map element + mouseEventToContainerPoint override + own drag; Leaflet has no rotation,
  leaflet-rotate plugin not used) and full-screen map; "Meta horizontal" = 90° − gate heading.
* **BMS at 10 Hz (user, 2026-11-28):** `BMS_TASK_PERIOD_MS` 250 → 100, fixed rate
  with `osDelayUntil` (a read ~8 ms), `LOG_RATE_BMS_HZ` 10 (~880 B/s). Sim BMS
  follows. Safety trip times are in ms, unchanged (8 s / 20 s). Not on the board yet.
* **Time base (user asked):** every SD record = FreeRTOS tick when its task wrote it;
  one clock for all sources. GPS shows first only because it starts first.
* **Ride test plan (2026-11-29, not committed):** `docs/circuit/FK1_test_plan.md`
  (Spanish, approved with the plan: it is for the team / rider / professor; linked from FK1.md). Base DCF =
  CFD_Sevcon `Motorland_Carrera2_100..150_30` (Im min -250 A, Ls 60.02 uH, 4641sub2B 40 %);
  new 35 kW 4611 map, crown 64 first (crowns 72/64/58/51/48, crown change 15 min);
  150 Nm map 4615 (Sevcon button) only for the race start. Battery 80 Ah, charger
  15 A. Test 0 = capacity cycle before the ride. Source for the motor: root
  `TFE_MaxMiretDelgado_Resumen_ES.md` (untracked). Open questions in section 9 of the plan;
  it is closed section by section with the user. Ride date: **Saturday 2026-12-12**, Trazado 3
  (2950 m, ~600 m straight). Test 0: bidirectional supply, 25 A, down to 2.6 V cell min
  (Ah from the supply meter; firmware BMS trips at 2.7 V = open question P13). Section 2.1 =
  Dec-12 weather 2016-2025 (ERA5 via Open-Meteo archive API, script was in the scratchpad).
* **Dashboard changes 2026-12-06 (user):** RIDE right column = BATTERY TEMP
  (hottest pack NTC, replaces POWER) / MOTOR TEMP / INVERTER TEMP; SYSTEM
  without the GPS block (GPS fields lat / lon / date / fix losses and
  `DashboardFormat::coordinate` removed from the GUI); MAX = 17 values in 5
  rows by colour group (battery blue, temperatures violet, motor pink,
  currents teal: stripe + label colour), without motor I RMS, regen
  power and the BMS_OK open count; header clock = Spanish local time
  (`DASH_LOCAL_UTC_OFFSET_h` 1, change to 2 by hand in summer; SD / log stay
  UTC). Simulator + gcc ARM build 0 warnings, RAM 42.3 %, flash 15.1 %;
  screenshots in `TouchGFX/docs/img`. **Not on the board yet.**
* **SYSTEM page removed, FILES page added 2026-12-06 (user):** order RIDE /
  BATTERY / POWERTRAIN / MAX / FILES. FILES = 8 newest `.bin` on the card
  (pure `Algorithms/AMS_log_file_list.c`, 18 tests; logger reads the root
  folder on its first wake, ~1 s after boot, and again at every recording
  start, and puts the recording file on top, growing per 4 KB block); date / start in local time, duration exact from the FAT time or
  `~` estimated at 6 KB/s, size; footer SD state / errors / files on card.
  `get_fattime()` (fatfs.c USER CODE) now returns the GPS UTC
  (`ui32_Logger_GetFatTime`) only while the GPS domain is fresh (a frozen
  GPS time would give a short "exact" duration), so new files have a real
  modification time (0 before). 12 V live and MCU temperature are no
  longer shown on a page of their own (12 V min stays on MAX; live 12 V
  went to RIDE, below INVERTER TEMP, amber ≤ 10.0 V / red < 9.0 V, also on
  MAX 12 V min, same day, user request). POWERTRAIN grouped like MAX
  (user option A): motor pink / battery blue / temperatures violet / dq
  teal (2 rows); group colours and grid shared in `DashboardStyle`.
  Temperature colours (user, same day, whole °C as shown): battery
  ≤ 40 white / 41–54 amber / ≥ 55 red; motor ≤ 89 / 90–110 / ≥ 111;
  inverter ≤ 60 / 61–79 / ≥ 80 (`DashboardLimits.hpp`, every page).
  RIDE: torque bar removed (user: "solo quitar y agrandar"), dial x 1.16
  (outer radius 250, centre 366 / 256), rpm 112 pt, speed 70 pt, dial
  numerals 28 pt, throttle % moved above its bar. Then (user, same day): **rider alert banner** in the header (red,
  2 Hz blink, over chips + dots, 3 s minimum, `+N`): BMS_OK open, BMS cell
  voltage / temperature fault, battery / motor / inverter temperature red,
  12 V red (amber and stale: no alert); pure `DashboardAlerts`. **Light /
  dark theme** by tapping the header (key T in the simulator): `RGB_*` are
  roles, `DashboardStyle::color()` maps them (`DashboardStyle.cpp`), the
  screen is rebuilt on the same page (Model keeps the page); boots dark.
  Model ignores the zeroed start snapshot (`hasData()`), else a
  `BMS OK OPEN` was held 3 s at boot. New `TouchGFX/tools/gui_host_tests.sh`
  (82 checks: formats, colour limits, alerts, themes). On a bench without
  the BMS the banner always shows `BMS OK OPEN`.
  Then (user): RIDE right-column labels shortened to BATTERY / MOTOR /
  SEVCON / AUX BATTERY (own `LBL_RIDE_*` texts; POWERTRAIN keeps MOTOR TEMP /
  INVERTER TEMP), column 120 px wide at x 664, dial centred (x 400). Agent review (same day): CPU cost
  negligible (FILES page ~0.5 ms per update only while visible, now
  skipped with one `memcmp` when the list is unchanged; critical sections
  < 1 µs; boot scan ~5–25 ms per 100 files, logger thread only). Open,
  pre-existing: `session_NNN` name probing with `f_stat` grows with the
  square of the file count (only without GPS date); `DASH_LOCAL_UTC_OFFSET_h`
  must be set to 2 by hand in summer. 453 Ceedling tests; simulator + gcc
  ARM 0 warnings, RAM 44.2 %, flash 14.8 %. **Not on the board yet**: check
  the list after a recording, durations of new files, PC-copied files only
  appear after a power cycle.
* **Boot animation (2026-12-06, `feat/splash-animation` merged into `main` the same day, user
  decisions):** new start screen `Splash`, 4.2 s, always played in full (no
  skip, Aux ignored, no pack voltage on it), then the dashboard on RIDE.
  First version (cyan rings on the wheels) rejected by the user ("muy
  simple", rings did not fit the logo); four mock-ups in `logos/propuestas/`
  (not in git), user chose **contour trace** + white logo + team colours
  **Kawasaki green #66CC33 / racing fuchsia #FF1A8C** + **version only (no
  FK1)**: green contour of bike + letters traced clockwise, white fill,
  pink glint, `ARABA MOTORSPORT` + green line + `v<FW_VERSION_STRING>`,
  then (user: "un pelín más rápido", "lo del fucsia sobra") pink glint
  removed and 6.2 s → 4.2 s; only green used,
  and (user) the version shown is the AMS_GitHub `dev` one: FK1
  `AMS_Version.h` 0.1.0 → **0.3.0** (FK1 already had the 0.3.0 Sevcon
  TPDO4 fix; also changes the version bytes of the SD file header),
  fade to black.
  Procedural (4 ARGB8888 images in QSPI made by `TouchGFX/tools/make_logo_assets.py`
  from `logos/AMS Logo Blanco.png`, canvas rings, pure `SplashTimeline`
  with integer easing): a GIF / video does not fit (138 MB for 6 s at
  30 fps; no hardware JPEG). Preview `TouchGFX/docs/img/splash.gif` from
  simulator captures. `AMS_Version.h` now C++-safe (static asserts) and the
  simulator includes `../Core/Inc`. 116 GUI host checks, 453 Ceedling tests,
  simulator + gcc ARM 0 warnings, RAM 44.3 %, flash 15.1 %, QSPI 1.3 MB
  (7.9 %). **Not on the board yet** (smoothness at 60 fps, total time).
* **BATTERY page reworked (2026-12-07, user):** pack V, cell mean / max /
  min (cell # in the label) / spread; 28 bars on a 2.6-4.25 V axis with the
  cell number under each bar, highest cell light blue / lowest deep blue
  (`RGB_MARK_HIGH` / `RGB_MARK_LOW`; user: **no red / green marks**, they mean
  danger / OK; voltage thresholds still win); 5 NTC tiles in the bigger Value
  font, hottest framed red, coldest framed blue (`RGB_MARK_LOW`),
  ΔT tile; BMS OK (PG10). Removed (user): current, power, SOC, "(2.50 -
  4.25 V)", thermal max / min / avg, FAULTS, PEC (their texts deleted from
  `texts.xml`). Pure helpers `rgbForCellBar` / `tempExtremes` + 20 host
  checks (138). Axis labels and cell numbers = 33 `ValueText` with the Label
  font (RAM 44.2 → 45.4 %). Simulator, gcc target and CubeIDE builds 0
  warnings; **not on the board yet**.
* **Ride screen proposals rejected (2026-12-06):** four alternative rider
  screens (P1 race shift-light bar + giant speed, P2 wide rpm sweep + ring
  gauges, P3 energy / pack-voltage first, P4 twin dials) were built on
  `feat/ride-proposals` and flashed; the user did not like any ("nos
  quedamos con la de siempre") and the branch was deleted (local and
  GitHub). **RIDE stays as it is**; don't propose new rider layouts unless
  asked.
* **Verified on the board 2026-12-03 (user: "funciona bien"):** BMS
  (LTC6813), CAN with the real Sevcon Gen4, real GPS module on USART6, USB
  mode (recovery), SD recording, the whole dashboard and the Aux button PG14.
  Normal image (SIM 0, `GPS_UART_SELECT 6`).
* **Not reported yet:** blue button PA0, frame rate with the scope, PG10
  trip when a balance lead / NTC is disconnected (8 s / 20 s), which NTC is
  which (§5 item 4). No recording of 2026-12-03 in `logs/`.
* **Git:** branch `main`, remote `origin` = private GitHub repo
  `EnekoJL/Testing_FK1`. Commits 2026-11-27: `da6a5a5` initial, `87e5877`
  blue button PA0, `23869d2` SIM mode + CAN on SD + FK1_Telemetry (all
  pushed). Commit / push only when the user says so.
* **Board right now (2026-12-03):** normal image (SIM 0, GPS on USART6),
  the one tested with the real BMS, Sevcon and GPS.

## 2. Rules from the user

* Talk to the user in Spanish, short and concrete. Code, comments, on-screen
  texts and docs in English.
* Propose a short plan and **wait for the OK** before implementing.
* **Never modify the originals** (`AMS_GitHub`, `ProgramaAlcañiz_2025`,
  `Test_Lunes`): copy, then adapt the copies here.
* AMS naming (type prefix + unit suffix), AMS layering (drivers / pure
  algorithms / tasks / Broker), no dynamic memory, fixed point.
* Dashboard: display only (B.10.2.1); stale → `---` (D.7.2.4); 60 fps target.
* The screen is small (4.3", 800 × 480, ~217 ppi): values 42 px ≈ 5 mm,
  labels 26 px ≈ 3 mm. Never go smaller than that; don't add columns that
  shrink the value width (user, 2026-12-06).
* Keep it simple. Do not add AMS extras (LiveLink, pump, LEDs, USB recovery)
  until asked. Touch is not needed: the blue button (PA0) or the Aux button (PG14) drives
  the pages (both do the same).

## 3. How to work here

* **CubeMX:** `C:\Users\Eneko\AppData\Local\Programs\STM32CubeMX\STM32CubeMX.exe`
  (6.18) runs headless with `-q script` (`config load <ioc>`,
  `project generate`, `exit`). The pack **X-CUBE-TOUCHGFX 4.27.0 is NOT
  installed** (user declined the download): generating without it drops the
  TouchGFX lines from `main.c` and the TouchGFX files from `.project` /
  `.cproject`. Do not regenerate in place without the pack: generate on a
  throwaway copy and merge Core / FATFS / new HAL files by hand (as done on
  2026-11-27). A headless run may try to download the pack: kill it.
* **TouchGFX:** `tgfx.exe generate -p C:\TouchGFXProjects\Testing_FK1\TouchGFX\Testing_FK1.touchgfx`.
* **Builds:** `TouchGFX/tools/build_target.sh` / `build_simulator.sh` inside
  `C:\TouchGFX\4.27.0\env\MinGW\msys\1.0\bin\bash.exe --login -c <script>`.
  CubeIDE headless: `stm32cubeidec.exe --launcher.suppressErrors -nosplash
  -application org.eclipse.cdt.managedbuilder.core.headlessbuild -data <tmp ws>
  -import C:\TouchGFXProjects\Testing_FK1\STM32CubeIDE -build Testing_FK1/Debug`
  (use a temporary workspace, delete it after).
* **Flash from WSL** (board on the ST-Link USB): `cd "/mnt/c/Program Files/STMicroelectronics/STM32Cube/STM32CubeProgrammer/bin" && ./STM32_Programmer_CLI.exe -c port=SWD -d 'C:\TouchGFXProjects\Testing_FK1\TouchGFX\build\bin\target.hex' -el ExternalLoader/N25Q128A_STM32469I-DISCO.stldr -hardRst`
  (the loader file is `...STM32469I-DISCO`, no "F"). `-l stlink` lists the probe.
* **Console from WSL:** the VCP is **COM5**; WSL cannot open it, read it with
  PowerShell `System.IO.Ports.SerialPort` (115200). Start the capture before
  flashing to get the boot lines. The gcc/Makefile build has **no `DEBUG`**,
  so only `AMS_LOG_ERROR` lines appear (no `[BOOT]` banner); the CubeIDE
  Debug build prints everything.
* **Simulation build:** set `FEATURE_SIM_DATA_ENABLE 1` in
  `Core/Inc/AMS_task_config.h`, build, flash; set it back to 0 before
  committing / the bike (the header is a make dependency, so no clean needed).
* **SD log decoder:** `python3 -m pytest -q` and `python3 main.py -i X.bin` in
  `tools/FK1_Telemetry`. Change it together with `AMS_log_format.h`.
* **Tests:** `ceedling test:all` in the root (WSL; Ceedling in
  `~/.local/share/gem/ruby/*/bin`).
* **Memory budget:** `python3 -I ~/workdir/AMS_GitHub/tools/memory_budget/memory_budget.py heap --root <this>`
  and `... elf TouchGFX/build/bin/target.elf --ld STM32F469XX_FLASH.ld`.
* **Screenshots:** `TouchGFX/tools/capture_simulator.ps1`, steps `fb=name`
  (F3 framebuffer shot: works with the screen locked; `shot=` PrintWindow gave
  white images when the desktop was not visible), `char=d` (next page).
* New `.c` files under `Core/Src/{Algorithms,Drivers_Custom,Middleware}` are
  compiled automatically (linked folders in `.project`, `find` in gcc/Makefile).

## 4. Learnings

1. Filling a CubeMX USER CODE block replaces what was in it: the TBS had BSP
   includes and `lcd_is_OTM8009A` in `Includes` / `PV` of `main.c`. Append, or
   check the old content first.
2. A field that the old BMS board does not have must read as the sentinel,
   not 0 °C (`AMS_bms_calc.c`).
3. Shrinking `BMS_NTC_PACK_COUNT` changes the SD log layout: keep the AMS
   80-byte BMS record (`LOG_BMS_PACK_NTC_SLOTS = 10`) so the decoder still works.
4. Tests that index arrays by literal (`[9]`) break silently when a count
   changes: use the macro.
5. The 2025 code had `temp_gpios = {0,1,5,6,7}`: aux 5 is Vref2 (fixed to 8).
6. The GUI must never wait on a Broker mutex: `b_Broker_TryGet_AllData()`.
7. Trimming an AMS table dropped a feature the user still wanted (PA0 blue
   button). Before removing a row / feature from a copied AMS file, list it
   to the user. `diff` against `~/workdir/AMS_GitHub` shows what was changed
   (2026-11-27: 57 files identical, 24 adapted, 4 new, 34 not copied).
8. Adding an input row changes the HAL read order in `vd_IO_Init` /
   `vd_IO_Process`: the CMock tests in `test_AMS_io_driver.c` expect the reads
   in table order.
9. The CMSIS stub `test/vendor_stubs/cmsis_os.h` only declares what some test
   used: a new RTOS call (e.g. `osDelayUntil`) needs its prototype there or
   the test link fails.
10. `tgfx.exe generate` rewrites `STM32CubeIDE/.project` in another link
    order (same content): `git checkout` it.
11. `GPS_UART_SELECT` (`AMS_task_config.h`): 6 = GPS module on USART6 PC6/PC7
    (DMA, bike default), 3 = GPS emulator on the PC over the ST-LINK VCP
    (USART3, IT reception; shares the port with the console, so PuTTY cannot
    be open at the same time). USART3 global interrupt was added to the `.ioc`
    and, by hand, to `stm32f4xx_it.c/.h` and `hal_msp.c` (2026-11-28). Without
    `USART3_IRQHandler` the GPS on USART3 would hang in Default_Handler.
12. Serial logs: the user wants **nothing printed** for now (2026-11-28).
    `AMS_CONSOLE_ENABLE` in `AMS_log.h` (default 0) silences `AMS_LOG` and
    `AMS_LOG_ERROR` in every build; 1 brings them back for development. The
    AMS Algorithms task printed `[TELEMETRY]` every 1 s with a GPS fix: check
    copied AMS code for prints before handing it over.
13. Stack overflow when GPS data first arrived: `GPS_Task` and `defaultTask`
    had 256 words (as in AMS). Raised to 512 (main.c + .ioc). Check the GCC
    `.su` files (`STM32CubeIDE/Debug/**/*.su`) when a path runs for the first
    time.

14. The team changes the CAN map in AMS (`origin/isabellenhute_can`), not in
    the local AMS checkout: before porting AMS code, compare with `origin`
    (`git -C ~/workdir/AMS_GitHub log HEAD..origin/<branch>`). 2026-11-28:
    `957d9c1` turned TPDO4 bytes 6–7 from vehicle speed into heatsink
    temperature; ported here (parser + test from AMS as is, struct by hand).
    2026-12-03: AMS `dev` @ `763c51c` (tested on the real Gen4): TPDO4 = 7
    bytes, heatsink int8 °C, exact DLC per TPDO. Ported the same way;
    `ui8_SimCan_EncodeSevcon` now returns the frame length.
15. No IVT-S on the bike (user, 2026-11-28): firmware IVT code kept, GUI uses
    the Sevcon battery current / DC bus for current and power; IVT chip and
    POWERTRAIN IVT block removed. RIDE speed = GPS only.
16. MAX page (user, 2026-11-28): extremes since power-on computed in the GUI
    (`PeakTracker`, from the 20 Hz snapshots), not in the firmware. Heatsink
    red at 80 °C (Sevcon derating, user), amber 70 °C (assumption).
17. TouchGFX page captures with several `char=d` in a row can land on the
    wrong page (the swipe animation drops presses): check every capture.

18. Screen mounted upside down on the bike (user, 2026-11-28):
    `DISPLAY_ROTATE_180 1` in `main.h` (USER CODE) → after the panel init
    (`main.c` USER CODE LTDC_Init 2) MADCTL = 0xC0 (MY | MX) on OTM8009A /
    NT35510: the panel turns the image, TouchGFX / LTDC untouched, no cost.
    Touch mirrored in `STM32TouchController.cpp` (unverified). Watch for a
    tearing line (the panel now writes against its scan direction).

19. USB mode (user, 2026-11-28: "modo USB HOST aunque no se inicialice la
    pantalla" = AMS recovery mode, MSC device). The check is in `main.c`
    USER CODE **SysInit** (calls `MX_GPIO_Init()` itself; then
    `MX_DMA_Init()` + `MX_SDIO_SD_Init()` and `vd_RecoveryMode_Run()`), i.e.
    before the display and FreeRTOS: PLLSAI is free → 48 MHz = PLLM 8 ×
    N 192 / P 4 (AMS: PLLM 4, P 8). EXTI9_5 (touch) disabled in that path.
    HAL tick TIM6 is already priority 4 > OTG_FS 5 (AMS had to raise TIM7).
    LEDs LD1–4 added to the IO table (active LOW). `.ioc` edited by hand
    (USB_OTG_FS Device_Only, USB_DEVICE MSC, PA9–12, PB2 LOW, NVIC 5).
20. TouchGFX Designer generates `goto<Screen>ScreenNoTransition()` only for
    the start screen and for screens a Designer interaction opens: making
    `Splash` the start screen removed `gotoDashboardScreenNoTransition()`
    from `FrontendApplicationBase` (theme switch broke). Written by hand in
    `FrontendApplication` (`makeTransition<DashboardView, ...>`). `generated/`
    is gitignored, so a fresh checkout needs `tgfx generate` before building.
21. `AMS_GitHub/tools/memory_budget/memory_budget.py elf` counted every
    initialised section outside FLASH as a FLASH load image, also the
    read-only QSPI images (splash: FLASH 88.9 % instead of 15.1 %). Fixed in
    AMS_GitHub `a79a15e` (dev). Older FK1 flash figures here were slightly
    high for the same reason (QSPI 57 KB counted twice).
22. `_Static_assert` is C only: `AMS_Version.h` broke the C++ GUI. It now
    picks `static_assert` under `__cplusplus`.
23. **CubeIDE links every GUI `.cpp` one by one** (`STM32CubeIDE/.project`,
    `Application/User/gui/<file>.cpp` → `PARENT-1-PROJECT_LOC/TouchGFX/gui/src/...`).
    `tgfx generate` adds only the files of Designer screens; a hand-written
    `.cpp` in `common/` / `containers/` must be added by hand, or CubeIDE
    fails to link (`undefined reference` + `Unknown destination type
    (ARM/Thumb)`) while `gcc/Makefile` and the simulator (they glob) build
    fine (hit with the ride proposals, 2026-12-06). Check new `.cpp` files
    with the CubeIDE headless build too. After deleting screens, run
    `tgfx generate` again (`generated/` is gitignored and keeps the old ones).
24. **Fixed widget arrays have no bounds check** (2026-12-07): BatteryPage
    `labels[LABEL_COUNT]` was 6 but `addLabel` was called 7 times → the
    simulator built fine and died with `0xC0000005` when the dashboard was
    created (after the splash); `capture_simulator.ps1` then only says
    "no framebuffer shot" / `PostMessage ... IntPtr` null. Count the
    `addLabel` calls when changing a page.
25. **Every source in CubeIDE is a linked resource (arrow icon):** the
    CubeIDE project is `STM32CubeIDE/` and the code lives one level up
    (`Core/`, `TouchGFX/`, `Drivers/`), so `.project` links each file or
    folder (`PARENT-1-PROJECT_LOC/...`). Normal for TouchGFX projects;
    editing a link edits the real file. No header was linked, so `.h` files
    opened from the "Includes" node as external files (Ctrl+S did not save
    `AMS_task_config.h`, user 2026-12-07). Fix: linked folder
    `Application/User/AMS/Inc` → `Core/Inc`; open headers from there.

## 5. Next steps / open decisions

Next steps (in order):

1. ~~Flash the board~~ ✅ 2026-11-27 (section 3). Optional: flash the CubeIDE
   Debug build to see the `AMS_LOG` info lines.
2. ~~First SD recording~~ ✅ (SIM 2026-11-28, real 2026-12-03). Was: The user records a
   few minutes (hold a button 1 s → REC red; again 1 s to stop before power
   off), reads the microSD (card reader or USB mode, see 8) and gives
   the path of the `20260101_*.bin`. Then: `python3 main.py -i <bin>` in
   `tools/FK1_Telemetry`; check the summary (`sim_data = 1`, no lost records,
   ~260 CAN frames/s, GPS 10 Hz, ADC 4 Hz, BMS 10 Hz) and plot a few channels
   (speed, rpm, pack V, cell min / max). If records are lost at ~6 KB/s:
   lower the CAN load (`LOG_CAN_FRAMES_ENABLE`, or decimate per ID) or raise
   `LOG_NUM_BLOCKS` (16 KB pool now). Afterwards reflash with SIM 0.
3. ~~Bench test, one subsystem at a time~~ ✅ 2026-12-03 (user): BMS, CAN
   Sevcon, GPS USART6, USB mode, SD, dashboard, PG14 OK. Still to report:
   PA0, frame rate, PG10 trip. Was (normal build, SIM 0):
   * screen and 60 fps (scope on `RENDER_TIME` PA6 / `FRAME_RATE` PA1);
   * blue button PA0 and Aux button PG14: short press changes page, 1 s hold
     starts / stops REC;
   * SD: record (SIM mode is enough), then `tools/FK1_Telemetry` → CSV;
     check `logger_stats.csv` / summary for lost records at ~6 KB/s;
   * GPS: simulator `AMS_GitHub/tools/NMEA_GPS_simulator_uart` through a
     3.3 V USB-UART adapter: adapter TX → **PC7** (USART6 RX), GND, 115200,
     `$GPRMC` on (PC6/PC7 are not on the Arduino header: extension
     connector, see the board schematic); fix, time and position on SYSTEM;
   * CAN2 500k with the Sevcon and the IVT-S: POWERTRAIN page live, no lost
     frames;
   * BMS: 28 cells and 5 NTCs plausible, PEC errors 0, PG10 goes HIGH after the
     first good read and LOW when a balance lead or NTC is disconnected
     (8 s / 20 s).
4. **NTC wiring on the bike**: heat each NTC and check which tile moves
   (an open NTC opens PG10 after 20 s).
5. **Decide the OV limit**: 4.30 V (2025) vs cell max 4.25 V (D.3.5.5): which
   cell is in the 2025 pack?
6. **Circuit data** from the user → fill [`docs/circuit/FK1.md`](docs/circuit/FK1.md)
   and `docs/circuit/img/`; then put the real lap length / start point in
   `AMS_sim_lap.h` (`SIM_LAP_LENGTH_M`, `SIM_TRACK_LAT/LON_UDEG` are placeholders).
7. Later: balancing (D.3.5.6), SOC, power sign (IVT-S as mounted; the GUI and
   the simulation use negative = discharging, so POWER shows negative kW).
8. ~~USB recovery~~ ✅ 2026-11-28 as "USB mode" without the display
   (learning 19). Works on the board 2026-11-28 (recordings copied by USB);
   remaining checks in README "USB mode".
9. Later: a web viewer for the FK1 CSVs (AMS Telemetry Studio reads only its
   own CSV names; FK1_Telemetry writes gps / adc / bms / inverter / ivt).
10. Before any CubeMX regeneration: install X-CUBE-TOUCHGFX 4.27.0 (section 3).
11. Boot animation (merged into `main` 2026-12-06, user request): user checks
    it on the board (smoothness, 4.2 s). **Open regulation
    point:** D.7.2.5 says the voltage display shows the pack voltage
    *always*; during the 4.2 s splash at power-on it does not (user chose
    "always complete"). Review before scrutineering (option: pack voltage
    footer on the splash).

See also "Pending decisions" in [`README.md`](README.md).
