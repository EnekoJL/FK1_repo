# FK1_Viewer — telemetry in the browser (localhost)

Local web viewer for the Testing_FK1 SD recordings (`*.bin`). Upload a
recording and the server decodes it with [FK1_Telemetry](../FK1_Telemetry/README.md)
into a dated session folder with every CSV, then shows **everything the bike
records**:

- GPS track coloured by speed (blue = slow, green, yellow, red = fast);
- speed, rpm, throttle, torque (demand / actual);
- Id / Iq (target / measured), Ud / Uq, motor RMS current;
- battery voltage (Sevcon and BMS), battery current and power;
- cells (min / max, the 28 cells on demand, imbalance);
- temperatures (motor, heatsink, 5 NTCs, MCU), 12 V and the SD logger.

![FK1 Viewer](docs/screenshot.png)

## Run

**From Windows:** double click `FK1_Viewer.bat` (in this folder). It uses the
Windows Python (3.10+, `py` launcher or `python` on PATH):

- **First run:** creates `.venv/` here and installs `requirements.txt`. This
  needs internet once and takes about 45 s. `.venv/` is git-ignored; delete it
  to reinstall.
- **Every run:** starts the viewer and opens http://localhost:8050. Close the
  window to stop it.
- **Arguments:** extra ones go to `run.py`, e.g. `FK1_Viewer.bat --port 8060`.

**From WSL:**

```bash
cd /mnt/c/TouchGFXProjects/Testing_FK1/tools/FK1_Viewer
python3 run.py            # opens http://localhost:8050 in the Windows browser
```

| Option | Use |
|---|---|
| `--port 8050` | another port |
| `--host 127.0.0.1` | default: only this PC can open it. Use `0.0.0.0` to open it from another device (anyone on the network could upload) |
| `--logs DIR` | sessions folder (default `Testing_FK1/logs`) |
| `--no-browser` | don't open the browser |

Needs Python ≥ 3.10 with `fastapi`, `uvicorn`, `python-multipart` and `numpy`
(all already in WSL). Works **offline**: the libraries are in
`frontend/vendor`, and the track is drawn without map tiles. The *Satélite*
button adds Esri imagery only when there is internet.

## Sessions

Upload a `.bin` with **Subir .bin**, by dropping it anywhere on the page, or
with **Importar** in *Sesiones* for a `.bin` already lying in `logs/`. The
server then creates:

```
Testing_FK1/logs/2026-01-01_10-00-04/      date of the first GPS fix (else the file name, else the upload time)
    20260101_100004.bin                     the recording
    gps.csv inverter.csv bms.csv adc.csv    every table FK1_Telemetry decodes (same CSVs as main.py)
    ivt.csv can_raw.csv logger_stats.csv …
    summary.txt                             the FK1_Telemetry summary (lost records, SIM flag…)
    session.json                            metadata (sha256, duration, firmware…)
    .cache/arrays.npz                       viewer cache (rebuilt if deleted)
```

- **Same name, different file:** the folder gets `_2`, `_3`…
- **Same file again:** it is recognised by its sha256 and the existing session
  opens.
- **Downloads:** *Descargas* gives each CSV, the `.bin`, or a zip of the
  whole folder.
- **Git:** `logs/` is git-ignored.

## Summary and laps (top of the page)

- **Summary** (left), for the whole session or for the selected lap: km,
  time moving, top speed, max rpm, max current, pack voltage at the start and
  at the end, Wh/km, max temperatures (motor, heatsink, pack NTC) and max cell
  imbalance.
  - Limits colour the values amber or red.
  - With the map hidden (*Mapa* or `M`) the summary fills the width with
    large figures.
- **Energy source:** the Sevcon battery current and voltage (TPDO3; the bike
  has no IVT-S), integrated over time and skipping gaps. Distance comes from
  the GPS fixes.
- **Lap tower** (right): every lap with its time, the gap to the best, km, Ah
  and top speed.
  - **Purple** is the best lap and **green** a lap that beat every earlier
    one. The bar under each lap shows its relative pace.
  - The out lap and the in lap are listed but not ranked.
  - **Click a lap** to zoom every chart to it. The map highlights it and the
    summary switches to it; *Ver sesión*, `0` or `Esc` go back. The link
    `#s=<session>&lap=N` opens a session on that lap.
- **Finish line:** proposed automatically, as the point passed at speed early
  on that gives the most laps.
  - **Mover meta**, then a click on the map, sets it by hand. It snaps to the
    track and the riding direction and is saved in `session.json`.
    *Volver a automática* undoes it.
  - Laps are timed by interpolating between the 10 Hz GPS fixes. A crossing
    must be in the riding direction and within ±15 m of the line, and two
    crossings less than 15 s apart count as one.
  - When the real FK1 finish coordinates are known they can become the
    default.

## Using it

| | |
|---|---|
| **Zoom** | drag horizontally on any chart: every chart zooms to the same window and the data is fetched again at the new resolution (raw 50 Hz samples when zoomed in) |
| **Whole session** | double click, `0` or *Zoom total* |
| **Cursor** | synced across every chart. The sticky **values strip** (`H`) shows time, lap, time into the lap and the key values at the cursor; the chips show each chart's values. Amber / red only when a limit is crossed |
| **Map** | the marker follows the cursor. Click the track to move the cursor there. The chequered line is the finish. Drag to pan, wheel or `+ −` to zoom. *Mapa* or `M` hides it, *Resumen* or `R` hides the whole top area |
| **Map: rotate and full screen** | `⟲ ⟳` turn it 15° at a time; the angle button puts north up again. *Meta horizontal* turns it so the finish straight is horizontal (press again for the other way), as seen from the box. The angle is kept for every session (same circuit). `⤢` opens the map full screen, `Esc` or `✕` closes it |
| **Maximize** | `⤢` or `F` (panel under the mouse); `Esc` restores |
| **Panels** | `↑ ↓` reorder, `▾` fold, `✕` hide. *Gráficas* brings them back; *Restablecer todo* resets. Chips switch channels on / off |
| **Add data to a chart** | `＋` on any chart lists every recorded channel (searchable). A channel with the chart's unit shares its axis; another unit gets a right-hand axis (two units at most). Added channels show a `✕` on their chip to remove them |
| **Your own charts** | *＋ Añadir una gráfica* (below the charts, or in *Gráficas*) creates an empty chart; fill it with `＋`. Click its title to rename it, `✕` deletes it |
| **Layout** | order, toggles and map / values visibility are kept in the browser (localStorage) |
| **Keys** | `← →` pan · `+ −` zoom around the cursor · `M` map · `H` values · `?` help |

**Panels.** Each panel has one unit and one y axis. A second axis appears
only when you add a channel with another unit.

| Panel | Channels |
|---|---|
| Velocidad | GPS speed |
| RPM | rpm (amber line at 4500, red at 6000) |
| Acelerador | throttle |
| Par | demand (dashed), actual |
| Corrientes Id / Iq | targets (dashed), measured, motor RMS |
| Tensiones Ud / Uq | Ud, Uq |
| Tensión batería | Sevcon battery V, BMS pack V |
| Corriente batería | Sevcon battery current |
| Potencia | Sevcon V × I |
| Celdas | min / max + "28 celdas" (limit lines 2.50 / 3.00 / 4.20 / 4.25 V, BMS_OK trip 2.70 / 4.30 V dotted) |
| Desequilibrio | cell delta |
| Temperaturas motor / inversor | motor (110 / 130 °C), heatsink (70 / 80 °C derating), MCU |
| Temperaturas batería | NTC 1–5 (45 / 60 °C), NTC max |
| Batería 12 V | 12 V |
| Logger SD | max write / sync ms |
| IVT-S (no montado) | only if the file has IVT-S frames (simulation) |
| Your charts | whatever you add with `＋` |

**Data rules (nothing invented):**

- An empty value (open NTC, sensor not fitted) is a gap, never a 0.
- Inverter channels use only the frames that carry them, so every point is a
  real CAN frame.
- GPS speed and the track only count where there is a fix.
- Records lost on the board show as breaks in the lines, plus a banner.
- Files recorded in simulation show a striped **DATOS SIMULADOS** banner.

**Limits** come from the dashboard (`TouchGFX/gui/include/gui/model/DashboardLimits.hpp`)
and the BMS config (`Core/Inc/AMS_BmsConfig.h`). `tests/test_limits.py` fails if
they drift apart.

## How it works

- **Backend** (`src/FK1_Viewer/`, FastAPI):

  | File | Job |
  |---|---|
  | `store.py` | session folders, file names, dedup, import |
  | `data.py` | CSV → numpy arrays per channel, plus the cache |
  | `channels.py` | labels, units, domains |
  | `decimate.py` | min/max per bucket, so peaks are never lost |
  | `limits.py` | the limits above |
  | `app.py` | the API |

- **API:** `GET /api/sessions`, `POST /api/sessions` (upload),
  `POST /api/sessions/import`, `GET /api/sessions/{id}` (catalog),
  `…/series?ch=&t0=&t1=&n=`, `…/at?t=`, `…/track`, `…/files`, `…/zip`.
- **Frontend** (`frontend/`, plain ES modules, no build):
  - uPlot 1.6.30 for the charts, Leaflet 1.9.4 for the map (`vendor/LICENSES.md`);
  - `charts.js` for zoom, cursor and layout;
  - `chart_panel.js` for one panel;
  - `map.js`, `hud.js`, `sessions.js`, `app.js`.
- **Look:**
  - slate blue-grey background;
  - one signature colour, the orange of the bike's high-voltage cabling, kept
    for what matters now (energy, selected lap, cursor);
  - timing purple and green only in the lap tower;
  - typeface IBM Plex Sans (variable, OFL, `vendor/fonts`), tabular figures,
    compact sizes (13 px text) so it fits a laptop at 125–150 % Windows
    scaling;
  - series use a colour-blind-checked categorical palette, and red / amber
    are reserved for limits.

  Designed with Anthropic's `frontend-design` skill (installed in
  `~/.claude/skills`).
- **Laps and summary:** `laps.py` (finish line, crossings) and `stats.py`
  (energy, distance, extremes per window). API: `GET …/laps`,
  `PUT …/gate {lat, lon}`, `DELETE …/gate`.

## Tests

```bash
python3 -m pytest -q      # 49 tests: store, data, decimation, laps / energy, API, limits, frontend served
```

The tests build synthetic recordings with
`../FK1_Telemetry/tests/logwriter.py`, the same writer FK1_Telemetry's own
tests use.
