# MEMORY.md — Testing_FK1 (bike firmware + dashboard for the FK1 track day)

Project memory for agents and people. Read it before working here; update it
after every change (state, learnings, next steps). Project overview:
[`README.md`](README.md).

## 1. Current state (2026-11-27)

* **What:** one STM32F469I-DISCO image for the test ride at Circuito FK1 =
  dashboard of `Test_Lunes` + AMS_GitHub firmware subset (CAN, GPS, SD
  logger, Broker, BMS, 12 V ADC, blue PA0 + Aux PG14 buttons) + 2025 BMS config
  (ProgramaAlcañiz_2025: SPI2 pins, 5 NTCs, BMS_OK PG10). Location
  `C:\TouchGFXProjects\Testing_FK1` (symlink `~/workdir/Testing_FK1` in WSL).
* **Verified:** gcc/Makefile ARM build and STM32CubeIDE headless Debug build
  (0 errors, 0 warnings); simulator (0 warnings) + screenshots of the 4 pages;
  356 Ceedling tests pass; memory budget RAM 40.4 %, flash 16.7 %, heap 62 %.
* **On the board (2026-11-27):** flashed (STM32CubeProgrammer CLI, see
  section 3), boots, dashboard shows. VCP: only the two BMS PEC warnings (no
  BMS board on the bench). Blue button PA0 added the same day (it was dropped
  when the IO table was trimmed): short = next page, 1 s = REC, same as PG14.
* **Not verified:** CAN, GPS, SD, LTC6813, PG10, PA0 / PG14 buttons on the
  board, frame rate.
* **Git:** branch `main`, remote `origin` = private GitHub repo
  `EnekoJL/Testing_FK1` (initial commit 2026-11-27). Commit / push only when
  the user says so.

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

## 5. Next steps / open decisions

Next steps (in order):

1. ~~Flash the board~~ ✅ 2026-11-27 (section 3). Optional: flash the CubeIDE
   Debug build to see the `AMS_LOG` info lines.
2. **Bench test, one subsystem at a time**:
   * screen and 60 fps (scope on `RENDER_TIME` PA6 / `FRAME_RATE` PA1);
   * blue button PA0 and Aux button PG14: short press changes page, 1 s hold
     starts / stops REC;
   * SD: record, then decode the file with the AMS decoder;
   * GPS: fix, time and position on the SYSTEM page;
   * CAN2 500k with the Sevcon and the IVT-S: POWERTRAIN page live, no lost
     frames;
   * BMS: 28 cells and 5 NTCs plausible, PEC errors 0, PG10 goes HIGH after the
     first good read and LOW when a balance lead or NTC is disconnected
     (8 s / 20 s).
3. **NTC wiring on the bike**: heat each NTC and check which tile moves
   (an open NTC opens PG10 after 20 s).
4. **Decide the OV limit**: 4.30 V (2025) vs cell max 4.25 V (D.3.5.5): which
   cell is in the 2025 pack?
5. **Circuit data** from the user → fill [`docs/circuit/FK1.md`](docs/circuit/FK1.md)
   and `docs/circuit/img/`.
6. Later: balancing (D.3.5.6), SOC, power sign (IVT-S as mounted).
7. Before any CubeMX regeneration: install X-CUBE-TOUCHGFX 4.27.0 (section 3).

See also "Pending decisions" in [`README.md`](README.md).
