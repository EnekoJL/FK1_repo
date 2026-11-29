# Resumen del TFE «Caracterització dels paràmetres d'un motor PMSM per Motostudent»

> Copia en castellano para el equipo. Datos del motor oficial **CIRCE-MS2425**
> obtenidos por simulación (FEMM + MATLAB), con algunos ensayos de
> EPowerLabs. Guía oficial del motor y valores vinculantes: [README.md](README.md).

## Fuente

| Campo | Valor |
|---|---|
| Autor | Max Miret Delgado |
| Director | Carlos López Torres |
| Título | *Caracterització dels paràmetres d'un motor PMSM per Motostudent* (memoria, en catalán) |
| Universidad | UPC, Escola Superior d'Enginyeries Industrial, Aeroespacial i Audiovisual de Terrassa (ESEIAAT). Grau en Enginyeria en Tecnologies Industrials |
| Convocatoria | Prórroga otoño 2025 |
| Fichero | [TFE_MaxMiretDelgado.pdf](TFE_MaxMiretDelgado.pdf) (66 páginas) |

**Motor:** es el **CIRCE-MS2425**, el mismo modelo que la guía oficial
MS2627. Lo dicen las tablas y los títulos de las figuras. El texto también
pone «CIRCE-MS2223» en §3.1, §4.6.1, §7.1.2, §7.3.2 y en los pies de las
figuras 7.4 y 7.5, pero los títulos de esas figuras dicen MS2425, así que
parece un resto de una edición anterior. El presupuesto (Taula 9.1) incluye un
«Motor MotEnergy ME1616 (equivalent CIRCE-MS2425)» sin más explicación.

**Convenciones de este resumen:**
* «p.» = página impresa del TFE; la página del PDF es esa más 10.
* **calculado** = valor que no está en el TFE: lo he sacado yo con la
  fórmula indicada.
* **leído de figura** = valor aproximado leído en una gráfica (no viene en el
  texto).
* Modelo dq del TFE: transformada de Clarke con amplitud conservada
  (factor 2/3), así que las corrientes y flujos dq son **valores de pico**. La
  LUT (Taula 8.1) y la Fig. 7.1 están en **A RMS**.

**Tipo de trabajo:** simulación magnetostática 2D (FEMM 4.2, automatizada con
Lua) y cálculo analítico en MATLAB. El autor **no ensaya el motor** (§1.2 lo
deja fuera del alcance). Los únicos datos experimentales son 9 puntos de
rendimiento de un informe privado de EPowerLabs (ref. [13]), medidos con un
inversor EPowerLabs E160. El TFE declara que usó IA generativa (Claude Sonnet
4.6) para redactar y para fragmentos de código (p. III).

---

## Parámetros clave

| Parámetro | Símbolo | Valor | Unidad | Condición | Fuente |
|---|---|---|---|---|---|
| Tipo de máquina | — | IPMSM trifásico, imanes interiores en V | — | — | Taula 4.1, §4.6.1, p. 17–19 |
| Polos / pares de polos | 2p / p | 10 / **5** | — | — | Taula 4.1, eq. 4.14, p. 17 |
| Ranuras del estátor | Q | 12 | — | — | Taula 4.1, p. 17 |
| Devanado | — | concentrado de paso fraccionario (FSCW 12s/10p), q = 0,4 ranuras/polo/fase | — | — | §4.5.1, p. 17 |
| Factor de devanado | k_w | 0,933 | — | fundamental | eq. 4.15, p. 18 |
| Vueltas por bobina | N | 12 (interpretación de la etiqueta FEMM «L1:12») | — | — | Fig. 4.1, p. 19 (leído de figura) |
| Imanes | — | NdFeB N30EH, B_r ≈ 1,08 T, µ_r ≈ 1,05, H_c ≈ 860 kA/m | — | **modelados a 140 °C** | §4.6.3, p. 20 |
| Chapa | — | US Steel Type 2-S, 0,457 mm (0,018 in), ~3 % Si | — | — | §4.6.4, p. 21 |
| Flujo de imanes (tabla) | ψ_PM | **0,03303** | Wb | FEA, valor que usa el resto del TFE | Taula 5.1, p. 29; conclusiones p. 53 |
| Flujo de imanes (texto) | ψ_PM | **0,0948 ± 0,0008** | Wb | FEA en vacío (es la misma magnitud: contradice la tabla) | §5.4.1, p. 27 |
| Inductancia eje d (media) | L_d | 54,13 | µH | FEA, media sobre 0–600 A pico | Taula 5.1, p. 29 |
| Inductancia eje q (media) | L_q | 61,73 | µH | FEA, media sobre 0–600 A pico | Taula 5.1, p. 29 |
| L_d, L_q a corriente baja | L_d / L_q | ≈ 67 / ≈ 84 | µH | I_s → 0 | Fig. 5.4, p. 28 (leído de figura) |
| L_d, L_q a 600 A pico | L_d / L_q | ≈ 48,5 / ≈ 54 | µH | saturación | Fig. 5.4, p. 28 (leído de figura) |
| Saliencia | L_q/L_d | 1,14 (≈ 1,25 a corriente baja, leído de figura) | — | — | Taula 5.1, p. 29 |
| Resistencia de fase | R_s | **no se da el valor**: solo dice «medida experimentalmente a 22 °C» | Ω | 22 °C | §3.2, p. 11 |
| Inercia, rozamiento | J, B | **no se dan**: solo aparecen como símbolos | — | — | eq. 4.5, p. 15 |
| Constante de par (modelo) | K_t | 0,350 (**calculado**: K_t = (3/2)·p·ψ_PM·√2, con i_d = 0) | N·m/A RMS | ψ_PM = 0,03303 Wb | — |
| Constante de par (modelo, curvas) | K_t | ≈ 0,342 (**calculado**: 164,4 N·m / 481 A) y ≈ 0,352 (**calculado**: 87,9 N·m / 250 A) | N·m/A RMS | MTPA | conclusiones p. 53 |
| Constante de par (EPowerLabs) | K_t | ≈ 0,24–0,25 (**calculado** con puntos leídos: T/√(i_d² + i_q²), p. ej. 120 N·m con (−155, 461) A RMS → 486 A) | N·m/A RMS | MTPA medido, 10–120 N·m | Fig. 7.1, p. 38 (leído de figura) |
| FEM (modelo) | K_e | 21,2 entre líneas RMS = 12,2 de fase RMS (**calculado**: ω_e·ψ_PM a 1000 rpm, ω_e = 523,6 rad/s; fase pico 17,3 V) | V/krpm | ψ_PM = 0,03303 Wb | — |
| Velocidad base | n_b | **2789** (en §8.1 pone 2624) | rpm | U_DC = 126 V, MTPA (Fig. 7.2) | §6.5, Fig. 7.5, §8.1, p. 33/43/44 |
| Par máximo (modelo) | T_max | 164,4 | N·m | i_maps = 481 A RMS, hasta n_b | conclusiones p. 53, Fig. 7.5 |
| Par continuo (modelo) | T_cont | 87,9 | N·m | i_cont = 250 A RMS | conclusiones p. 53 |
| Potencia máxima (modelo) | P_max | 65,3 (el texto dice «hacia 3500 rpm»; en la Fig. 7.5 es a **6000 rpm**, con ≈ 104 N·m) | kW | 481 A RMS | p. 53, Fig. 7.5 |
| Frecuencia eléctrica | f_e | 500 a 6000 rpm, 625 a 7500 rpm | Hz | f_e = p·n/60 | eq. 4.13, p. 17; Taula 6.1 |
| Resistencia de pérdidas en el hierro | R_fe | R_fe = 2,1438·(ω/ω_0)^1,240 Ω; 0,549 Ω a 1000 rpm, 2,144 Ω a 3000 rpm, 5,064 Ω a 6000 rpm | Ω | ajuste a 9 puntos de EPowerLabs | eq. 6.10, nota de Taula 6.1, p. 32–33 |
| Rendimiento medido | η_exp | 70,4 (500 rpm) … 91,9 (5000–5500 rpm) | % | ≈ 114 N·m hasta 4000 rpm | Taula 6.2, p. 34 |
| Rendimiento modelo | η_mod | 87,3 … 97,7 (máx. del mapa 97,8) | % | mismos puntos | Taula 6.2, Fig. 7.2 |

---

## Métodos

| Qué | Cómo (según el TFE) | Dónde |
|---|---|---|
| Geometría | Modelo FEMM existente (`pppp.FEM`): 12 ranuras, rotor con imanes en V, materiales de la librería FEMM | Cap. 4, Fig. 4.1–4.2 |
| Malla y contorno | ≈ 85 000 triángulos de primer orden, 0,1 mm en el entrehierro, 2,5 mm en la culata; frontera de Neumann (∂A/∂n = 0). Dice que simula 1/6 de la máquina «con p = 3», lo que no cuadra con p = 5 (en 12s/10p la periodicidad mínima es media máquina) | §5.1, p. 22–23 |
| Eje d | Barrido Lua del ángulo del rotor de 0 a 72° en pasos de 2° y luego 0,1°, buscando el par mínimo | §5.3, p. 25 |
| ψ_PM | Simulación en vacío (I = 0) en la posición del eje d; flujo de la fase L1 con `mo_getcircuitproperties` | §5.3–5.4.1 |
| L_d, L_q | De 10 a 600 A (paso 10 A): eje d con coeficientes de fase [1; −0,5; −0,5], eje q con [0; −0,866; +0,866]; L = (Ψ − ψ_PM)/I | §5.3, List. 5.2, p. 26–27 |
| Par frente a posición | Tensor de Maxwell en el entrehierro, a corriente nominal y ángulo MTPA | §5.2.2, Fig. 5.3 |
| R_s | «Medida experimentalmente a 22 °C»; no da ni el método ni el valor | §3.2 |
| Pérdidas en el hierro | R_fe en paralelo con la rama de flujo del circuito dq; ley de potencia en ω, ajustada por mínimos cuadrados al rendimiento de 9 puntos de EPowerLabs | Cap. 6 |
| Mapas | MATLAB, modelo dq estacionario: MTPA por debajo de n_b, MCMV (círculo de corriente ∩ elipse de tensión) por encima; malla de 0 a 7500 rpm (paso 100 rpm) y de par (paso 1 N·m); u_s,max = U_DC/√3 (SVPWM) | Cap. 7 |
| LUT | Tabla (i_d, i_q) en A RMS en función de (T, n): de 10 a 120 N·m y de 500 a 6000 rpm, interpolación bilineal | Cap. 8, Taula 8.1 |
| Validación | Solo comparación del rendimiento con EPowerLabs. No hay ensayo propio de ψ_PM, L_d ni L_q | §3.4, §6.5, §8.2 |

---

## Resultados

### Saturación (Fig. 5.4, p. 28, leído de figura)

| I_s [A pico] | L_d [µH] | L_q [µH] |
|---|---|---|
| ≈ 0 | ≈ 67 | ≈ 84 |
| 100 | ≈ 60 | ≈ 71 |
| 200 | ≈ 55 | ≈ 62 |
| ≈ 354 (= 250 A RMS) | ≈ 51 | ≈ 57 |
| 600 | ≈ 48,5 | ≈ 54 |

Las inductancias caen ≈ 28 % (L_d) y ≈ 36 % (L_q) entre vacío y 600 A pico.
El autor considera la saturación significativa por encima de 200 A (§5.4.4).

### Densidad de flujo (§5.2.1, p. 23)

Entrehierro ≈ 0,85 T; dientes del estátor 1,75–1,85 T a corriente máxima;
culata del rotor 1,2–1,5 T; puentes de los imanes 1,9–2,0 T (saturados).

### Par frente al ángulo de corriente (Fig. 5.3, p. 24, leído de figura)

Par total máximo ≈ 53 N·m hacia 108° (par de imán ≈ 50 N·m, par de
reluctancia ≈ ±9 N·m, es decir ≈ 18 % del pico) a la «corriente nominal».
Este ≈ 53 N·m coincide con los 50 N·m nominales de la guía, pero **no cuadra**
con los 87,9 N·m a 250 A RMS de las conclusiones del mismo TFE.

### Par y potencia: modelo frente a EPowerLabs

Puntos medidos (Taula 6.2, p. 34). La potencia es **calculada** con
P = T·2π·n/60.

| n [rpm] | T medido [N·m] | P **calculada** [kW] | η_exp [%] | η_mod [%] | T modelo, envolvente 481 A [N·m] (Fig. 7.5, leído) |
|---|---|---|---|---|---|
| 500 | 114,7 | 6,0 | 70,4 | 87,3 | ≈ 160 |
| 1000 | 114,0 | 11,9 | 81,0 | 91,4 | ≈ 162 |
| 2000 | 113,4 | 23,8 | 87,5 | 93,8 | ≈ 164 |
| 3000 | 114,2 | 35,9 | 89,7 | 94,8 | ≈ 164 |
| 4000 | 114,1 | 47,8 | 90,8 | 96,5 | ≈ 145 |
| 4500 | 102,1 | 48,1 | 91,6 | 96,9 | ≈ 133 |
| 5000 | 92,4 | 48,4 | 91,9 | 97,3 | ≈ 121 |
| 5500 | 83,0 | 47,8 | 91,9 | 97,5 | ≈ 112 |
| 6000 | 75,4 | 47,4 | 91,2 | 97,7 | ≈ 104 |

* Los datos medidos muestran ≈ 114 N·m constantes hasta 4000 rpm y luego
  **potencia constante ≈ 48 kW** de 4000 a 6000 rpm (calculado). El TFE no
  dice la tensión DC ni la corriente de esos ensayos.
* El modelo sobreestima el rendimiento en todos los puntos (error medio 9 %,
  24 % a 500 rpm, ≈ 6 % por encima de 2000 rpm) y el par máximo en un
  ≈ 40 %.
* Fig. 7.2 (U_DC = 126 V, 250 A RMS): η máx. del modelo 97,8 %, η máx.
  experimental 92,2 % (la tabla da 91,9 %).

### Corrientes MTPA medidas frente al modelo (Fig. 7.1, p. 38, leído de figura, A RMS)

| T [N·m] | EPowerLabs (i_d, i_q) | Modelo LUT a 500 rpm (Taula 8.1) |
|---|---|---|
| 10 | (−2, 40) | (−0, 29) |
| 50 | (−35, 200) | (−7, 142) |
| 70 | (−68, 278) | (−13, 199) |
| 90 | (−103, 355) | (−21, 255) |
| 110 | (−140, 437) | (−31, 311) |
| 120 | (−155, 461) | (−37, 338) |

El motor real necesita ≈ 40 % más corriente que el modelo para el mismo par,
y bastante más i_d negativa. La curva MTPA del modelo pasa lejos de los puntos
medidos.

### Pérdidas en el hierro (Fig. 6.2, p. 34, leído de figura)

De ≈ 0,2 kW a baja velocidad a un máximo de **≈ 1,6 kW hacia 3000–3500 rpm
con par alto**. En debilitamiento de campo (> 4500 rpm) bajan a ≈ 0,8–1,1 kW.
El TFE no cuantifica las pérdidas mecánicas (no están en el modelo).

### Debilitamiento de campo (§8.1.2, Taula 8.1)

Por debajo de 2000 rpm, |i_d| es pequeña (hasta −37 A RMS a 120 N·m): la MTPA
es casi i_d = 0. A partir de 4000 rpm |i_d| crece mucho: 50 N·m a 6000 rpm
piden i_d = −179 A, y 100 N·m a 6000 rpm piden −378 A RMS. Por encima de
≈ 5000 rpm la LUT ya no tiene puntos de 110–120 N·m. Las celdas marcadas (*)
superan los 250 A RMS continuos.

---

## Comparación con la guía oficial ([README.md](README.md))

| Dato | Guía oficial MS2627 | TFE | Comentario |
|---|---|---|---|
| Polos | «5 poles» | 10 polos = **5 pares** | El TFE confirma que el «5» de la guía son **pares de polos** |
| Tensión DC | 126 V | 100 V nominal (máx. 140 V) en Taula 4.1; 126 V en requisitos y Fig. 7.2 | **140 V supera el límite reglamentario de 126 V** |
| Corriente | 250 A RMS nominal / 500 A RMS pico | 250 A RMS / **600 A** (Taula 2.1, 4.1); mapas a 481 A RMS | El TFE usa más corriente que la guía |
| Par | 50 N·m / 100 N·m | Modelo 87,9 / **164,4 N·m**; medido ≈ 115 N·m | El modelo duplica casi la guía; lo medido supera el pico oficial |
| Potencia | 22 kW / 40 kW | 22 kW / 48 kW (Taula 4.1); modelo 65 kW; medido ≈ 48 kW (calculado) | Lo medido supera en un 20 % el pico oficial |
| Velocidad | 4500 / 6000 rpm | Máx. 7500 rpm (Taula 4.1); mapas hasta 6000 | **7500 rpm supera el máximo oficial** |
| K_t | 0,22 N·m/A RMS (I < I_nom) | Modelo ≈ 0,35 (calculado); EPowerLabs ≈ 0,245 (calculado de figura) | **Mayor discrepancia**: el ψ_PM del modelo es demasiado alto |
| K_e | 16,74 V AC/1000 rpm (no dice si es entre líneas o de fase) | Modelo 21,2 V entre líneas RMS / 12,2 V de fase RMS por krpm (calculado) | Si 16,74 es entre líneas RMS → ψ_PM ≈ 0,0261 Wb (**calculado**: ψ = K_e·√2/(√3·ω_e)) |
| ψ_PM equivalente | — | 0,03303 Wb (tabla) / 0,0948 Wb (texto) | Desde K_t oficial: ψ = 0,22/(7,5·√2) ≈ **0,0207 Wb** (calculado). Desde K_e: 0,0261 Wb (calculado). Ninguna coincide con el TFE, y el K_t y el K_e oficiales tampoco son coherentes entre sí |
| R_s | 2,7 mΩ/fase | No da el valor | — |
| L | 62–100 µH a 1 kHz | L_d 54 / L_q 62 µH de media; 67 / 84 µH a corriente baja | Los valores a corriente baja caen dentro del rango oficial |
| Temperatura | Motor máx. 130 °C (KTY84-130) | Imanes simulados a 140 °C; sin estudio térmico | Son temperaturas distintas (imán y devanado), pero no hay modelo térmico |
| Refrigeración, masa | 6 L/min, 26 kg | No tratadas | — |

### Incoherencias internas del TFE (ojo antes de usar números)

* ψ_PM vale 0,0948 Wb en §5.4.1 y 0,03303 Wb en la Taula 5.1. Los cálculos
  usan 0,03303.
* n_b vale 2789 rpm en §6.5, §8.1.3 y Fig. 7.5, y 2624 rpm en §8.1.
* En las conclusiones, P_max = 65,3 kW «hacia 3500 rpm» daría ≈ 178 N·m
  (calculado), más que T_max = 164 N·m. En la Fig. 7.5 los 65 kW están a
  6000 rpm.
* Afirma que es un motor «de velocidad finita (ψ_PM/L_d ≫ i_maps)». Pero
  ψ_PM/L_d = 0,03303/54,13 µH ≈ 610 A pico ≈ 431 A RMS (calculado), **menor**
  que los 481 A RMS de los mapas: con sus propios números, la corriente
  característica queda dentro del círculo de corriente y la zona MTPV sería
  alcanzable.
* Ley de R_fe: el texto dice que ω_0 corresponde a 1000 rpm, pero los valores
  que da (0,549 Ω a 1000 rpm y 5,064 Ω a 6000 rpm) solo salen con ω_0 a
  **3000 rpm**. La columna «calibrat» de la Taula 6.1 (p. ej. 9,899 Ω a
  6000 rpm) tampoco sigue la ley.
* La Taula 2.1 da una tensión de fase máxima de 89 V RMS (= 126/√2). Con
  SVPWM el máximo de fase es U_DC/√6 ≈ 51 V RMS (calculado).
* Nombre del motor: mezcla MS2223 y MS2425 (ver «Fuente»).

---

## Qué significa para el Sevcon y para el AMS

1. **Pares de polos = 5.** Es el valor del Sevcon. f_e = 500 Hz a 6000 rpm.
2. **No cargar la LUT del TFE en el Sevcon tal cual.** Se basa en un
   K_t ≈ 0,35 N·m/A RMS, mientras que el motor medido da ≈ 0,245 N·m/A RMS.
   Con esa LUT el par real sería ≈ 30 % menor que el pedido en la zona MTPA
   (calculado: 0,245/0,35 ≈ 0,70), y el reparto i_d/i_q en debilitamiento de
   campo no sería correcto.
3. **Parámetros de partida para la configuración del Sevcon** (para confirmar
   en el banco): R_s = 2,7 mΩ (guía oficial; el TFE no lo da), L_d ≈ 54 µH y
   L_q ≈ 62 µH (FEA, medias; 67 / 84 µH a corriente baja), flujo a partir del
   K_e oficial y medido (≈ 0,026 Wb si es entre líneas RMS). Ni 0,033 ni
   0,095 Wb.
4. **Límites de corriente y velocidad:** usar la guía oficial (250 / 500 A
   RMS, 6000 rpm, 126 V). Los 600 A, 7500 rpm y 140 V del TFE superan el
   reglamento y la guía.
5. **Sobretensión por la FEM a alta velocidad** (calculado). La tensión pico
   entre líneas llega a 126 V hacia **≈ 5300 rpm** con el K_e oficial (si es
   entre líneas RMS: 16,74·√2 = 23,7 V/krpm), o hacia ≈ 4200 rpm con el ψ_PM
   del TFE. Por encima de esa velocidad, si el inversor se corta en
   debilitamiento de campo, los diodos rectifican la FEM hacia el pack sin
   control. Esto encaja con la advertencia de la guía («126 V sin margen»).
   En el AMS: registrar en el SD la tensión del bus DC y la corriente del
   pack (IVT-S) a la mayor frecuencia posible, para ver esos picos y poder
   demostrar que se respetaron los límites (guía §6.1, Backlog R1/R2).
6. **Rendimiento real 70–92 %, no 97 %.** Para estimar energía y pérdidas
   desde la potencia de batería, usar los datos medidos. Las pérdidas en el
   hierro llegan a ≈ 1,6 kW, y además están las del cobre: hay que vigilar la
   temperatura del motor (KTY84 en el pin 33 del Sevcon, máx. 130 °C) y el
   circuito de refrigeración.

---

## Limitaciones y puntos para confirmar en el banco

| Punto | Por qué | Ensayo propuesto |
|---|---|---|
| ψ_PM / K_e | El TFE da dos valores incompatibles; la guía no dice si su K_e es entre líneas o de fase | Arrastrar el motor (o dejarlo en giro libre) y medir la FEM entre líneas en vacío con osciloscopio a varias velocidades |
| K_t | Modelo 0,35, medido ≈ 0,245, guía 0,22 N·m/A RMS | Par frente a corriente en banco dinamométrico, o comparar el par estimado del Sevcon con la corriente |
| R_s | El TFE no da el valor | Medida a 4 hilos (kelvin) en continua, anotando la temperatura (KTY84) |
| L_d, L_q | Solo FEA 2D (sin efectos de extremo) | Puente LCR, o el procedimiento de caracterización del inversor, a varias posiciones del rotor |
| Térmica | Sin modelo térmico (lo deja como trabajo futuro) | Registrar la temperatura del motor y del refrigerante en las sesiones |
| Pérdidas mecánicas, J, B | No modeladas ni medidas | Ensayo de deceleración en giro libre |
| Datos EPowerLabs | Informe privado; sin tensión DC, temperatura ni corriente de cada punto | Pedir el informe original si se puede |
| Figuras | Los valores leídos de figuras (Fig. 5.3, 5.4, 6.2, 7.1, 7.5) son aproximados | — |

Conclusión del propio autor (p. 53–54): considera la metodología válida para
generar las LUT del control FOC (error medio de rendimiento del 9 %). Propone
como trabajo futuro medir en banco ψ_PM, L_d y L_q, hacer simulaciones
transitorias para las pérdidas en el hierro, implementar el control en tiempo
real y hacer un estudio térmico.
