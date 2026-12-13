# Plan de pruebas — rodada FK1, Trazado 3 (2950 m)

> Documento de trabajo del equipo. Se cierra sección a sección antes de la rodada.
> **PROPUESTA** = lo propone Claude y el equipo tiene que validarlo.
> **TODO** = falta el dato.
> Datos del circuito y checklists generales en [`FK1.md`](FK1.md).
> Herramientas:
> - [`tools/FK1_Viewer`](../../tools/FK1_Viewer), para ver las sesiones;
> - [`tools/FK1_Telemetry`](../../tools/FK1_Telemetry), para pasar el `.bin` a CSV;
> - CFD_Sevcon (`python -m sevcon_diff`), para comparar los DCF.

Versión 0.2 · 2026-11-29 · Fecha de la rodada: **sábado 12 de diciembre de 2026**

---

## 0. Prueba 0 — ciclo de capacidad (antes de ir)

**Para qué:**
- saber cuántos **Ah útiles** tiene de verdad el pack (nominal 80 Ah, 28S);
- sacar la curva de tensión en reposo frente al SOC, para estimar el SOC en pista solo con la Vbat;
- ver el desequilibrio entre celdas.

Todo el reparto de energía de la sección 7 sale de aquí.

**Procedimiento (PROPUESTA):**

1. Cargar al 100 % con el cargador de 15 A (CC/CV) hasta que corte. Apuntar la hora y la tensión final del pack.
2. Dejar reposar ≥ 30 min. Apuntar la tensión en reposo, la celda máx./mín. y las NTC (página BATTERY).
3. Encender Testing_FK1 y **empezar a grabar** (1 s en el botón Aux → REC en rojo).
4. Descargar con la **fuente bidireccional a 25 A constantes** hasta que la **celda mínima llegue a 2.6 V**.
   - 25 A ≈ C/3.2: la descarga completa dura unas **3 h 10 min**.
   - El corte se mira en la celda mínima de la página BATTERY, no en la tensión del pack.
   - Si la fuente permite corte por tensión, poner como red de seguridad el del pack: 28 × 2.6 = 72.8 V. Ojo: con desequilibrio, la celda mínima llega antes a 2.6 V que la media.
5. Cada ~10 % (≈ 8 Ah, unos 19 min a 25 A): poner la fuente a 0 A durante 5 min y apuntar la tensión en reposo. Así se construye la tabla Vreposo–SOC.
6. Parar la grabación (1 s en Aux) y copiar el `.bin` (modo USB o lector).
7. Recargar, con el cargador de 15 A o con la propia fuente, y apuntar los Ah que entran: sirven para contrastar.

**Ojo con el BMS antes de empezar:**
- El firmware dispara un **fallo de subtensión a 2.7 V/celda**: `BMS_SAFETY_CELL_UV_mV` en `AMS_BmsConfig.h`, que tras 8 s abre BMS_OK (PG10). Eso es **antes** de los 2.6 V del corte.
- Si la fuente está conectada a través del contactor o del lazo de seguridad, **la descarga se cortará a ~2.7 V**.
- Opciones:
  - conectar la fuente directamente a bornes del pack y vigilar la celda mínima a mano (el BMS seguirá avisando de fallo);
  - o aceptar 2.7 V como corte de la prueba.
- Para referencia: la hoja de la celda da 2.5 V de fin de descarga (`BMS_CELL_END_OF_DISCHARGE_mV`). Los 2.6 V están dentro del margen.
- A decidir antes de la prueba (P13).

**Cómo se calcula:**
- **Ah y Wh: los del contador de la fuente.** La descarga no pasa por el Sevcon, así que su `inverter_battery_current_A` vale ~0 y no sirve. Tampoco hay IVT-S.
  - Si la fuente no registra: Ah = 25 A × tiempo a corriente (sin las pausas).
- Testing_FK1 graba lo que la fuente no ve: la tensión de las 28 celdas y las 5 NTC a 10 Hz. De ahí salen el desequilibrio y la celda débil.
- La capacidad útil la marca la celda más débil.
- **Ojo al pasarlo a pista:**
  - 25 A es una descarga suave. En pista la media es de unos 140 A, con picos de 400 A o más, así que hay más caída de tensión y se toca antes el corte de la celda mínima.
  - Los Ah útiles en pista serán **algo menos** que los de la prueba.
  - Margen propuesto para el presupuesto de la sección 7: usar el 85-90 % de los Ah medidos (PROPUESTA).
  - La caída real por resistencia interna se mide en T1: ΔV pack frente a I de batería.

**Resultados:**

| Dato | Valor |
|---|---|
| Fecha / temperatura ambiente | |
| Tensión del pack lleno (reposo) | |
| Corte de celda usado (previsto: 2.6 V celda mín.) | |
| Corriente de descarga (prevista: 25 A, fuente bidireccional) | |
| **Ah útiles (contador de la fuente)** | |
| Ah metidos al recargar | |
| **Wh útiles** | |
| Desequilibrio máx. de celdas (mV) y en qué celda | |
| Fichero `.bin` | |

Tabla Vreposo–SOC:

| SOC (%) | Ah sacados | V pack reposo | Celda mín. (V) | Celda máx. (V) |
|---|---|---|---|---|
| 100 | 0 | | | |
| 90 | | | | |
| … | | | | |

---

## 1. Objetivos

| # | Pregunta | Cómo se responde |
|---|---|---|
| O1 | ¿Qué corona va mejor en esta variante: la de 64 u otra? | Tiempo por vuelta, rpm al final de la recta y salida de curvas lentas, con el mismo mapa de 35 kW |
| O2 | ¿Cómo afecta la **Im min** (Id negativa máxima) a la temperatura y al rendimiento del motor? | Barrido de Im min con la corona fija: Id real en la recta, par real frente a pedido a rpm altas, ΔT motor/vuelta y Wh/vuelta |
| O3 | ¿Qué papel tiene la **inductancia** (Ls y su saturación)? | Cambio del 4641sub2B y estimación de Ld/Lq con Ud/Uq e Id/Iq registrados (sección 5.3) |
| O4 | ¿Cuánto consume la moto en carrera? | Tanda final con el mapa de carrera hasta vaciar: Wh/vuelta y Ah/vuelta |

Regla general: **una sola variable por tanda**.

---

## 2. Circuito — Trazado 3

| | |
|---|---|
| Trazado | **Trazado 3** |
| Longitud de la vuelta | **2950 m** |
| Carácter | "Ratonero": solo se estira en la recta |
| Recta principal | ~600 m (TODO: punto de inicio y fin, GPS) |
| Sentido | TODO |
| Meta (GPS) | TODO (dos puntos a través de la pista; en el visor, «Mover meta») |
| Tiempo por vuelta esperado | TODO (supuesto de trabajo: ~2 min) |

Consecuencia para el análisis:
- **El debilitamiento de campo solo aparece en la recta.** Ahí es donde se ve el efecto de la Im min y de la Ls.
- En las curvas manda el par bajo y medio (MTPA).
- Por eso el análisis de Id se hace **por tramo** (la recta) y el de temperatura y energía, **por vuelta**.

### 2.1 Meteorología esperada — sábado 12 de diciembre de 2026

Histórico del **12 de diciembre de 2016 a 2025** en horario de rodada (**10-17 h**).

**De dónde salen los datos:**
- Reanálisis ERA5 (Open-Meteo archive API), celda de ~25 km centrada en 41.44, −5.05, a 687 m. No es una estación en el circuito.
- La niebla se estima: horas entre las 8 y las 13 h con HR ≥ 95 % y viento < 10 km/h.
- "Lluvia previa" = desde las 12 h del día 11 hasta las 9 h del día 12 (pista mojada a primera hora).
- La luz es aproximada para Valladolid: amanece hacia las **8:45** y se pone el sol hacia las **17:55**.

| Año | T mín. noche (°C) | T 10 h (°C) | T máx. 10-17 h (°C) | HR media | HR 10 h | Lluvia 10-17 h | Lluvia previa | Viento medio / racha (km/h) | Cielo | Para rodar | Motivo |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 2016 | 2.8 | 3.6 | 9.6 | 90 % | 99 % | 0.0 mm | 0.0 mm | 3 / 13 | cubierto | **Regular** | niebla unas 5 h por la mañana |
| 2017 | −2.4 | 0.2 | 7.2 | 63 % | 84 % | 0.0 mm | 1.0 mm | 9 / 28 | despejado | **Regular** | helada, pista húmeda por la mañana |
| 2018 | −1.1 | 2.7 | 7.5 | 88 % | 93 % | 0.0 mm | 0.0 mm | 8 / 24 | cubierto | **Regular** | helada y neblina por la mañana, frío todo el día |
| 2019 | 4.3 | 6.9 | 8.4 | 80 % | 82 % | 0.9 mm | 0.0 mm | 28 / 65 | llovizna | **Mala** | llovizna 7 h, rachas de 65 km/h |
| 2020 | 6.3 | 7.5 | 11.7 | 69 % | 82 % | 0.0 mm | 0.8 mm | 15 / 35 | nubes y claros | **Buena** | algo húmeda a primera hora |
| 2021 | 3.7 | 5.7 | 9.5 | 84 % | 87 % | 0.0 mm | 0.0 mm | 4 / 15 | cubierto | **Buena** | neblina hasta media mañana |
| 2022 | 6.3 | 11.6 | 15.6 | 84 % | 89 % | 6.7 mm | 5.3 mm | 32 / 74 | lluvia | **Mala** | lluvia todo el día, rachas de 74 km/h |
| 2023 | 9.0 | 12.0 | 15.0 | 79 % | 85 % | 3.1 mm | 0.0 mm | 21 / 49 | cubierto | **Mala** | lluvia 4 h, viento |
| 2024 | −0.7 | 1.0 | 9.0 | 65 % | 87 % | 0.1 mm | 0.0 mm | 10 / 26 | despejado | **Buena** | helada al amanecer, luego sol |
| 2025 | 5.8 | 7.7 | 11.6 | 74 % | 93 % | 0.8 mm | 1.2 mm | 10 / 26 | llovizna | **Mala** | llovizna 5 h, pista mojada |
| **Media** | **3.4** | **5.9** | **10.5** (7.2-15.6) | **78 %** | **88 %** | 5 de 10 años con algo de lluvia | | | | **3 buenos · 3 regulares · 4 malos** | |

Criterio de "Para rodar":
- **Mala**: ≥ 1 mm o ≥ 4 h de lluvia en horario, o rachas ≥ 55 km/h.
- **Regular**: llovizna ligera, pista mojada a primera hora, ≥ 3 h de niebla, o helada con máxima < 8 °C.
- **Buena**: el resto.

**Qué implica para el plan:**
1. **Hay que esperar frío**: unos 6 °C a las 10 h y unos 10 °C de máxima. Tres de cada diez años helaba al amanecer, y la humedad de la mañana ronda el 90 %.
   - Empezar a rodar hacia las **10:30-11:00**, cuando se levante la niebla y se seque la pista.
   - Vuelta de salida larga para calentar neumáticos.
   - La luz se acaba hacia las 17:30: la **tanda final (T7) tiene que empezar como muy tarde a las 16:00**.
2. **Batería fría = menos Ah y más caída de tensión** que en la Prueba 0, si esa se hace a temperatura de interior.
   - Apuntar la temperatura de las NTC en la Prueba 0 y en pista.
   - Dormir y cargar la batería a cubierto. Recalcular el presupuesto de la sección 7 con el consumo real de T1.
3. **Las comparaciones térmicas dependen de la temperatura ambiente.** Por la tarde baja 2-4 °C.
   - Apuntar la temperatura ambiente en cada hoja de tanda.
   - Comparar la ΔT del motor (subida sobre la de salida), no la T absoluta.
4. **Cuatro de cada diez años llovió** el 12 de diciembre. Con pista mojada, las tandas de corona y de Id **no se pueden comparar** (no se llega a altas rpm con tracción).
   - Plan B: reconocimiento, T0 y consumo a ritmo controlado.
   - Comprobar antes la estanqueidad de la electrónica (dashboard, BMS, conectores).
5. **Viento**: algunos años hubo rachas de 50-75 km/h. Influye en la velocidad punta y en las rpm de la recta, que es justo lo que decide la corona. Apuntar el viento en las tandas T1 y T2.
6. **Decisión de ir o no:**
   - mirar la previsión de AEMET para Villaverde de Medina desde el **miércoles 9**;
   - decidir el **jueves 10**.

---

## 3. Configuraciones

### 3.1 DCF base — `Motorland_Carrera2_100..150_30`

Leído con CFD_Sevcon (`--profile` / `--cli`):

| Parámetro | Valor |
|---|---|
| 4611 mapa principal | 100 Nm hasta 2800 rpm, luego 30 kW hasta 6500 rpm |
| 4615 mapa secundario | 150 Nm hasta 1900 rpm, luego 30 kW (**solo para la salida de la carrera**) |
| 4652 activación del 4615 | Driveability Select 1 (botón). Los perfiles 2920 y 2921 son idénticos: el botón solo cambia el mapa |
| 4641sub3 Im min | **−250 A rms** |
| 4641subA Ls | **60.02 µH** |
| 4641sub2B saturación mín. de Ls | **40 %** |
| 4641sub21/22 lazo d (Kp/Ki) | 1.2 / 0.3 |
| 4641sub2 Is max / sub7 nominal | 650 / 220 A rms |
| 6076 par de pico | 150 Nm |
| 4641subC tensión nominal de batería | 80 V (ver la pregunta abierta P6) |
| T máx motor (4621sub3) / cutback (461E) | 120 °C / desde 110 °C |
| Velocidad máx. (2920sub5) | 6500 rpm |

En la rodada **no se usa el botón**: todas las tandas van con el 4611.

### 3.2 Mapa nuevo de 35 kW (PROPUESTA)

Igual que Carrera2, cambiando solo el 4611 (P = T·ω, par redondeado a 1/16 Nm):

| Punto | rpm | Nm | kW |
|---|---|---|---|
| 1 | 0 | 100 | 0 |
| 2 | 3340 | 100 | 35.0 |
| 3 | 3500 | 95.5 | 35.0 |
| 4 | 4000 | 83.5625 | 35.0 |
| 5 | 4500 | 74.25 | 35.0 |
| 6 | 5000 | 66.875 | 35.0 |
| 7 | 5500 | 60.75 | 35.0 |
| 8 | 6000 | 55.6875 | 35.0 |
| 9 | 6500 | 51.4375 | 35.0 |

El 4615 se deja como en Carrera2 o se pasa también a 35 kW (ver la pregunta abierta P2).

### 3.3 Lista de DCF de la rodada

Cada cambio se guarda como un DCF con nombre propio. Antes de cargarlo, se compara con CFD_Sevcon contra el anterior: solo debe salir el cambio previsto.

| ID | Fichero (PROPUESTA) | Base | Cambio | Tandas |
|---|---|---|---|---|
| D0 | `Motorland_Carrera2_100..150_30.dcf` | — | — | T0, T7 (carrera) |
| D1 | `FK1_35kW_Im250.dcf` | D0 | 4611 → 35 kW | T1, T2 |
| D2 | `FK1_35kW_Im300.dcf` | D1 | 4641sub3 = −300 | T3 |
| D3 | `FK1_35kW_Im400.dcf` | D1 | 4641sub3 = −400 | T4 (condicional) |
| D4 | `FK1_35kW_ImBest_Ls80.dcf` | la mejor de D1–D3 | 4641sub2B = 80 % | T5 |

Los DCF se preparan **en casa** y llegan al circuito ya comparados con CFD_Sevcon.

---

## 4. Secuencia de tandas (PROPUESTA)

"Lanzadas" = vueltas a ritmo. Además, cada tanda tiene una vuelta de salida y otra de entrada.

| Tanda | DCF | Corona | Vueltas lanzadas | Objetivo | Qué decidir en el box después |
|---|---|---|---|---|---|
| **T0** | D0 (carrera, 30 kW) | 64 | 1 (reconocimiento) | Mecánica, sensaciones de Josh, todas las lecturas en verde, la grabación en marcha | ¿Todo bien? Cargar D1 |
| **T1** | D1 (35 kW, −250) | 64 | 3 | Referencia de la corona de 64 | **rpm máx. al final de la recta** → elegir la segunda corona (sección 4.1). ¿La Id llega a −250 en la recta? |
| *box* | — | cambio (15 min) | — | Ventilador, carga y revisión de datos | — |
| **T2** | D1 | C2 (58 o 72) | 3 | Comparar la corona con el mismo mapa | Corona para el resto del día (sección 4.1) |
| **T3** | D2 (−300) | elegida | 2 | Efecto de la Im min | ¿Cambia la Id en la recta, el par a rpm altas o la ΔT? |
| **T4** | D3 (−400) | elegida | 2 | Solo si en T1-T3 la Id se pega al tope | Mejor Im min |
| **T5** | D4 (2B 80 %) | elegida | 2 | Efecto de la saturación de la Ls | ¿Menos \|Id\| para la misma potencia? ¿Pérdida de par? |
| *comida* | — | — | — | **Cargar lo máximo posible** | Ah disponibles para T7 |
| **T7** | D0 (carrera) o el mapa elegido para la carrera | elegida | hasta el corte | Consumo real: Wh/vuelta, Ah/vuelta, temperaturas a largo plazo | Estrategia de energía de la carrera |

Opcionales, si sobra batería (por orden):
1. Repetir D1 tras T5 (A-B-A), para ver cuánto ha cambiado el resultado por la bajada de Vbat.
2. 1-2 salidas desde parado con el botón (4615, 150 Nm): tracción y pico de corriente.

**Condiciones de salida de cada tanda**, para que las tandas se puedan comparar:
- T motor < **TODO °C** (ventilador hasta llegar);
- apuntar la Vbat en reposo y el SOC estimado;
- mismo piloto y misma presión de neumáticos.

### 4.1 Elección de la corona

Coronas disponibles: **72, 64, 58, 51 y 48** dientes (mismo piñón). Comparadas con la de 64:

| Corona | Par en rueda | Velocidad máx. | rpm a la misma velocidad |
|---|---|---|---|
| 72 | +12.5 % | −11 % | +12.5 % |
| 64 | referencia | referencia | — |
| 58 | −9.4 % | +10 % | −9.4 % |
| 51 | −20 % | +25 % | −20 % |
| 48 | −25 % | +33 % | −25 % |

Regla (PROPUESTA): llegar al final de la recta a **~6000-6300 rpm**, justo por debajo del corte de 6500.

    corona ideal ≈ 64 × 6200 / rpm_máx_recta(T1)      → la más cercana de la lista

- Si en T1 se toca el limitador → la de 58.
- Si en T1 se llega a ~5000 rpm → la de 72, que da más aceleración en un circuito lento.

Además, menos rpm a la misma velocidad = menos debilitamiento de campo = menos Id. **La corona se fija antes del barrido de Id.**

Para el resto del día (T3 en adelante):
- se deja la corona montada después de T2, salvo que sea claramente peor;
- volver a la de 64 cuesta otros 15 min y unos 4 Ah de carga que no se recuperan.

---

## 5. Qué medir y cómo

### 5.1 Canales registrados

Todos los TPDO del Sevcon van a la SD en crudo. `FK1_Telemetry` los pasa a `inverter.csv`:

| TPDO | Columnas |
|---|---|
| 1 | `target_id_A`, `target_iq_A`, `id_A`, `iq_A` |
| 2 | `rpm`, `torque_demand_Nm`, `torque_actual_Nm` |
| 3 | `battery_voltage_V`, `motor_current_rms_A`, `inverter_battery_current_A`, `motor_temp_C` |
| 4 | `ud_V`, `uq_V`, `throttle_pct`, `heatsink_temp_C` |

Además: GPS a 20 Hz, solo frases RMC (velocidad, posición y vueltas), BMS a 10 Hz (celdas y NTC) y ADC (12 V).

TODO: confirmar las unidades del Sevcon. ¿Id/Iq y Ud/Uq son de pico o RMS? ¿La escala 1/16 es correcta en todos los campos?

### 5.2 Métricas por tanda

| Métrica | Dónde | ¿Existe ya? |
|---|---|---|
| Tiempo por vuelta, mejor vuelta | FK1_Viewer, torre de vueltas | Sí |
| v máx., rpm máx., I máx., Vbat inicio → fin, Wh/km, Ah out, T máx. motor/disipador/NTC, desequilibrio de celdas | FK1_Viewer, resumen | Sí |
| Curvas superpuestas (Id, Iq, rpm, par, temperaturas) | FK1_Viewer, gráficas y «＋» | Sí |
| **Ah y Wh por vuelta, ΔT motor por vuelta** | — | No (pendiente, si se pide) |
| **Métricas de la recta**: rpm de salida, Id mín., \|U\|/Vbat, par real/pedido por encima de 4000 rpm | — | No (pendiente, si se pide) |
| Superponer vueltas o tandas por distancia | — | No (pendiente, si se pide) |

### 5.3 Inductancia: qué hay y cómo se analiza

**Qué hay en el Sevcon:**
- Usa una sola **Ls = 60.02 µH**, sin Ld/Lq.
- El **4641sub2B** ("Percentage minimum allowed saturation of Ls") vale **40 %**: el control interno puede bajar la Ls efectiva con la corriente hasta 0.4 · 60 = **24 µH**.
- Los manuales que tenemos (Gen4 de 2009 y DVT) no documentan cómo lo hace. Esta interpretación sale del nombre y de la física.

**Qué dice el TFE de Miret** ([resumen](../../TFE_MaxMiretDelgado_Resumen_ES.md), FEA del CIRCE-MS2425):
- Ld ≈ 67 → 48.5 µH y Lq ≈ 84 → 54 µH, de 0 a 600 A pico. Las medias son 54 / 62 µH.
- → **Los 60 µH son razonables**: quedan en la media de Ld y Lq.
- → La saturación real baja la L hasta ~81 % de 60 µH. **El suelo del 40 % permite bajar mucho más.**

**Por qué importa para la temperatura:**
- En debilitamiento de campo, Id ≈ −(ψ − U/ω)/Ld.
- Si el Sevcon usa una Ls efectiva baja, pide **más Id negativa** → más I²R → más temperatura. Además el desacoplo (ω·L·I) queda mal ajustado.
- Hipótesis de T5: con el 2B al 80 % (Ls efectiva ≥ 48 µH) baja la |Id| en la recta para la misma potencia, a costa quizá de algo de par arriba.

**Estimación offline de Ld/Lq** con los datos de la recta (régimen, rpm altas):

    ω_e = 5 · rpm · 2π/60          (5 pares de polos)
    Ud ≈ Rs·Id − ω_e·Lq·Iq     →   Lq ≈ −(Ud − Rs·Id) / (ω_e·Iq)
    Uq ≈ Rs·Iq + ω_e·(Ld·Id + ψ)  →   Ld con dos puntos a las mismas rpm y distinta Id
    Rs ≈ 2.7 mΩ (guía oficial); ψ ≈ 0.029 Wb (Ke del DCF)

- TPDO1 y TPDO4 salen con el mismo SYNC, así que las muestras van alineadas.
- Antes hay que confirmar las unidades (5.1).
- Resultado: Ld/Lq reales en función de la corriente, para comparar con los 60 µH, con el TFE y con el efecto del 2B.

**Ls nominal:** no se toca en pista. Solo si el análisis dice que 60 µH está claramente mal, y entonces ±10 % y con criterio de aborto.

### 5.4 Id: qué esperar

- La LUT del TFE pide a 6000 rpm unos −179 A rms para 50 Nm y −378 A rms para 100 Nm.
- El mapa de 35 kW pide 55.7 Nm a 6000 rpm, así que según el modelo harían falta unos −200 A.
- El motor real (EPowerLabs) necesita más Id negativa que el modelo. Por tanto **−250 A puede quedarse corto en la recta**.
- Señales de que la Im min limita:
  - `id_A` pegada a −250;
  - `torque_actual_Nm` < `torque_demand_Nm` a rpm altas;
  - √(Ud² + Uq²) en el techo de tensión.
- Si en T1/T2 **no** se ve nada de eso, cambiar la Im min no tendrá efecto: se salta T4 y se ahorran Ah.
- Referencias:
  - DVT estima Id_min ≈ −Ke/(√3·Ls) ≈ −276 A (sin verificar);
  - Motorland usó −250 (Carrera), −300 (Qualy) y −400 (45 kW).

---

## 6. Criterios de parada y seguridad (PROPUESTA)

Entrar a box si se cumple cualquiera de estos:

| Señal | Umbral | Origen |
|---|---|---|
| T motor | ≥ **100 °C** (el cutback empieza en 110) | DCF Carrera2; la guía da 130 °C máx. (KTY84-130) |
| T disipador | ≥ 80 °C (rojo en el dashboard) | Derating del Sevcon |
| Celda mínima | ≤ TODO V con carga (PROPUESTA: 3.0 V) | El BMS dispara a **2.7 V** tras 8 s (`BMS_SAFETY_CELL_UV_mV`) y abre BMS OK: hay que entrar antes |
| Temperatura de celda (NTC) | ≥ TODO °C | BMS |
| BMS OK (PG10) cae, FAULT en el Sevcon | cualquiera | — |
| El piloto nota algo raro (vibración, corte, tirón) | cualquiera | Josh |

Tras un cambio de Im min o del 2B: la primera vuelta, suave. Si hay oscilaciones, ruido o disparos por sobrecorriente → volver al DCF anterior.

---

## 7. Logística del box y presupuesto de energía

**Datos:**
- batería de 80 Ah (≈ 8.1 kWh a 3.6 V nominales por celda);
- cargador de 15 A (≈ 1.6 kW): una carga completa son más de 5.3 h;
- cambio de corona: 15 min → **en 15 min se recuperan ~3.75 Ah (≈ 5 % del SOC)**, menos de lo que gasta una vuelta.

**Presupuesto de Ah (PROPUESTA, recalcular con la Prueba 0 y con T1):**
- Supuestos: **4.5 Ah por vuelta lanzada** (~15 kW de media, ~2 min/vuelta) y salida + entrada ≈ 1 vuelta lanzada.
- Útil: TODO Ah (Prueba 0; supuesto 70 Ah).

| Tanda | Vueltas equivalentes | Ah gastados | Box después (min) | Ah recargados | Ah restantes |
|---|---|---|---|---|---|
| inicio | — | — | — | — | 70 |
| T0 | 1.5 | 7 | 10 | 2.5 | 65.5 |
| T1 | 4 | 18 | 20 (corona) | 5 | 52.5 |
| T2 | 4 | 18 | 15 | 3.75 | 38 |
| T3 | 3 | 13.5 | 15 | 3.75 | 28 |
| T4 (condicional) | 3 | 13.5 | 15 | 3.75 | 18 |
| T5 | 3 | 13.5 | — | — | 4.5 |
| comida | — | — | TODO (60 min) | 15 | 19.5 |
| T7 | ~4 | hasta el corte | — | — | 0 |

- Con estos supuestos **la mañana justo cabe** y la tanda final queda corta.
- Si T4 se salta (5.4), T7 gana unas 3 vueltas.
- Si el consumo real de T1 sale más alto, lo primero que se quita es T4 y después el opcional A-B-A.

**Ojo:** la Vbat baja de tanda en tanda. Las tandas de Im min y del 2B no salen a la misma tensión, y con menos Vbat el debilitamiento de campo empieza antes. Para compararlas:
- apuntar la Vbat de cada paso por la recta;
- comparar a Vbat parecida, o repetir la referencia (A-B-A) si sobra batería.

**Reparto en el box** (TODO, nombres):

| Tarea | Quién |
|---|---|
| Parar la grabación y copiar el `.bin` | |
| Abrir la sesión en FK1_Viewer y leer las métricas de la sección 5.2 | |
| Cargador y ventilador | |
| Cambio de corona / DCF (DVT) | |
| Hoja de tanda y sensaciones del piloto | |

---

## 8. Hoja de tanda (una por tanda)

| Campo | Valor |
|---|---|
| Tanda / hora de salida / hora de entrada | |
| Temperatura ambiente / viento / pista (seca, húmeda) | |
| DCF cargado (comprobado con CFD_Sevcon) | |
| Corona | |
| Vbat en reposo al salir / SOC estimado | |
| T motor / disipador / NTC máx. al salir | |
| Vueltas lanzadas / mejor vuelta / tiempos | |
| Vbat al entrar / Ah out (visor) / Wh/km | |
| T máx. motor / disipador / NTC | |
| rpm máx. al final de la recta | |
| Id mín. en la recta / ¿pegada a la Im min? | |
| Celda mínima / desequilibrio máx. | |
| Avisos (FAULT, BMS OK, cortes) | |
| Sensaciones del piloto | |
| Fichero `.bin` / carpeta en `logs/` | |
| Decisión para la tanda siguiente | |

---

## 9. Preguntas abiertas

| # | Pregunta | Estado |
|---|---|---|
| P1 | ¿La tanda final (T7) va con Carrera2 (30 kW) tal cual o con el mapa que se elija para la carrera? | Abierta |
| P2 | El 4615 (salida con botón): ¿se deja como en Carrera2 (150 Nm y luego 30 kW) o se pasa a 35 kW? | Abierta |
| P3 | Id: ¿solo la Im min, o también las ganancias del lazo d (1.2 / 0.3)? ¿Os vale el barrido −250 → −300 → −400? | Abierta |
| P4 | Inductancia: ¿os vale probar el 2B (40 → 80 %) sin tocar la Ls nominal? ¿Alguien sabe cómo baja la Ls el Sevcon (en función de Is o de Iq)? | Abierta |
| P5 | Recta de 600 m: puntos GPS de inicio y fin, para el tramo de análisis | Abierta |
| P6 | 4641subC "Nominal battery voltage" = 80 V con un pack de ~100-117 V: ¿es intencionado? | Abierta |
| P7 | Tensión del pack lleno y corte de celda mínimo para rodar | Abierta |
| P8 | Horario: inicio, comida y fin (para repartir los Ah) | Abierta |
| P9 | Prueba 0: ¿con qué se descarga y a qué corriente? | **Cerrada**: fuente bidireccional, 25 A, hasta 2.6 V en la celda mínima |
| P13 | Prueba 0: ¿la fuente va directa a bornes o pasa por el contactor? El BMS dispara a 2.7 V/celda (antes del corte de 2.6 V) | Abierta |
| P10 | T motor máxima al salir de box (para que las tandas sean comparables) | Abierta |
| P11 | Trazado 3: sentido, meta (la longitud ya está: 2950 m) → [`FK1.md`](FK1.md) | Abierta |
| P12 | Unidades del Sevcon: ¿Id/Iq y Ud/Uq son de pico o RMS? | Abierta |

---

## 10. Antes de salir hacia el circuito (firmware)

* [x] `GPS_UART_SELECT` = **6** (probado con el GPS real el 2026-12-03; falta hacer commit).
* [ ] `FEATURE_SIM_DATA_ENABLE` = **0**. Flashear la imagen normal (la placa puede tener la de SIM).
* [ ] Grabación probada en la moto: REC en rojo y `.bin` legible con FK1_Telemetry.
* [ ] Los DCF D0–D4 preparados, comparados con CFD_Sevcon y copiados al portátil del DVT.
* [ ] FK1_Viewer funcionando en el portátil del box (`FK1_Viewer.bat`).
