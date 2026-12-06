#include <gui/model/DemoDataSource.hpp>
#include <string.h>

namespace
{
const uint32_t TICKS_PER_SECOND = 60;
const uint32_t BMS_PERIOD_TICKS = 6;           // BMS publishes at 10 Hz
const uint32_t STALE_WINDOW_TICKS = 20 * TICKS_PER_SECOND;
const uint32_t STALE_START_TICK = 10 * TICKS_PER_SECOND;
const uint32_t STALE_DURATION_TICKS = 3 * TICKS_PER_SECOND;
const int32_t PACK_RESISTANCE_mOhm = 25;
const int32_t LOW_CELL_INDEX = 6;              // shown as cell #7
const int32_t LOW_CELL_OFFSET_mV = -450;
const int32_t HOT_NTC_INDEX = 2;               // shown as NTC #3
const int32_t OPEN_NTC_INDEX = 4;              // shown as NTC #5

/** One piece of the demo lap: rpm moves linearly to rpmEnd, throttle steps to its value. */
struct LapSegment
{
    uint32_t durationTicks;
    int32_t rpmEnd;
    int32_t throttle_percent_x10;
};

const LapSegment LAP[] = {
    { 180, 6800, 1000 },   // full throttle into the red zone
    {  90, 2200, -700 },   // braking with regen
    { 150, 5200,  800 },
    {  60, 4900,    0 },   // coasting
    { 150, 6600, 1000 },   // red zone again
    { 120, 1500, -900 },   // hard braking
    { 180, 4000,  450 },
    { 120, 4300,  350 },   // cruising
    { 120, 1500, -500 },
    {  90, 1500,  150 },   // hairpin
};
const uint32_t LAP_SEGMENTS = sizeof(LAP) / sizeof(LAP[0]);

/** 0 -> amplitude -> 0 over one period (integer, deterministic). */
int32_t triangle(uint32_t tick, uint32_t period, int32_t amplitude)
{
    const uint32_t phase = tick % period;
    const uint32_t half = period / 2;
    if (phase < half)
    {
        return amplitude * (int32_t)phase / (int32_t)half;
    }
    return amplitude * (int32_t)(period - phase) / (int32_t)half;
}

/** rpm and throttle of the lap at this tick. */
void lapAt(uint32_t tick, int32_t& rpm, int32_t& throttle_percent_x10)
{
    uint32_t lapTicks = 0;
    for (uint32_t i = 0; i < LAP_SEGMENTS; i++)
    {
        lapTicks += LAP[i].durationTicks;
    }

    uint32_t t = tick % lapTicks;
    int32_t rpmStart = LAP[LAP_SEGMENTS - 1].rpmEnd;
    for (uint32_t i = 0; i < LAP_SEGMENTS; i++)
    {
        const LapSegment& segment = LAP[i];
        if (t < segment.durationTicks)
        {
            rpm = rpmStart + (segment.rpmEnd - rpmStart) * (int32_t)t / (int32_t)segment.durationTicks;
            throttle_percent_x10 = segment.throttle_percent_x10;
            return;
        }
        t -= segment.durationTicks;
        rpmStart = segment.rpmEnd;
    }
    rpm = rpmStart;
    throttle_percent_x10 = 0;
}

int32_t absolute(int32_t value)
{
    return (value < 0) ? -value : value;
}

/* FILES page: older log files on the "card" (UTC start, as in the names).
 * {has_time, recording, duration kind, month, day, hour, minute, second, year, index, size, duration} */
const DashboardFile_t DEMO_OLD_FILES[] = {
    {true, false, DASHBOARD_FILE_DURATION_EXACT, 12, 6, 11, 5, 40, 2026, 0, 8364032u, 1394u},
    {true, false, DASHBOARD_FILE_DURATION_EXACT, 12, 6, 9, 30, 5, 2026, 1, 2457600u, 412u},
    {true, false, DASHBOARD_FILE_DURATION_ESTIMATED, 12, 5, 23, 42, 10, 2026, 0, 14864384u, 2477u},
    {true, false, DASHBOARD_FILE_DURATION_EXACT, 12, 5, 16, 0, 0, 2026, 0, 524288u, 87u},
    {false, false, DASHBOARD_FILE_DURATION_ESTIMATED, 0, 0, 0, 0, 0, 0, 7, 3600384u, 600u},
    {false, false, DASHBOARD_FILE_DURATION_NONE, 0, 0, 0, 0, 0, 0, 6, 0u, 0u},
    {true, false, DASHBOARD_FILE_DURATION_EXACT, 12, 3, 17, 12, 30, 2026, 0, 61440u, 10u},
};
const uint8_t DEMO_OLD_FILE_COUNT = sizeof(DEMO_OLD_FILES) / sizeof(DEMO_OLD_FILES[0]);
const uint16_t DEMO_FILES_ON_CARD = 23;          /* the rest are older, not listed      */
const uint32_t DEMO_RECORDINGS_SHOWN = 3;        /* demo recordings kept on top         */
const uint32_t DEMO_REC_START_S = 8;             /* recording phase of the 60 s cycle   */
const uint32_t DEMO_REC_END_S = 50;
const uint32_t DEMO_LOG_RATE_B_PER_S = 6000;
const uint32_t DEMO_BLOCK_B = 4096;              /* the logger writes 4 KB blocks        */
const uint32_t DEMO_START_UTC_S = 14u * 3600u + 32u * 60u;   /* same as stepGps()       */

/** Demo recording k of the 60 s SD cycle (started at k * 60 + 8 s). */
DashboardFile_t demoRecording(uint32_t k, uint32_t elapsed_s, bool recording)
{
    DashboardFile_t file;
    memset(&file, 0, sizeof(file));
    const uint32_t start = DEMO_START_UTC_S + k * 60u + DEMO_REC_START_S;
    file.b_has_time = true;
    file.b_recording = recording;
    file.e_duration = DASHBOARD_FILE_DURATION_EXACT;
    file.ui16_year = 2026;
    file.ui8_month = 12;
    file.ui8_day = 6;
    file.ui8_hour = (uint8_t)((start / 3600u) % 24u);
    file.ui8_minute = (uint8_t)((start / 60u) % 60u);
    file.ui8_second = (uint8_t)(start % 60u);
    file.ui32_duration_s = elapsed_s;
    file.ui32_size_B = (elapsed_s * DEMO_LOG_RATE_B_PER_S) / DEMO_BLOCK_B * DEMO_BLOCK_B;
    return file;
}
} // namespace

DemoDataSource::DemoDataSource()
    : tick(0), throttle_percent_x10(0)
{
    memset(&data, 0, sizeof(data));
    stepPowertrain();
    stepBattery();  // tick 0 is a BMS tick: cells, NTCs and stats are filled
    stepSensors();
    stepGps();
    stepSystem();
    stepFiles();
    stepFreshness();
}

void DemoDataSource::step()
{
    tick++;
    stepPowertrain();
    stepBattery();
    stepSensors();
    stepGps();
    stepSystem();
    stepFiles();
    stepFreshness();
}

void DemoDataSource::stepPowertrain()
{
    DashboardPowertrain_t& powertrain = data.powertrain;
    int32_t rpm = 0;
    int32_t throttleTarget = 0;
    lapAt(tick, rpm, throttleTarget);

    throttle_percent_x10 += (throttleTarget - throttle_percent_x10) / 6;
    powertrain.i32_inverter_rpm = rpm;
    powertrain.i16_throttle_percent_x10 = (int16_t)throttle_percent_x10;
    powertrain.i32_torque_demand_mNm = throttle_percent_x10 * 60;  // 100 % -> 60 Nm
    powertrain.i32_actual_torque_mNm += (powertrain.i32_torque_demand_mNm - powertrain.i32_actual_torque_mNm) / 5;
    powertrain.i32_motor_current_rms_mA = absolute(powertrain.i32_actual_torque_mNm) * 100 / 22;  // Kt 0.22 Nm/A
    powertrain.i32_motor_temp_cC = 6500 + triangle(tick, 90 * TICKS_PER_SECOND, 5300);  // 65..118 degC
    powertrain.i32_heatsink_temp_cC = 4500 + triangle(tick, 110 * TICKS_PER_SECOND, 4000);  // 45..85 degC: derating red

    // Field-oriented control: Iq makes the torque, Id < 0 weakens the field above 4500 rpm.
    powertrain.i32_target_iq_mA = powertrain.i32_torque_demand_mNm * 100 / 22;
    powertrain.i32_iq_mA = powertrain.i32_actual_torque_mNm * 100 / 22;
    powertrain.i32_target_id_mA = (rpm > 4500) ? -(rpm - 4500) * 40 : 0;
    powertrain.i32_id_mA += (powertrain.i32_target_id_mA - powertrain.i32_id_mA) / 4;
    powertrain.i32_uq_mV = rpm * 9;                  // back-EMF ~ speed
    powertrain.i32_ud_mV = -powertrain.i32_iq_mA / 40;
}

void DemoDataSource::stepBattery()
{
    const int32_t rpm = data.powertrain.i32_inverter_rpm;
    const int64_t mechanical_W = (int64_t)data.powertrain.i32_actual_torque_mNm * rpm * 10472 / 100000000;
    const int64_t electrical_W = (mechanical_W > 0) ? mechanical_W * 100 / 92 : mechanical_W * 92 / 100;

    const int32_t cellOpen_mV = 3980 - triangle(tick, 120 * TICKS_PER_SECOND, 200);  // 3.78..3.98 V: regen stays < 4.2 V
    const int32_t packOpen_mV = cellOpen_mV * DASHBOARD_CELL_COUNT;
    const int32_t current_mA = (int32_t)(electrical_W * 1000000 / packOpen_mV);  // positive = discharge
    const int32_t packLoaded_mV = packOpen_mV - current_mA * PACK_RESISTANCE_mOhm / 1000;

    data.powertrain.ui32_battery_voltage_mV = (uint32_t)(packLoaded_mV - 300);   // cable drop
    data.powertrain.i32_inverter_battery_current_mA = current_mA;

    if (tick % BMS_PERIOD_TICKS != 0)
    {
        return;
    }

    DashboardBms_t& bms = data.bms;
    uint32_t sum_mV = 0;
    for (uint32_t i = 0; i < DASHBOARD_CELL_COUNT; i++)
    {
        int32_t cell_mV = packLoaded_mV / (int32_t)DASHBOARD_CELL_COUNT + ((int32_t)(i * 37 % 23) - 11) * 2;
        if ((int32_t)i == LOW_CELL_INDEX)
        {
            cell_mV += LOW_CELL_OFFSET_mV + current_mA * 2 / 1000;  // weak cell sags more under load
        }
        bms.ui16_cell_mV[i] = (uint16_t)cell_mV;
        sum_mV += (uint32_t)cell_mV;
    }
    bms.ui32_pack_voltage_mV = sum_mV;
    bms.ui16_soc_percent_x10 = 0;  // placeholder in the firmware too
    bms.ui16_pec_errors = (uint16_t)(tick / (45 * TICKS_PER_SECOND));

    for (uint32_t i = 0; i < DASHBOARD_PACK_NTC_COUNT; i++)
    {
        bms.i16_pack_ntc_cC[i] = (int16_t)(3000 + triangle(tick, 150 * TICKS_PER_SECOND, 600) + (int32_t)i * 40);
    }
    bms.i16_pack_ntc_cC[HOT_NTC_INDEX] = (int16_t)(5000 + triangle(tick, 30 * TICKS_PER_SECOND, 1300));  // 50..63 degC
    if (tick % (40 * TICKS_PER_SECOND) < 5 * TICKS_PER_SECOND)
    {
        bms.i16_pack_ntc_cC[OPEN_NTC_INDEX] = DASHBOARD_TEMP_ERROR_cC;  // open NTC for 5 s
    }

    computeCellStats();
    computeThermalStats();
    bms.ui32_fault_flags = (bms.cell_stats.ui16_min_mV <= 2500) ? DASHBOARD_BMS_FAULT_CELL_VOLTAGE : 0u;
}

void DemoDataSource::computeCellStats()
{
    DashboardCellStats_t& stats = data.bms.cell_stats;
    stats.ui16_min_mV = 0xFFFF;
    stats.ui16_max_mV = 0;
    uint32_t sum_mV = 0;
    for (uint32_t i = 0; i < DASHBOARD_CELL_COUNT; i++)
    {
        const uint16_t cell_mV = data.bms.ui16_cell_mV[i];
        if (cell_mV < stats.ui16_min_mV)
        {
            stats.ui16_min_mV = cell_mV;
            stats.ui8_min_cell_id = (uint8_t)i;
        }
        if (cell_mV > stats.ui16_max_mV)
        {
            stats.ui16_max_mV = cell_mV;
            stats.ui8_max_cell_id = (uint8_t)i;
        }
        sum_mV += cell_mV;
    }
    stats.ui16_mean_mV = (uint16_t)((sum_mV + DASHBOARD_CELL_COUNT / 2) / DASHBOARD_CELL_COUNT);
}

void DemoDataSource::computeThermalStats()
{
    DashboardThermal_t& thermal = data.thermal;
    int32_t maxTemp = -100000;
    int32_t minTemp = 100000;
    int32_t sum = 0;
    int32_t count = 0;
    for (uint32_t i = 0; i < DASHBOARD_PACK_NTC_COUNT; i++)
    {
        const int32_t temp_cC = data.bms.i16_pack_ntc_cC[i];
        if (temp_cC == DASHBOARD_TEMP_ERROR_cC)
        {
            continue;  // like the firmware: a broken NTC is left out of the stats
        }
        if (temp_cC > maxTemp)
        {
            maxTemp = temp_cC;
            thermal.ui8_hottest_cell_id = (uint8_t)i;
        }
        if (temp_cC < minTemp)
        {
            minTemp = temp_cC;
        }
        sum += temp_cC;
        count++;
    }
    if (count == 0)
    {
        thermal.i16_max_cell_temp_cC = DASHBOARD_TEMP_ERROR_cC;
        thermal.i16_min_cell_temp_cC = DASHBOARD_TEMP_ERROR_cC;
        thermal.i16_avg_cell_temp_cC = DASHBOARD_TEMP_ERROR_cC;
        return;
    }
    thermal.i16_max_cell_temp_cC = (int16_t)maxTemp;
    thermal.i16_min_cell_temp_cC = (int16_t)minTemp;
    thermal.i16_avg_cell_temp_cC = (int16_t)(sum / count);
}

void DemoDataSource::stepSensors()
{
    DashboardSensors_t& sensors = data.sensors;
    sensors.i32_mcu_temp_cC = 4100 + triangle(tick, 100 * TICKS_PER_SECOND, 300);
    sensors.ui32_battery_12v_mV = (uint32_t)(12650 + triangle(tick, 50 * TICKS_PER_SECOND, 300));
}

void DemoDataSource::stepGps()
{
    DashboardGps_t& gps = data.gps;
    const uint32_t seconds = 14u * 3600u + 32u * 60u + tick / TICKS_PER_SECOND;  // starts at 14:32:00 UTC
    gps.ui8_hour = (uint8_t)((seconds / 3600u) % 24u);
    gps.ui8_minute = (uint8_t)((seconds / 60u) % 60u);
    gps.ui8_second = (uint8_t)(seconds % 60u);
    gps.i32_vel_kmh_x1000 = data.powertrain.i32_inverter_rpm * 24;   // single ratio: 6800 rpm ~ 163 km/h
    const uint32_t phase = tick % (50 * TICKS_PER_SECOND);
    gps.b_fix_valid = !(phase >= 40 * TICKS_PER_SECOND && phase < 44 * TICKS_PER_SECOND);  // 4 s outage
}

void DemoDataSource::stepSystem()
{
    data.system.b_sim_data = true;  // the PC simulator always shows invented data
    DashboardSystem_t& system = data.system;

    // SD: every 60 s -> 5 s off, armed with no card 3 s, recording 42 s, off 10 s.
    const uint32_t recPhase = tick % (60 * TICKS_PER_SECOND);
    system.b_record_armed = recPhase >= 5 * TICKS_PER_SECOND && recPhase < 50 * TICKS_PER_SECOND;
    system.b_recording = recPhase >= 8 * TICKS_PER_SECOND && recPhase < 50 * TICKS_PER_SECOND;
    system.ui8_sd_write_errors = 0;
    system.ui32_sd_dropped_records = tick / (100 * TICKS_PER_SECOND);

    // BMS_OK (PG10): LOW for 6 s every 90 s (as after 8 s of a cell-voltage fault).
    const uint32_t tripPhase = tick % (90 * TICKS_PER_SECOND);
    system.b_bms_safety_ok = !(tripPhase >= 70 * TICKS_PER_SECOND && tripPhase < 76 * TICKS_PER_SECOND);
    if (system.b_bms_safety_ok)
    {
        data.bms.ui32_fault_flags &= ~DASHBOARD_BMS_FAULT_SAFETY_OPEN;
    }
    else
    {
        data.bms.ui32_fault_flags |= DASHBOARD_BMS_FAULT_SAFETY_OPEN;  // as the BMS task does
    }
}

void DemoDataSource::stepFiles()
{
    // Each recording of the SD cycle in stepSystem() adds a file on top.
    DashboardFiles_t& files = data.files;
    const uint32_t seconds = tick / TICKS_PER_SECOND;
    const uint32_t started = (seconds >= DEMO_REC_START_S) ? (seconds - DEMO_REC_START_S) / 60u + 1u : 0u;
    files.ui8_count = 0;
    for (uint32_t i = 0; i < started && i < DEMO_RECORDINGS_SHOWN; i++)
    {
        const uint32_t k = started - 1u - i;
        const uint32_t phase = seconds - k * 60u;
        const bool recording = (i == 0u) && data.system.b_recording;
        const uint32_t elapsed = (phase < DEMO_REC_END_S ? phase : DEMO_REC_END_S) - DEMO_REC_START_S;
        files.entries[files.ui8_count++] = demoRecording(k, elapsed, recording);
    }
    for (uint8_t i = 0; i < DEMO_OLD_FILE_COUNT && files.ui8_count < DASHBOARD_FILE_ROWS; i++)
    {
        files.entries[files.ui8_count++] = DEMO_OLD_FILES[i];
    }
    files.ui16_total_files = (uint16_t)(DEMO_FILES_ON_CARD + started);
}

void DemoDataSource::stepFreshness()
{
    DashboardFreshness_t& fresh = data.fresh;
    fresh.b_powertrain_data_fresh = true;
    fresh.b_bms_data_fresh = true;
    fresh.b_adc_data_fresh = true;
    fresh.b_vehicle_data_fresh = true;
    fresh.b_gps_data_fresh = true;

    const uint32_t phase = tick % STALE_WINDOW_TICKS;
    if (phase < STALE_START_TICK || phase >= STALE_START_TICK + STALE_DURATION_TICKS)
    {
        return;
    }
    // One domain per 20 s window, in turn; the 6th window has none stale.
    switch ((tick / STALE_WINDOW_TICKS) % 6)
    {
    case 0: fresh.b_powertrain_data_fresh = false; break;
    case 1: fresh.b_bms_data_fresh = false; break;
    case 2: fresh.b_adc_data_fresh = false; break;
    case 3: fresh.b_vehicle_data_fresh = false; break;
    case 4: fresh.b_gps_data_fresh = false; break;
    default: break;
    }
}
