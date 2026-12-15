# MEMORY.md — Testing_FK1 (bike firmware + dashboard for the FK1 track day)

Project memory for agents and people. Read it before working here; update it
after every change (state, learnings, next steps). Project overview:
[`README.md`](README.md).

## 0. FK1_repo (2026-12-11)

* The project is now **FK1_repo**: folder `C:\TouchGFXProjects\FK1_repo`
  (WSL symlink `~/workdir/FK1_repo`), GitHub `EnekoJL/FK1_repo` (origin).
  The old repo `EnekoJL/Testing_FK1` keeps the history up to `9f3b678` and is
  no longer pushed to. Project files keep the name `Testing_FK1`
  (`.ioc`, `.touchgfx`, CubeIDE project `Testing_FK1/Debug`): renaming them
  means regenerating, not worth it.
* **SemVer for the viewer only** (user, 2026-12-11: "solo lo quiero para el
  viewer, el programa en C no cambia"): `tools/FK1_Viewer/pyproject.toml`,
  tag `vX.Y.Z`, `CHANGELOG.md`. Firmware `FW_VERSION` (`Core/Inc/AMS_Version.h`)
  is never bumped for viewer releases; it mirrors the AMS_GitHub `dev` version
  with the same fixes: 0.3.0 → **0.3.1** on 2026-12-14 (user asked, GPS DMA + re-arm
  fixes, = AMS v0.3.1). No git tag for it here (the `vX.Y.Z` tags are the viewer's).

* **End of 2026-12-11 (eve of the ride):** viewer v1.1.0 pushed (b461f5a):
  modo tele (key T, `?tv=150`), battery Ah / kWh (summary, lap tower, chart
  «Carga y energía gastadas», sessions table + day total), Contra rpm with
  Id / Iq targets and movable / full-screen charts. Firmware unchanged
  (0.3.0, SIM 0, GPS UART 6); `target.hex` rebuilt, 0 warnings. Google Doc
  «AMS_FK1 test plan» updated the same night (viewer from GitHub, Ah of the
  charger vs the viewer, saturation 80-90 % as an alternative to Sat100).
  Ride plan for T1: straight, crown 72, `100_100`, reference L60 sat 40 %;
  then change only the saturation. Offered, not done: Id oscillation and mean
  Nm/A per pull in Contra rpm; a cleaner apparent Lq.

* **Current-loop gains in the DCFs (read 2026-12-12):** all 6 FK1_12/26 DCFs (Drive =
  `C:\Z-Eneko\CFD_Sevcon\fk1`, same sizes), the 4 in `data/originals/FK1` and
  Motorland_Carrera2 are equal: Kp q 4641subD 0x0200 = 2.0 (8.8; default 89.6),
  Ki q 4641subF 0x4000 = 0.5 (1.15; default 0.867), Kp d 4641sub21 0x0133 = 1.2,
  Ki d 4641sub22 0x2666 = 0.3 (d = 0.6 × q, same Ki/Kp 0.25); `Primer_mapa_fk1` had d = 0
  (= same as q). 4650sub1 = 0: gains NOT decoupled (bit 4), NO gain scheduling (bit 5).
  Ls 4641subA 0x03EF = 60.02 µH (-8.24), floor 4641sub2B 40 %. The DCF does not say whether
  Ls scales the PI gains or only feeds FW / Id min (-Ke/(√3·Ls) = -276 A); open, ask Sevcon
  or trace. Sevcon helper (Step 4): auto Ls/Ke only if NVM value = 0, Iq > 12.5 % Is max,
  we > 250 rad/s (npp 5 → 477 rpm) for 5 s; commissioned Ls = upper bound of on-line Ls.

* **Viewer «Corriente de estator Is» chart (user, 2026-12-12, not committed):** own panel
  `is` after `idq` (Is + new derived `inverter.is_target_A` dashed, slot 5), Is out of the
  Id / Iq panel, «Is ref / real» in the HUD, cache v5, layout.js inserts new panels next
  to their PANELS neighbour. CHANGELOG [Unreleased]. 63 pytest pass, JS tests pass.

* **Ride 2026-12-12 analysed (5 agents, same evening; reports in git-ignored
  `logs/analisis_2026-12-12/`, start with `RESUMEN.md`):** closed ~1.79 km circuit, 9 CAN
  sessions, 53 km, ~79 Ah (partial recharge ~6–13 Ah at lunch, not logged), best lap 91.0 s.
  Findings: Ls 20/60/100 changed nothing measurable (confounded with falling pack V; motor
  Lq ≈ 22 µH, Ld ≈ 13–15 µH; check 4641subA was applied); Im -100 limits top speed
  (~5060 rpm), -400 only used at low pack V (target ≤ -343 A); limits = 100 Nm then 35 kW
  mechanical. Data say crown 64 from 16:05 local (43.9 → 38.9 rpm per km/h upright; 41.4 was
  wrong) and throttle scaling 80 → 100 → 120 % (not in session.json). Anomalies: **51 s with
  no CAN frame at all while riding** (14-06 session, 15:07:24 local; `AutoBusOff = DISABLE`,
  cause open), cell 15 +18 % R and 2.889 V at 510 A (Sevcon cutback below ~85 V), Id ripple
  ∝ rpm with Is peaks 631 A, Ud ≠ 0 at no load (encoder offset?), Sevcon Ibat is computed not
  measured, no IVT frames, GPS rows duplicated ~2.7×. 44.5 V on 12-14 = inverter power-off.
  User confirmed crown 64 for the last two sessions (session.json fixed). Afternoon setup was
  `fk1_100_40_-250` edited to 120 Nm / 40 kW + Im -400, **DCF not saved**; the data show the 4611
  map of 100 Nm / 35 kW still active (torque vs rpm identical to 14-11), demand 120 and Im -400
  applied. Open: read the DCF back from the Sevcon (4611/4615/4652). Summary doc for the team:
  Claude Doc «Rodada FK1 12-12-2026: resumen de pruebas»
  (https://claude.ai/artifact/U56MzuEHgjRmbMGykNdzPw); Google Doc copy in Drive «Rodada Diciembre»
  (`1bNKuARp9uqlsgDjLPhmaP7O3HJybFPqJ3UpU1dfkv7E`).
  Agent reports as Google Docs + zip of `logs/analisis_2026-12-12/` in Drive subfolder
  «Análisis rodada 12-12-2026» (`1JFongdN3eFisdNlbDWD6yHn3CHPtRgBt`).
* **2026-12-12 setups checked against the data (2026-12-13):** the 6 FK1_12/26 DCFs differ only
  in the 4611 map (35 / 40 / 100 kW) and Im min; throttle scaling is in none of them (2920sub1
  100 %, 2921sub1 83 % but its triggers 2931 = 0). Every 12-12 session ran the 4611 map of
  `fk1_100_35_-250` (measured torque / map = 1.000 above 4300 rpm, 0.889 against 40 kW). Torque
  demand at full throttle 80 Nm (12-00, 12-14), 100 (14-06…14-29), 120 (15-05, 15-21). Modulation
  ceiling (0.5 s median of |U|·√6/Vbat above 4300 rpm) 95 % in 12-00, ~100 % from 12-14. Im min
  shows only when the target Id clamps (-250, -100); -400 only bounded (≤ -343). Ls / sat can't be
  seen. session.json setups rewritten with notes; the two short sessions without CAN (13-52-45,
  14-59-21) deleted, their .bin kept in `logs/`. 12-10 sessions: < 3600 rpm, map not provable.
  New setup field `torque_cmd_Nm` («Par pedido a gas 100 %», user asked 2026-12-13):
  filled 80 / 100 / 120 on 12-12 and 100 on the two 12-10 sessions with a setup.
* **Ls test explained with the Sevcon PMAC helper (2026-12-13):** Ls (4641subA) has no visible
  role in our setup: FW is the mod-index voltage loop (4641sub19/1A), not an Ls formula; gain
  scheduling (4650sub1 bit 5) off; Im min is set by hand (4641sub3). Proof: with Ls 100 the
  helper's Id min = -Ke/(√3·Ls) would be -166 A, yet the target reached -249 (Im min -250); Id
  target vs rpm·101/Vbat equal within ±10 A for Ls 20/60/100. Helper numbers: psi = Ke/√3 =
  0.01656 Wb, T_max = √3·Ke·Npp·Is max = 161.5 Nm, Id min 20/60/100 µH = -828/-276/-166 A;
  real motor Lq ≈ 22 µH, Ld ≈ 14 µH (-psi/Ld ≈ -1180 A > Is max). Encoder: the active offset
  is 4630sub10 = -7.69° (4630sub4 = 0 in every DCF). Freewheel voltage angle atan(Ud/Uq) goes
  -4° (900 rpm) → +7.5° (4500 rpm), same in all sessions: fit -6.4° static error + 98 µs
  uncompensated latency (4630sub12/13 = 0). Open: read back 4641subA; Sevcon on latency.
  Summary for professor Alain: Claude Doc «FK1 – Prueba de inductancia Ls (rodada 12-12-2026)»
  (https://claude.ai/artifact/XBwvi4hYpj2R2H9BgAi1v8); Google Doc copy in Drive «Rodada Diciembre» /
  «Análisis rodada 12-12-2026» (`1fVtK6gUsbT1jF7Pj67QqDqO6lkQmkR_bxwe4c4WpLb4`), .docx in `logs/analisis_2026-12-12/`.
* **MotorLand estimate v2 (2026-12-13, agent; v1 withdrawn: its rider model capped upright
  accel at 3 m/s², data show 4.3–4.5):** FIM layout 5.077,65 m (user-confirmed, MotoStudent).
  Team plans (user): crowns 44 / 48 / 51; qualifying map 40–45 kW max, race map 30–35 kW max.
  Top speed is power-limited (CdA 0.57: 35 kW 166, 40 kW 174, 45 kW 181 km/h; 200 km/h needs
  ~60 kW). Results: crown 51 best (44 worst everywhere; 58/64 only ~2 s faster in qualifying).
  Quali 51 / 45 kW 156.9 s, ~19 Ah with out-lap, battery peak ~500 A (check fuse/contactor).
  Play-off 6 laps: 51 / 35 kW / lift 150 m → 16:16, 69.7 Ah, worst cell 2.84 V. Final 7 laps:
  full pace never finishes; 51 / 30 kW / lift 300 m → 19:54, 70.2 Ah, 2.86 V (BMS trips above
  ~73–74 Ah total). Model over-predicts Ah ~7 %. 12-12 day: 53.1 km, ~77.9 Ah out (66 net),
  146 Wh/km. Report `logs/analisis_2026-12-12/F_motorland/INFORME_MotorLand_v2.md` (+ docx,
  plots, simulator; v1 in `v1_sustituida/`). Google Doc of v2 in «Análisis rodada 12-12-2026»:
  `1JQ2ceARh4rm4nKvjgH2Y9jiP_eXEf_TTzSdfEBHQpgY` (v1 doc trashed). Unverified: 2023 winner pace.
* **Log backup in Drive (user, 2026-12-13):** `logs/` stays out of git (user decision: Drive
  only). Drive «Rodada Diciembre» / «Logs FK1 (SD)» (`1fTlpYFxCqiBwWNGytbu7dN2mlKdxZOqw`) holds
  one folder per session (10-12 and 12-12 rides + the 2 Gekko battery logs) with the SD `.bin`,
  `session.json` (bike setup) and `summary.txt`; CSVs are rebuilt from the `.bin`. The Drive
  connector refuses uploads over ~7 MB: the Gekko `.bin` (12 / 40 MB) are uploaded as `.bin.zip`.
  After a setup change in the viewer, re-upload that session's `session.json`.
* **GPS receiver setup (user, 2026-12-13):** NEO-M9N at **20 Hz, RMC only** (set on the
  receiver; the firmware drops any other sentence and logs every RMC, `LOG_GPS_EVERY_N_RMC` 1).
  Older docs saying "GPS 10 Hz" are wrong (the SIM task and test fixtures do use 10 Hz).
* **GPS vs CAN time (user doubt, checked 2026-12-13):** all sources share the MCU tick (drift
  vs GPS UTC 0-6 ppm). The GPS was late in the viewer: 140-180 ms vs rpm. Causes: (1) USART6 RX
  DMA was `DMA_CIRCULAR` while the code re-reads the buffer from its start each idle event →
  every burst re-logged 1-2 old RMC (×2.7 rows, out of order) and the sentence split at the
  256 B wrap was lost (~26 % epochs); (2) NEO-M9N delay ≈ 0.13 s (first arrivals steady,
  p95 +6 ms). Fixed: viewer `gps_time.py` (first arrival per epoch, t = UTC on the tick clock −
  0.13 s; residual −30…+10 ms, cache v6); firmware DMA → `DMA_NORMAL` (.ioc + msp), gcc build OK,
  **not flashed yet**, FW_VERSION stays 0.3.0. The 12-12 agent reports used the raw GPS rows
  (agent A measured the 0.15 s lag; GPS-vs-CAN timing details there may be off by that).
* **Data timing audit, all 11 CAN sessions of 12-10 / 12-12 (2026-12-13):** tick never goes back
  in any table (seq↓ = uint16 wrap 65535→0 only); 0 SD records lost; CAN 50.0 Hz per TPDO,
  TPDO1→4 within 1-2 ms of one SYNC, Vbat on TPDO4 rows from the same burst 100 % (14-06: 2
  rows after the 51 s gap); the only other CAN gaps (50-90 ms, 1 per session) are at key-off
  (rpm 0, last seconds). BMS pack V vs Sevcon V: lag 0 ± 10 ms, offset +0.3…+0.6 V; BMS 10 Hz,
  ADC 4 Hz, no gaps. GPS after the viewer fix: −10…+20 ms vs rpm on 12-12 (−30/−60 ms on the slow
  12-10 runs); distance from positions = integral of GPS speed within 0.5 %; 64 % of the
  epochs 50 ms apart (the rest lost by the DMA bug, 100 ms steps).
* **GPS reception re-arm checked (user, 2026-12-14):** AMS_GitHub has the same driver and
  still `DMA_CIRCULAR` on every branch (main, dev, isabellenhute_can, bruno/gps-validation):
  the bug came from there. HAL F4 1.8.5 read: in DMA_NORMAL the idle / TC event leaves RxState
  READY, so the re-arm in the callback works. New: `b_AMS_GPS_StartReceive()` returns the HAL
  result (`b_AMS_GPS_IsReceiving()`), `b_AMS_GPS_RestartReceive()` (task only: UART IRQ masked,
  `HAL_UART_AbortReceive`, arm), burst counter; GPS task watchdog `prv_check_reception()`
  restarts when not armed or no burst for 2 s, one console line on loss and one on recovery,
  `s_ui32_rx_restarts` for the debugger. Error callback re-arms only if RxState READY (IT-mode
  noise / framing errors keep the reception running). 20 driver tests, 462 total pass, gcc
  build 0 warnings, **not flashed**. Same fix on AMS_GitHub branch `fix/gps-dma-normal`
  (from `dev`), merged `--no-ff` into AMS `dev` + `release: v0.3.1` + tag `v0.3.1` on `dev`
  (user OK 2026-12-14; **not pushed**). FK1 FW_VERSION → 0.3.1 too. Optional, not done: force DMA_NORMAL at runtime if a CubeMX
  regeneration brings back CIRCULAR.
* **Viewer v1.2.0 «Comparar vueltas» (user, 2026-12-15):** laps of one session overlaid against
  metres from the line (`lapcompare.py`, `GET …/lapcompare?ref=&laps=`, `lap_view.js`, key `V`,
  `#s=<id>&v=laps`). Each lap scaled to the reference length (5 m grid); first chart = time
  difference with the reference; default ref = fastest lap within ±10 % of the median length
  (cut laps flagged: 15-21-13 lap 1 is 1057 m and the tower still calls it best). Checked on
  12-12: end delta = tower delta ±0.01 s, corners line up ±15 m. Released as v1.2.0 on `main`
  (with firmware 0.3.1 in the same CHANGELOG section), tag pushed. Development and releases go
  on **`main`** (user: no `dev` branch here). Branch `feat/viewer-comparar-vueltas` left on
  GitHub (merged; may be deleted).
* **Remote (user confusion 2026-12-15):** this folder pushes to `github.com/EnekoJL/FK1_repo`.
  `EnekoJL/Testing_FK1` is the old repo, a separate GitHub repo (not a redirect), frozen at
  2026-12-07, 22 commits behind, no tags. Point people to FK1_repo; never push to Testing_FK1.
* **MotorLand with 2025 RaceBox data (2026-12-13/14):** real FK1 lap 148–150 s at 30 kW, Id
  −250, crown 48; CdA ≈ 0.45 with 243 kg (bike 173 + rider 70); ~9 Ah/lap race, 10–11 Ah
  qualifying lap; 10 km on the FK1 circuit ≈ 8.3 km at MotorLand. Torque: 140 Nm needs ~560 A
  (> motor 500 A peak), 120 Nm is the realistic max; gain vs 100 Nm ≤ 0.7 s/lap at 30 kW, up to
  ~2.7 s at 45 kW. Power curve: Id losses are tiny (2–7 Wh/lap); tapering power at high rpm
  (34–36 kW to 3800 rpm → 24–26 kW at 5000) gains only 0.2–0.4 s at equal Ah but eases the
  battery at the end of the straights. Summary in the Google Doc v2 «Resumen rápido» section.

## 0b. Handoff 2026-12-11 (moving to another computer)

* **Zip `Testing_FK1_v2.zip`** in Drive «Rodada Diciembre» (`1dmnxEr189Ji0wzdgt_WfzPfw3vxTabg1`),
  next to v1 `Testing_FK1.zip` (2026-12-10). Whole repo incl. `.git` and `logs/`; left out
  (rebuilt by themselves): `tools/FK1_Viewer/.venv` (`FK1_Viewer.bat` recreates it, ~45 s,
  needs internet once), `logs/*/.cache` (viewer npz cache), `__pycache__`, CubeIDE
  `Debug/` objects (only `.elf/.hex/.bin/.map/.list` kept).
* **Nothing committed** since `9f3b678`: firmware `AMS_task_config.h`, launch file and all
  FK1_Viewer work of 2026-12-11 are working-tree changes in the zip. Commit only when
  the user says so.
* **Viewer state:** 60 tests pass (`python3 -m pytest -q` in `tools/FK1_Viewer`; Node runs
  `tests/js`). After updating the code **restart the viewer server** (an old server
  answers 404 to the new `PUT …/setup`), then Ctrl+F5.
* **Claude auto-memory** of the old machine (not in the repo): user is not a motor-control
  expert → explain Sevcon / motor topics simply, in Spanish; FK1 Drive folder = «Rodada
  Diciembre» with the test plan doc and the Sevcon DCF maps (FK1_12/26).
* **Map:** satellite stays Esri, off by default (user, 2026-12-11); zoom to 22, z19 upscaled.
  PNOA (IGN) background was tried and removed at the user's request.

## 1. Current state (2026-12-07)

* **What:** one STM32F469I-DISCO image for the test ride at Circuito FK1 =
  dashboard of `Test_Lunes` + AMS_GitHub firmware subset (CAN, GPS, SD
  logger, Broker, BMS, 12 V ADC, blue PA0 + Aux PG14 buttons) + 2025 BMS config
  (ProgramaAlcañiz_2025: SPI2 pins, 5 NTCs, BMS_OK PG10). Location
  `C:\TouchGFXProjects\FK1_repo` (symlink `~/workdir/FK1_repo` in WSL).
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
* **Sevcon maps for the Saturday 2026-12-12 ride (analysis 2026-12-09, nothing
  changed or committed):** user update: test in a *polígono*, crown 72, ~6000 rpm
  at ~145 km/h (41.4 rpm per km/h); goal = log currents to fit the Simulink MTPA /
  field-weakening model of the Sevcon. New DCFs (name = Nm_kW_ImMin) in
  `C:\Z-Eneko\CFD_Sevcon\data\originals\FK1`: `fk1_100_40_-250`, `fk1_110_35_-250`,
  `fk1_110_35_-300`, `fk1_120_40_-250`. Read with CFD_Sevcon `--profile` / `--cli`.
  * **Base for new maps = `fk1_110_35_-250`** (Claude recommended it; the user then
    reviewed its parameters in DVT). It is the only file that is usable as it is.
    `-300` differs ONLY in Im min (4641sub3), so it is the one clean A/B pair.
  * **Traps:** `120_40` has a different TPDO mapping: the dashboard drops TPDO1/2/4
    (DLC) and decodes TPDO3 wrongly (shows wrong Vbat / I / motor temperature),
    so don't use it as it is. In `100_40` and `120_40`, `2921sub1` = 83 %, so the
    real cap is 83 / 99.6 Nm. `4623sub2` battery discharge = 600 A (no real
    limit). `4652` = 1: map 4615 is selected by Driveability Select 1 (the button),
    so edit 4611 AND 4615. `100_40` vs `110_35` = 47 changes (not comparable).
    SYNC 20 ms, so the TPDOs come at 50 Hz.
  * **Facts from the DCF descriptions:** Ke (4641sub12) = V line RMS per electrical
    rad/s, so psi = Ke*sqrt(2/3) = 0.0234 Wb and Kt = 0.248 Nm/A RMS (matches the
    EPowerLabs ~0.245 in the TFE). With Ls 60 uH, the characteristic current is
    276 A RMS. 4641sub2B "Percentage minimum allowed saturation of Ls" = the floor
    of the Ls the Sevcon computes at run time: 40 %, default 100 % = Ls fixed; the TFE
    puts the real Ls at about 80 % of 60 uH at 600 A peak. 4641subE Iq max
    headroom = 85 % (default 92.6 %). Max drive mod index = 95 % in the DCF, but the
    user's DVT screenshot shows 100 % (**open:** which is on the controller?).
    Max brake mod index = 0 (default 85 %, **open**). 4641subC nominal V = 80 V vs
    2C00 = 100.8 V (**open**). Is max 650 A RMS > official motor peak 500 A.
  * **Estimate (Sevcon model, non-salient, m 0.95):** max torque at 6000 rpm is
    about 51 Nm at 100 V (43 Nm with the 85 % headroom) and about 46 Nm at 90 V,
    while the 110_35 map asks for 55 Nm, so it is voltage limited at the top.
    Im min -250 vs -300 is equal with Ls 60 uH and gives +3–4 Nm if the real Ls is
    48 uH (so that A/B measures the real Ls). The motor is salient
    (Lq/Ld 1.14–1.25, EPowerLabs MTPA Id ≈ -140 A RMS at 110 Nm); the Sevcon
    probably holds Id ≈ 0 at low speed: check it.
    (A first estimate in chat took Ke as phase peak and was too high.)
  * **Proposed (not confirmed by the user yet):** in all maps, Is max to 500 A RMS
    and 4623sub2 to the battery / fuse limit. Maps, one change each on
    110_35_-250: A base, B Im min -300, C 110 Nm / 40 kW (4611 + 4615: 0/110,
    3472/110, 4000/95.4375, 4500/84.875, 5000/76.375, 5500/69.4375,
    6000/63.625, 6500/58.75, 7000/54.5625), D flat 110 Nm to 7000 rpm (envelope;
    battery limit first), E Iq headroom 92.6 %, F Ls saturation 80 %. If there is
    little time, priority A → E → B. Don't touch the current / mod-index loop gains,
    brake mod index or nominal V before having data.
  * **Ride procedure:** full-throttle runs to the end of the straight; throttle steps
    25–100 % at ~2500 / 4000 / 5000 rpm; constant speeds 40–140 km/h; throttle 0
    below ~3500 rpm (Uq ≈ we*psi, to check Ke); repeat at high and low SOC.
  * **Checks in the data:** sqrt(Id²+Iq²) vs 6078 (peak or RMS?); Id at low speed;
    m = sqrt(Ud²+Uq²)/(Vbat/sqrt3); target vs actual Id/Iq; Vbat*Ibat vs T*w (the
    Sevcon "actual torque" is an estimate). Offered, not done yet: an analysis
    script in `tools/FK1_Telemetry` (Id–Iq plane, T–n envelope, m, Ke).
* **FK1 ride Saturday 2026-12-12, 11:30–17:45 (plan 2026-12-11, revised same evening):** Google Doc
  «AMS_FK1 test plan» in the team Drive folder «Rodada Diciembre» (next to «Plan dia
  FK1»); it replaces the 2026-11-29 `docs/circuit/FK1_test_plan.md` for this ride.
  New DCFs (Drive FK1_12/26): `fk1_100_35/40_-250/-300`, `fk1_100_100_-250` (100 Nm
  flat to 7000 rpm). Crowns 72 then 64 (58 dropped, user); straight-only passes from 12:30 with
  crown 72 on `100_100`, one pass per variant: T1 L60 sat40 (ref), T2 Sat100, T3 L40 Sat100,
  T4 L80 Sat100, T5 Im300, T5b repeat of T1 (user chose sat 100 %); then 64 (T6 35 kW, T7, T8 40 kW).
  `fk1_100_40_-250` DCF read: Is max 650 A (motor peak 500 A RMS: propose 500), max drive mod
  index 95 %, Ke 0.02869 V/(rad/s) = psi·√3 (matches), nominal batt V 4641subC = 80 V vs pack 100.7 V nominal (28S NMC, user); user decided 2026-12-11 to keep 80 V "por si acaso" until Sevcon says what it is for,
  profile max 6500 rpm, motor cutback 100→110 °C. Doc has a simple-language Ls / current / map
  section for the user (not an expert in motor control). Findings from
  `logs/2026-12-10_17-47-35` (map 100_40_-250): Sevcon Id/Iq/Ud/Uq are **phase RMS**
  (psi 0.01665 Wb, 3·5·psi·402 A = 100 Nm), Id = 0 at low speed, no FW up to 3508 rpm
  (|U| 79 % of Vbat/√6), pack R ≈ 24 mΩ, **apparent Lq from Ud ≈ 20 µH** (vs 60 µH;
  open). Capacity test `logs/2026-12-10_20-13-08_gekko`: 75 Ah at 25 A to 2.64 V;
  planning uses ~55 Ah usable on track.
* **FK1_Viewer "Contra rpm" view (2026-12-11, user request, not committed):** `pulls.py`
  (pulls = throttle ≥ 90 % for 1 s, rpm +1000, rising part; channels interpolated onto TPDO2
  rpm rows, NaN beyond 0.1 s; 50 rpm bins; nm_per_A), `GET …/pulls`, `frontend/js/rpm_view.js`,
  button «Contra rpm» / key P / `#…&v=rpm`; overlays pulls of several sessions; pull labels =
  session name/setup, values per chart + table at cursor (starts at top shared rpm), foldable list.
* **FK1_Viewer sessions page + bike setup (2026-12-11, user request, not committed):** setup =
  name, crown, dcf, ls_uH, sat_pct, im_min_A, mod_max_pct, notes in session.json "setup" (folder
  never renamed, links stable); `PUT …/setup`, `GET /api/setups`; form opens after upload
  prefilled from previous session; sessions drawer = table by day with filters. Viewer temp
  limits re-synced to DashboardLimits.hpp (FROM n -> n-0.5, ABOVE n -> n+0.5): test_limits
  passes again. 60 tests, all pass; tests/js run with Node.
* **FK1_Viewer computed channels (2026-12-11, user request, not committed):** new
  `src/FK1_Viewer/derived.py` (power moved there too): Is, |U|, U max = Vbat/√6,
  modulation index |U|/U max % (right axis of the Ud / Uq panel), apparent Lq
  -Ud/(we·Iq) µH (own panel, |Iq| ≥ 50 A, rpm ≥ 500). Cache version 3 (old caches
  rebuild). Panel series flag `added: true` + `layout.seen` so new default-on series
  appear even where the user had saved toggles. 52 tests pass; `test_limits` fails
  since 2026-12-06 (dashboard renamed `DASH_MOTOR_TEMP_*`; viewer limits not updated,
  pre-existing). Tests run in a scratch venv (the Windows `.venv` has no pytest).
  Same day (user chose option 1 of 2): **fixed colour per channel** (`slot` on every
  series in `panels.js`, also single-series panels, which used the domain colour and
  stacked three oranges); `slotForExtra` for ＋; `SLOT_CLASHES` from the dataviz
  validator (s1-s7, s2-s4 ΔE 9.8 normal vision, s3-s5 colour-blind 0.4, ...). Option 2
  (pick a colour per channel by clicking its swatch) offered, not done.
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
* **TouchGFX:** `tgfx.exe generate -p C:\TouchGFXProjects\FK1_repo\TouchGFX\Testing_FK1.touchgfx`.
* **Builds:** `TouchGFX/tools/build_target.sh` / `build_simulator.sh` inside
  `C:\TouchGFX\4.27.0\env\MinGW\msys\1.0\bin\bash.exe --login -c <script>`.
  CubeIDE headless: `stm32cubeidec.exe --launcher.suppressErrors -nosplash
  -application org.eclipse.cdt.managedbuilder.core.headlessbuild -data <tmp ws>
  -import C:\TouchGFXProjects\FK1_repo\STM32CubeIDE -build Testing_FK1/Debug`
  (use a temporary workspace, delete it after).
* **Flash from WSL** (board on the ST-Link USB): `cd "/mnt/c/Program Files/STMicroelectronics/STM32Cube/STM32CubeProgrammer/bin" && ./STM32_Programmer_CLI.exe -c port=SWD -d 'C:\TouchGFXProjects\FK1_repo\TouchGFX\build\bin\target.hex' -el ExternalLoader/N25Q128A_STM32469I-DISCO.stldr -hardRst`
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

12. **FK1 ride 2026-12-12:** follow the Google Doc «AMS_FK1 test plan». In the viewer:
    give each uploaded session its bike setup (form opens after upload), compare Ls
    variants in *Contra rpm* (Nm/A at similar Vbat). Tonight: max modulation 4641sub1E
    95 → 100 % (back to 95 if unstable); 4641subC stays 80 V.

See also "Pending decisions" in [`README.md`](README.md).
