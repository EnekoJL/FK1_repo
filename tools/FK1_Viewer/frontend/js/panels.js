// Fixed panels. One unit per panel (one y axis: no dual-axis charts).
// Colours: categorical slots in fixed order (--s1..--s7); a target and its
// measured value share the slot, the target is dashed. Single-series panels
// use the domain accent.
//   series: { ch, slot?, dash?, on? }   on:false = off by default

export const PANELS = [
  { id: "speed", title: "Velocidad", unit: "km/h", domain: "power",
    series: [{ ch: "gps.speed_kmh" }] },
  { id: "rpm", title: "RPM", unit: "rpm", domain: "power",
    series: [{ ch: "inverter.rpm" }] },
  { id: "throttle", title: "Acelerador", unit: "%", domain: "power", height: 110,
    series: [{ ch: "inverter.throttle_pct" }] },
  { id: "torque", title: "Par", unit: "Nm", domain: "power",
    series: [{ ch: "inverter.torque_demand_Nm", slot: 1, dash: true }, { ch: "inverter.torque_actual_Nm", slot: 1 }] },
  { id: "idq", title: "Corrientes Id / Iq", unit: "A", domain: "control",
    series: [
      { ch: "inverter.target_id_A", slot: 1, dash: true }, { ch: "inverter.id_A", slot: 1 },
      { ch: "inverter.target_iq_A", slot: 2, dash: true }, { ch: "inverter.iq_A", slot: 2 },
      { ch: "inverter.motor_current_rms_A", slot: 3, on: false },
    ] },
  { id: "udq", title: "Tensiones Ud / Uq", unit: "V", domain: "control",
    series: [{ ch: "inverter.ud_V", slot: 1 }, { ch: "inverter.uq_V", slot: 2 }] },
  { id: "batt_v", title: "Tensión batería", unit: "V", domain: "battery",
    series: [{ ch: "inverter.battery_voltage_V", slot: 1 }, { ch: "bms.pack_V", slot: 2 }] },
  { id: "batt_i", title: "Corriente batería (Sevcon)", unit: "A", domain: "battery",
    series: [{ ch: "inverter.inverter_battery_current_A" }] },
  { id: "power", title: "Potencia", unit: "kW", domain: "battery",
    series: [{ ch: "inverter.power_kW" }] },
  { id: "cells", title: "Celdas", unit: "V", domain: "cells", cells28: true,
    series: [{ ch: "bms.cell_min_V", slot: 1 }, { ch: "bms.cell_max_V", slot: 2 }] },
  { id: "cell_delta", title: "Desequilibrio de celdas", unit: "mV", domain: "cells", height: 110,
    series: [{ ch: "bms.cell_delta_mV" }] },
  { id: "temp_drive", title: "Temperaturas motor / inversor", unit: "°C", domain: "thermal",
    series: [{ ch: "inverter.motor_temp_C", slot: 1 }, { ch: "inverter.heatsink_temp_C", slot: 2 },
             { ch: "adc.mcu_temp_C", slot: 3, on: false }] },
  { id: "temp_pack", title: "Temperaturas batería (NTC)", unit: "°C", domain: "thermal",
    series: [1, 2, 3, 4, 5].map((i) => ({ ch: `bms.ntc_${i}_C`, slot: i }))
      .concat([{ ch: "bms.ntc_max_C", slot: 6, on: false }]) },
  { id: "v12", title: "Batería 12 V", unit: "V", domain: "system", height: 110,
    series: [{ ch: "adc.battery_12v_V" }] },
  { id: "logger", title: "Logger SD", unit: "ms", domain: "system", height: 110,
    series: [{ ch: "logger_stats.max_write_ms", slot: 1 }, { ch: "logger_stats.max_sync_ms", slot: 2 }] },
  { id: "ivt", title: "IVT-S (no montado)", unit: "A", domain: "ivt", onlyIfData: true, collapsed: true,
    series: [{ ch: "ivt.pack_current_A" }] },
];

export const CELL_IDS = Array.from({ length: 28 }, (_, i) => `bms.cell_${String(i + 1).padStart(2, "0")}_V`);

/** Channels shown by some fixed panel (the "Otro canal" picker offers the rest). */
export function channelsInPanels() {
  const ids = new Set(CELL_IDS);
  PANELS.forEach((p) => p.series.forEach((s) => ids.add(s.ch)));
  return ids;
}
