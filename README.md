# FK1_repo — bike firmware + dashboard for the FK1 track day

Firmware for the **STM32F469I-DISCO** of the MotoStudent Electric bike, for
the test ride at **Circuito FK1** (Villaverde de Medina, Valladolid). One
image with:

* the **TouchGFX dashboard** of `Test_Lunes` (renamed), now fed by the real
  firmware — 5 pages (RIDE, BATTERY, POWERTRAIN, MAX, FILES), button navigation (blue PA0 or Aux PG14), REC indicator
  ([`TouchGFX/docs/README.md`](TouchGFX/docs/README.md));
* from **AMS_GitHub** (`isabellenhute_can` @ `d8229fe` + the Sevcon heatsink
  commit `957d9c1` + the TPDO4 7-byte fix of `dev` @ `763c51c`): CAN2 reception (Sevcon inverter; the IVT-S code is kept
  but **the bike has no IVT-S**, nothing on screen uses it), GPS, SD binary
  logger, Data Broker, BMS task (LTC6813), 12 V ADC, button handling (PA0 + PG14),
  **USB mode** (the PC reads the microSD on CN13, works without the display);
* the **2025 BMS configuration** of **ProgramaAlcañiz_2025** (the board that is
  on the bike): same SPI2 pins, 5 NTCs, safety output **BMS_OK on PG10**.

Circuit notes for the ride (layout, length, corners — to be filled in):
[`docs/circuit/FK1.md`](docs/circuit/FK1.md).

The original projects were only read, never modified; every change is in the
copies here.

## Status

| | |
|---|---|
| Builds | ARM image with `gcc/Makefile` and with **STM32CubeIDE (headless, Debug)**: 0 errors, 0 warnings. Simulator: 0 warnings |
| Memory | RAM 45.4 %, internal flash 15.1 %, QSPI 1.3 MB = 7.9 % (splash images; ≤ 80 % budget, gcc build 2026-12-07) |
| Host tests | 453 Ceedling tests + 138 dashboard checks (`TouchGFX/tools/gui_host_tests.sh`), all pass (2026-12-07) |
| Dashboard | Checked in the simulator with demo data (screenshots in `TouchGFX/docs/img/`); 4.2 s boot animation of the team logo before it (`TouchGFX/docs/README.md`) |
| **On the board (2026-12-03)** | Works (user): BMS (LTC6813), CAN with the real Sevcon Gen4, real GPS module on USART6, USB mode, SD recording, dashboard, Aux button PG14 |
| **Not reported yet** | Blue button PA0, frame rate (scope), BMS_OK on PG10 opening when a balance lead / NTC is disconnected, NTC positions |

## Where each part comes from

| Part | Source | Changes in the copy |
|---|---|---|
| TouchGFX project, `gui/`, assets, TBS | `Test_Lunes` | Renamed to `Testing_FK1`; `gui/` adapted (below) |
| `Core/Src|Inc/{Algorithms,Drivers_Custom,Middleware}`, `Core/Inc/AMS_*.h`, `Drivers_Vendor/` | `AMS_GitHub` @ `d8229fe` (87 files) | See next table |
| BMS register config, SPI pins, NTC table, safety limits, PG10 logic | `ProgramaAlcañiz_2025` (`spi_stm32f4.c`, `bms_hardware.c`) | Already ported into AMS `AMS_bms_driver.c` (same CFGA/CFGB, same NTC table — checked); NTC map and safety logic below |
| CubeMX peripherals | `AMS_config.ioc` keys copied into `Testing_FK1.ioc` | ADC1 reduced to 3 ranks; PLLQ 4 → 8 |
| Tests | `AMS_GitHub/test` (27 files) | Adapted to the trimmed modules; `test_AMS_bms_safety_output.c` new |

Changes made to the AMS copies:

| File(s) | Change |
|---|---|
| `AMS_BmsConfig.h`, `AMS_bms_config.c` | **5 pack NTCs on IC 0: GPIO1, 2, 6, 7, 8** (aux 0, 1, 6, 7, 8). The 2025 code read `{0,1,5,6,7}`: aux 5 is Vref2, fixed to GPIO8. No balance / critical NTC (read as "no data"). Safety limits of 2025 |
| `AMS_bms_safety_output.c/.h` (**new**, pure, tested) | Decision for BMS_OK / CHARGE_OK (below) |
| `AMS_BMS_Task.c/.h` | Drives BMS_OK / CHARGE_OK every cycle (also when a read fails); `b_BMS_IsSafetyOutputOk()`; fault bits `BMS_FAULT_CELL_TEMP`, `BMS_FAULT_SAFETY_OPEN` |
| `AMS_bms_safety_algorithms.h` | Fault-flag thresholds = 2025 limits (2.70 / 4.30 V) |
| `AMS_bms_calc.c` | Missing NTC roles stored as the sentinel, not 0 °C |
| `AMS_log_format.h`, `AMS_log_payloads.c` | BMS record keeps 10 NTC slots (5 real + 5 sentinel): same 80-byte layout, the AMS log decoder still works |
| `AMS_io_driver.c/.h` | Tables trimmed: inputs blue user button PA0 (AMS row, CubeMX label `USER_BUTTON`) and Aux button PG14; outputs BMS_OK PG10, CHARGE_OK PG11 |
| `AMS_Algorithms_Task.c` | No LED / pump. Blue (PA0) and Aux (PG14) buttons do the same, each with its own press classifier: short = next page (`AMS_UiEvents`), hold 1 s = SD recording on / off |
| `AMS_UiEvents.c/.h` (**new**) | Button events and REC request for the GUI |
| `AMS_Logger_Task.c/.h` | No LED manager; getters for write errors / dropped records; **list of the log files** on the card for the FILES page (`vd_Logger_GetFileList`) and the FAT time from the GPS (`ui32_Logger_GetFatTime`) |
| `AMS_log_file_list.c/.h` (**new**, pure, tested) | File list of the FILES page: reads the `.bin` names, newest first, duration from the FAT time or estimated from the size |
| `AMS_SD_driver.c/.h` | + root folder listing (`b_SD_Card_OpenRootDir`, `b_SD_Card_ReadDirEntry`, `vd_SD_Card_CloseDir`) |
| `FATFS/App/fatfs.c` (USER CODE) | `get_fattime()` = GPS UTC while the GPS is fresh (`ui32_Logger_GetFatTime()`), was 0: files now have a real modification date / time |
| `AMS_ADC_Task.c`, `AMS_adc_driver.c/.h`, `AMS_DataTypes.h` | ADC1 only: 12 V (PB1), MCU temperature, VREFINT |
| `AMS_Console.c/.h` | No LiveLink: lines go straight to USART3 |
| `AMS_DataBroker.c/.h` | `b_Broker_TryGet_AllData()`: non-blocking read for the GUI |
| `AMS_task_config.h` | ADC, SD, CAN, GPS, **BMS = 1**; `FEATURE_SIM_DATA_ENABLE` (bench simulation, 0); `GPS_UART_SELECT` (6 = GPS module, 3 = PC emulator) |
| `AMS_sim_lap.c/.h`, `AMS_Sim_Task.c/.h` (from AMS history, adapted) | Bench simulation: an FK1 lap with powertrain, battery, GPS, 12 V (section below) |
| `AMS_sevcon_parser.c`, `AMS_CanConfig.h`, `AMS_DataStructs.h` (AMS `957d9c1` + `763c51c`, real Gen4 2026-12-03) | TPDO4 is **7 bytes**: byte 6 = **heatsink temperature** (`0x5100 4`, int8 whole °C → `i32_heatsink_temp_cC`); every TPDO must have its exact length (8, 8, 8, 7) or it is `BAD_DLC`; TPDO3 battery current = `0x5100 2` |
| `AMS_sim_can.c/.h` (**new**, pure, tested) | Builds the Sevcon / IVT-S frames for the simulation (inverse of the parsers; TPDO4 with 7 bytes like the Gen4) |
| `AMS_CAN_Task.c/.h` | **Every received frame goes to the SD** (record 0x10, raw); `vd_CAN_Task_InitNoBus()` and `b_CAN_RxQueue_Post()` for the simulation |
| `AMS_Version.h` | `FW_BUILD_FLAG_SIM_DATA` in the file header of every SD file made in simulation |
| `AMS_Recovery_Mode.c/.h`, `AMS_recovery.c/.h`, `AMS_sd_block.c/.h`, `USB_DEVICE/`, ST USB Device Library | USB mode (section below). PLLSAI 192 / P 4 (PLLM 8 here); no TIM tick change (TIM6 already at 4); MSC inquiry "FK1 Dash SD" |
| `AMS_io_driver.c/.h` (again) | + outputs `IO_OUT_LED_GREEN/ORANGE/RED/BLUE` (Discovery LD1–LD4, active LOW), only the USB mode drives them |

Not copied (not needed now): LiveLink, coolant pump, LED manager, LED_BLINK,
contactor inputs, coolant / suspension ADC, COBS / link framing.

## Hardware (pins)

| Function | Pins | Peripheral |
|---|---|---|
| CAN (inverter + IVT-S) | PB12 RX, PB13 TX | CAN2, 500 kbit/s, RX FIFO0 IRQ |
| GPS | PC6 TX, PC7 RX | USART6 115200, DMA2 Stream1 (`GPS_UART_SELECT 6`, default) |
| SD card | PC8–PC12, PD2, card detect PG2 | SDIO 4-bit, 7.5 MHz, DMA2 Stream3 / 6, FatFs |
| BMS (2 × LTC6813) | PD3 SCK, PB14 MISO, PB15 MOSI, CS PH6 | SPI2, mode 3, 703 kbit/s (same as 2025) |
| **BMS_OK** / CHARGE_OK | **PG10** / PG11 | GPIO out, push-pull, LOW at reset |
| Blue user button B1 | PA0 | GPIO in, no pull (external pull-down on the board), active HIGH |
| Aux button | PG14 | GPIO in, pull-up, active LOW |
| 12 V battery | PB1 (ADC1_IN9) | ADC1 + TIM2 at 40 Hz, DMA2 Stream0 |
| Console (`AMS_LOG`, **off**: `AMS_CONSOLE_ENABLE 0` in `AMS_log.h`) | PB10 / PB11 | USART3 = ST-LINK virtual COM port, 115200; global interrupt on (priority 5). With `GPS_UART_SELECT 3` it is also the GPS input (bench: NMEA from a GPS emulator on the PC, interrupt reception) |
| USB mode (CN13, micro-USB OTG FS) | PA9 VBUS, PA10 ID, PA11 DM, PA12 DP; PB2 = STMPS2151 enable, **always LOW** (CN13 never gives 5 V) | USB OTG FS device, MSC, IRQ priority 5; only in USB mode |
| LEDs LD1–LD4 | PG6 green, PD4 orange, PD5 red, PK3 blue (active LOW) | USB mode status; red also = stack overflow |
| Display, SDRAM, QSPI, touch | as the ST TouchGFX board template | LTDC/DSI, FMC, QUADSPI, I2C1 |

Debug pins of the TouchGFX template (PA1, PA2, PA6, PG12) are unchanged.
Clocks: 180 MHz; only change vs Test_Lunes: PLLQ = 8 → SDIO 45 MHz (as AMS).

## Tasks (FreeRTOS, created by CubeMX in `main.c`)

| Task | Stack | Body (`main.c` USER CODE) | Does |
|---|---|---|---|
| `defaultTask` | 512 × 4 | `AMS_Algorithms_Task` (10 ms) | Battery stats, telemetry, buttons, REC toggle |
| `TouchGFXTask` | 4096 × 4 | TouchGFX | Dashboard; reads the firmware at 20 Hz (never blocks) |
| `Task_ADC` | 256 × 4 | `AMS_ADC_Task` | 12 V, MCU temperature |
| `Task_SD_Card` | 512 × 4 | `AMS_Logger_Task` | SD binary log (`YYYYMMDD_HHMMSS.bin`) |
| `Task_CAN` | 256 × 4 | `AMS_CAN_Task` | Sevcon TPDO1..4 (IVT-S decoding kept, not fitted) |
| `GPS_Task` | 512 × 4 | `AMS_GPS_Task` | NMEA RMC |
| `Task_BMS` | 1024 × 4 | `AMS_BMS_Task` (100 ms fixed rate, `osDelayUntil`; a read takes ~8 ms) | LTC6813, NTCs, **BMS_OK / CHARGE_OK** |
| `Task_Sim` (USER CODE, only with `FEATURE_SIM_DATA_ENABLE 1`) | 512 × 4 | `AMS_Sim_Task` (10 ms) | Invented session; ADC, GPS and BMS tasks exit, CAN task runs without CAN2 |

## BMS safety output (BMS_OK PG10, CHARGE_OK PG11)

HIGH = OK, LOW = open the BMS relay. Same limits and times as the 2025 code,
made **fail-safe** (MotoStudent D.4.7.5 / D.4.7.7 / D.4.7.8, D.3.5.4):

| | 2025 code | Testing_FK1 |
|---|---|---|
| At power-on | HIGH before any measurement | **LOW** until the first sample read OK with no fault |
| Cell voltage fault | any cell < 2.70 V or > 4.30 V for 8 s | same |
| Temperature fault | hottest NTC > 60 °C for 20 s | same, and **an NTC in error (open / short) counts as a fault** |
| LTC6813 read fails (PEC / no answer) | not detected (a dead link only tripped via 0xFFFF codes) | **counts as a voltage fault** (8 s) |
| After a trip | HIGH again with the first good sample | same (not latched) |
| CHARGE_OK | same level as BMS_OK | same |
| Task disabled / crash | — | stays LOW (driven LOW at boot; stack-overflow hook drives it LOW) |

The dashboard shows it: **BMS chip red** and **BMS OK (PG10): OPEN** on the
BATTERY page.

## Buttons and SD recording

The blue user button (PA0) and the Aux button (PG14) do the same thing.

* **Short press** (< 1 s) → next dashboard page.
* **Hold 1 s** → start / stop recording. REC chip **red** = recording;
  **amber blinking** = requested but the logger is not running (no / bad card).
* Recording is off at power-on. One file per recording, named with the GPS
  date / time in **UTC** (`session_NNN.bin` without GPS time). The FAT
  modification time of the file is also the GPS UTC (`get_fattime()`, since
  2026-12-06, only while the GPS data is fresh; 0 = no time). Page 5
  **FILES** lists the newest 8 files on the card (folder read at power-on
  and at every recording start), in local time. Format: AMS
  `docs/architecture` (log format v3, unchanged).
* What goes in the file: GPS (every RMC), ADC (4 Hz), BMS (10 Hz since 2026-11-28, 4 Hz before), **every CAN
  frame** (Sevcon + IVT-S, ~260 frames/s, `LOG_CAN_FRAMES_ENABLE`), logger
  stats. Rates: `Core/Inc/AMS_LogConfig.h`. About 6 KB/s, ~21 MB per hour.
* **Time base:** every record carries the FreeRTOS tick (1 ms since boot)
  of the moment its task wrote it (`b_Logger_WriteEvent` →
  `xTaskGetTickCount()`). GPS, BMS, ADC and CAN therefore share one clock
  and line up in the viewer. The order of records in the file only says
  which task wrote first. The GPS appears first because it delivers every
  100 ms from the start, while the BMS starts after its first LTC6813
  read. A GPS record is stamped when the NMEA sentence is parsed, a few tens
  of ms after the fix it describes.
* **To CSV:** [`tools/FK1_Telemetry`](tools/FK1_Telemetry/README.md):
  `python3 main.py -i FILE.bin` writes one CSV per record type (gps, adc,
  bms, inverter, ivt, can_raw, …).
* **In the browser:** [`tools/FK1_Viewer`](tools/FK1_Viewer/README.md):
  `python3 run.py` → http://localhost:8050. Upload a `.bin` and it is decoded
  into `logs/<date>/` with every CSV. Charts with shared zoom: map, speed,
  rpm, torque, Id/Iq, Ud/Uq, battery, cells, temperatures. Works offline.
* Recordings go in `logs/` (git-ignored).

## USB mode — read the microSD from the PC (no card reader)

The board shows up on the PC as a **USB drive** ("FK1 Dash SD") on **CN13**
(micro-USB OTG FS, next to the ST-LINK connector). It is USB *device* mode
(Mass Storage), the same as AMS "USB recovery mode".

| Action | How | LEDs |
|---|---|---|
| Enter | Hold **PA0** (blue) **or PG14** (Aux) for **3 s at power-on**, then release | Orange while held. Released before 3 s → normal boot |
| In USB mode | Plug CN13 into the PC. **The screen stays black** (the display is never initialised) | **Blue** blinking = USB mode · **green** = the PC configured the drive · **orange** = read / write · **red** = no card / card or clock error |
| Exit | **Eject the drive on the PC**, then hold PA0 or PG14 for 3 s again | Reset → normal boot |

* Works **even if the display does not start**: the check runs in `main.c`
  USER CODE SysInit, right after `MX_GPIO_Init()` and before DSI / LTDC /
  SDRAM / QSPI / TouchGFX and FreeRTOS. Not pressed: one pin read, no delay.
* **The bike can't drive in USB mode**: BMS_OK / CHARGE_OK stay LOW; no
  task, logger or FatFs runs, only the PC touches the card.
* The press held since power-on doesn't count for exit (a new press is
  needed); pulling the cable doesn't exit.
* Card must be **FAT32**: don't format it from Windows if it is > 32 GB
  (Windows makes exFAT, which this FatFs can't mount).
* Clocks: USB needs exactly 48 MHz on CK48, shared with the SDIO. Only in USB
  mode CK48 moves from PLLQ (45 MHz) to PLLSAI P = 1 MHz × 192 / 4 = 48 MHz:
  PLLSAI is free because the LTDC (its normal user) is not started. SD at
  48 / 6 = 8 MHz there (7.5 MHz in normal mode). The `.ioc` keeps USB at
  45 MHz (red in CubeMX **on purpose**, don't let CubeMX "fix" it: it drops
  SYSCLK to 72 MHz).
* Code: `Middleware/AMS_Recovery_Mode.c` (steps), `Algorithms/AMS_recovery.c`
  (pure: 3 s hold, LED pattern, tested), `Drivers_Custom/AMS_sd_block.c`
  (sector read / write by polling: the MSC callbacks run inside the OTG
  interrupt), `USB_DEVICE/` (CubeMX MSC; `MX_USB_DEVICE_Init()` in
  `StartDefaultTask` is a no-op unless USB mode allowed it). Background:
  AMS_GitHub `docs/architecture/USB_Recovery_Mode.md`.
* **On the board (2026-11-28, user):** enters USB mode, the PC shows the
  drive, two `.bin` recordings copied to the PC and decoded by FK1_Telemetry
  with nothing lost (continuous `seq`). Still to check (AMS Board_Tests §G):
  0 V on CN13 VBUS without a cable; SHA-256 against a card-reader copy;
  writing from the PC; exit with a new 3 s press; no card inserted.

## Simulated data (bench only)

To see the whole dashboard move and to test the SD → CSV chain with nothing
connected: in `Core/Inc/AMS_task_config.h` set

```c
#define FEATURE_SIM_DATA_ENABLE  1   /* NEVER 1 on the bike */
```

build and flash. Then `AMS_Sim_Task` invents a session (`AMS_sim_lap.c`):
laps of ~2 km near Circuito FK1 between 60 and 125 km/h, throttle and regen,
Sevcon TPDO1–4 and IVT-S frames (posted into the real CAN task, so parsers,
Broker and SD log are the real code), 28 cells and 5 NTCs, 12 V, GPS with fix.

* **Amber SIM chip** in the header, `[SIM] SIMULATED DATA …` on the console.
* **BMS_OK / CHARGE_OK stay LOW** (the BMS task does not run): the BMS chip is
  red and BATTERY shows the safety loop open. On purpose: invented data never
  close the safety loop.
* SD files are named `20260101_HHMMSS.bin` (simulated GPS date) and carry
  `FW_BUILD_FLAG_SIM_DATA` in their header: the CSV tool prints a SIMULATED
  DATA warning and `file_header.csv` has `sim_data = 1`.
* Set it back to 0 and reflash before the bike.

## Versioning

[Semantic Versioning](https://semver.org): `MAJOR.MINOR.PATCH`, one version
for the whole repo (firmware, dashboard and `tools/FK1_Viewer` go together).
Current version and history: [`CHANGELOG.md`](CHANGELOG.md).

* **MAJOR**: a change that breaks what the bike, the SD files or the viewer
  expect: SD log format, CAN / pin assignments, dropping a page or a feature.
* **MINOR**: something new that keeps the rest working: a page, a channel,
  a viewer view.
* **PATCH**: a fix or a tweak (colours, limits, labels) with nothing new.

The version lives in `Core/Inc/AMS_Version.h` (shown on the boot splash and
written in every SD file header, so each recording says which firmware made
it) and in `tools/FK1_Viewer/pyproject.toml`. To release:

1. Change both to the new version and add its section to `CHANGELOG.md`.
2. Build and flash (the splash shows the new number).
3. Commit `chore(release): vX.Y.Z`, tag it `git tag -a vX.Y.Z -m "vX.Y.Z"`,
   push with `git push origin main --tags`.

## Build, flash, test

* **STM32CubeIDE**: *File → Import → Existing Projects into Workspace* →
  `C:\TouchGFXProjects\FK1_repo\STM32CubeIDE`. Build Debug.
* **Flashing needs the QSPI external loader** (fonts and texts are in the
  QSPI flash): in the CubeIDE debug configuration, *Debugger → External
  loaders → Add* `N25Q128A_STM32F469I-DISCO`. Without it you get garbage text
  or a hard fault. Easier: TouchGFX Designer **Run Target**, or STM32CubeProgrammer
  with `TouchGFX/build/bin/target.hex` and that loader.
* **Command line**: `TouchGFX/tools/build_target.sh` (ARM, gcc/Makefile) and
  `TouchGFX/tools/build_simulator.sh` (PC simulator, demo data), inside
  `C:\TouchGFX\4.27.0\env\MinGW\msys\1.0\bin\bash.exe`.
* **Host tests** (WSL, Ceedling 1.0.1): `ceedling test:all` in the project root.
  SD log decoder: `python3 -m pytest -q` in `tools/FK1_Telemetry`.
  Dashboard helpers (formats, alerts, themes): `TouchGFX/tools/gui_host_tests.sh`.
* **Console**: ST-LINK virtual COM port, 115200 8N1 (`AMS_LOG` lines, Debug).

## Regenerating code — read before opening CubeMX

* **Install the CubeMX pack X-CUBE-TOUCHGFX 4.27.0 first** (*Help → Manage
  embedded software packages*). Without it CubeMX drops TouchGFX from the
  project: it deletes `#include "app_touchgfx.h"`, `MX_TouchGFX_Init()` and
  `MX_TouchGFX_PreOSInit()` from `main.c` (outside USER CODE) and the TouchGFX
  files from `.project` / `.cproject`. (This project was generated without the
  pack and those lines were put back by hand.)
* After a CubeMX generation, check that `STM32CubeIDE/.project` still links
  `Core/Src/{Algorithms,Drivers_Custom,Middleware}`, `Drivers_Vendor`, `FATFS`,
  `Middlewares/Third_Party/FatFs/src`, `USB_DEVICE/{App,Target}`, the USB
  Device Library (`Core/Src`, `Class/MSC/Src`) and the HAL `pcd`, `pcd_ex`,
  `ll_usb` files, and that `.cproject` has the include
  paths `Core/Inc/Middleware`, `Drivers_Vendor/LTC681x_LTC6813`,
  `Drivers_Vendor/dwt_delay`, `FATFS/App`, `FATFS/Target`,
  `Middlewares/Third_Party/FatFs/src`, `USB_DEVICE/App`, `USB_DEVICE/Target`
  and the USB library `Core/Inc`, `Class/MSC/Inc`. Then run `tgfx.exe generate`.
* Hand-written code in generated files lives only in USER CODE blocks
  (`main.c`: includes, USB-mode check in SysInit, SDIO DMA handles, init
  order, CAN callbacks, task bodies; `usb_device.c`: init guard;
  `usbd_conf.c`: CK48 mux back to PLLSAIP; `usbd_storage_if.c`: MSC → SD; `stm32f4xx_hal_msp.c`: SDIO DMA; `stm32f4xx_it.c`: SDIO DMA IRQs;
  `freertos.c`: stack-overflow hook).

## Pending decisions

1. **Overvoltage limit 4.30 V** (2025) is above the absolute maximum of the
   BAK 50D2 cell (4.25 V, D.3.5.5). Which cell is in the 2025 pack? Lower it?
2. **NTC wiring**: GPIO1, 2, 6, 7, 8 of IC 0 assumed (GPIO8 instead of the
   2025 Vref2 bug). Confirm on the bike: warm each NTC, watch its tile move.
   An open NTC now opens BMS_OK after 20 s.
3. **Cell balancing** (D.3.5.6): none, as in 2025.
4. **SOC**: placeholder `--` (no IVT-S charge counter on this bike).
5. **Battery current / power sign** (Sevcon TPDO3): discharge > 0 assumed;
   check it on the first run (POWER should be positive when accelerating).
6. Dashboard thresholds marked as assumption in `DashboardLimits.hpp`.
7. Next AMS features when needed: LiveLink, pump, LED_BLINK (D.7.1), contactor
   inputs. (USB recovery is done: "USB mode", works without the display.)

The Sevcon emulator (`tools/SEVCON_CAN_emulator` in AMS, `3084c27`) sends
the heatsink temperature in TPDO4 (7 bytes, int8 °C) like the real Gen4, so
on the bench SEVCON shows its slider value.
