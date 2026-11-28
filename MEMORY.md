# MEMORY.md — Testing_FK1 (bike firmware + dashboard for the FK1 track day)

Project memory for agents and people. Read it before working here; update it
after every change (state, learnings, next steps). Project overview:
[`README.md`](README.md).

## 1. Current state (2026-11-28)

* **What:** one STM32F469I-DISCO image for the test ride at Circuito FK1 =
  dashboard of `Test_Lunes` + AMS_GitHub firmware subset (CAN, GPS, SD
  logger, Broker, BMS, 12 V ADC, blue PA0 + Aux PG14 buttons) + 2025 BMS config
  (ProgramaAlcañiz_2025: SPI2 pins, 5 NTCs, BMS_OK PG10). Location
  `C:\TouchGFXProjects\Testing_FK1` (symlink `~/workdir/Testing_FK1` in WSL).
* **Verified:** gcc/Makefile ARM build and STM32CubeIDE headless Debug build
  (0 errors, 0 warnings); simulator (0 warnings) + screenshots of the 5 pages;
  388 Ceedling tests pass (2026-11-28); RAM 41.9 %, flash 14.4 %, heap 70.6 %.
* **2026-11-28:** GPS UART selectable (`GPS_UART_SELECT`, **set to 3 = PC
  emulator on the bench right now: put 6 back before the ride**; user also
  set `FEATURE_SIM_DATA_ENABLE 1` on 2026-11-28 and wants both kept for now); console
  off (`AMS_CONSOLE_ENABLE 0`); `defaultTask` / `GPS_Task` stacks 512;
  Sevcon heatsink (AMS `957d9c1`) ported; no IVT-S on screen; RIDE speed =
  GPS; new MAX page (extremes since power-on); 180° screen. Committed 2026-11-28.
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
* **Not verified:** CAN, GPS, SD, LTC6813, PG10, PA0 / PG14 buttons on the
  board, frame rate; a real SIM recording decoded by FK1_Telemetry.
* **Git:** branch `main`, remote `origin` = private GitHub repo
  `EnekoJL/Testing_FK1`. Commits 2026-11-27: `da6a5a5` initial, `87e5877`
  blue button PA0, `23869d2` SIM mode + CAN on SD + FK1_Telemetry (all
  pushed). Commit / push only when the user says so.
* **Board right now (end of 2026-11-27):** flashed with the **SIM image**
  (`FEATURE_SIM_DATA_ENABLE 1`), while the code in git has 0. Reflash a
  normal build before anything real (bike, CAN, BMS).

## 2. Rules from the user

* Talk to the user in Spanish, short and concrete. Code, comments, on-screen
  texts and docs in English.
* Propose a short plan and **wait for the OK** before implementing.
* **Never modify the originals** (`AMS_GitHub`, `ProgramaAlcañiz_2025`,
  `Test_Lunes`): copy, then adapt the copies here.
* AMS naming (type prefix + unit suffix), AMS layering (drivers / pure
  algorithms / tasks / Broker), no dynamic memory, fixed point.
* Dashboard: display only (B.10.2.1); stale → `---` (D.7.2.4); 60 fps target.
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

## 5. Next steps / open decisions

Next steps (in order):

1. ~~Flash the board~~ ✅ 2026-11-27 (section 3). Optional: flash the CubeIDE
   Debug build to see the `AMS_LOG` info lines.
2. **NEXT (2026-11-28): first SD recording, SIM mode.** The user records a
   few minutes (hold a button 1 s → REC red; again 1 s to stop before power
   off), reads the microSD in a PC card reader (no USB mode, see 8) and gives
   the path of the `20260101_*.bin`. Then: `python3 main.py -i <bin>` in
   `tools/FK1_Telemetry`; check the summary (`sim_data = 1`, no lost records,
   ~260 CAN frames/s, GPS 10 Hz, ADC / BMS 4 Hz) and plot a few channels
   (speed, rpm, pack V, cell min / max). If records are lost at ~6 KB/s:
   lower the CAN load (`LOG_CAN_FRAMES_ENABLE`, or decimate per ID) or raise
   `LOG_NUM_BLOCKS` (16 KB pool now). Afterwards reflash with SIM 0.
3. **Bench test, one subsystem at a time** (normal build, SIM 0):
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
8. Later, if wanted: **USB recovery (SD as a USB drive on CN13, device mode,
   not host)**. Not ported because it needs exactly 48 MHz on CK48: now
   PLLQ = 8 gives 45 MHz (fine for SDIO, not for USB), and AMS takes 48 MHz
   from PLLSAI, which here drives the display (LTDC 60 MHz from PLLSAI
   VCO 360 / R 3). A plan: PLLSAIN 384, P = 8 → 48 MHz, display at 64 or
   48 MHz → test the screen; SDIO clock changes too. Until then: card reader.
9. Later: a web viewer for the FK1 CSVs (AMS Telemetry Studio reads only its
   own CSV names; FK1_Telemetry writes gps / adc / bms / inverter / ivt).
10. Before any CubeMX regeneration: install X-CUBE-TOUCHGFX 4.27.0 (section 3).

See also "Pending decisions" in [`README.md`](README.md).
