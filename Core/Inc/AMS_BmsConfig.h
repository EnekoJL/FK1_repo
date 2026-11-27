/**
 * @file    AMS_BmsConfig.h
 * @brief   Battery pack configuration for the new BMS: cell limits from the
 *          cell datasheet, pack geometry, NTC count and the NTC role map.
 *          Single place to change when the pack, the cell or the BMS board
 *          changes. No code depends on a number written anywhere else.
 *
 *          Cell: BAK INR2170-50D2 (21700, NMC). Source: BAK specification
 *          docs/datasheets/battery/BAK-INR2170-50D2_datasheet.pdf,
 *          P/PR03/PB-D-INR2170-50D2-ZZ, version A/00, 2026-03-20, section 4
 *          "Cell characteristics" and its notes (1)-(7).
 *
 *          Pack: 28S16P = 2 x LTC6813 (driver unchanged, the new board's
 *          ADBMS1818 is driven through it) x 14 series cells each, 16 cells
 *          in parallel per series group.
 *
 *          Testing_FK1 (adapted copy of AMS_GitHub): the bike runs the OLD
 *          (2025) BMS board of ProgramaAlcaniz_2025, so the NTC map and the
 *          safety thresholds below come from that project, not from the new
 *          BMS board:
 *            - 5 pack NTCs, all on IC 0: GPIO1, GPIO2, GPIO6, GPIO7, GPIO8
 *              (aux idx 0, 1, 6, 7, 8). The 2025 code read {0,1,5,6,7}:
 *              idx 5 is Vref2, fixed to GPIO8 (team decision 2026-11-27).
 *            - No balancing-area / critical-point NTC on that board.
 *            - Safety output (BMS_OK PG10 / CHARGE_OK PG11): 2025 limits
 *              2700 / 4300 mV and 60 C, 8 s / 20 s, made fail-safe
 *              (Algorithms/AMS_bms_safety_output.h).
 *          The cell datasheet block is kept from AMS_GitHub for reference:
 *          CHECK that the 2025 pack uses the same cell.
 */
#ifndef AMS_BMS_CONFIG_H_
#define AMS_BMS_CONFIG_H_

#include <stdint.h>

/* =========================================================================
 * Cell: BAK INR2170-50D2 (datasheet values, section 4)
 * ========================================================================= */
#define BMS_CELL_CHARGE_LIMIT_mV          4200u  /**< Ucl, normal charge end voltage */
#define BMS_CELL_ABS_MAX_mV               4250u  /**< Uup, never exceed (note 1) */
#define BMS_CELL_NOMINAL_mV               3600u
#define BMS_CELL_END_OF_DISCHARGE_mV      2500u  /**< Ude, normal discharge end voltage */
#define BMS_CELL_ABS_MIN_mV               2000u  /**< Udo, never go below under load (note 2) */
#define BMS_CELL_STORAGE_MIN_mV           3400u  /**< long-term storage window (section 9) */
#define BMS_CELL_STORAGE_MAX_mV           3600u
#define BMS_CELL_RATED_CAPACITY_mAh       4950u  /**< minimum capacity */
#define BMS_CELL_TYPICAL_CAPACITY_mAh     5000u
#define BMS_CELL_MAX_CHARGE_CURRENT_mA    15000u
#define BMS_CELL_MAX_DISCHARGE_CURRENT_mA 60000u /**< with an 80 C temperature cut */
#define BMS_CELL_MAX_AC_IR_uOhm           5000u  /**< <= 5 mOhm at 1 kHz */

/* Temperatures in centi-degrees Celsius (cC, 1 C = 100 cC) */
#define BMS_CELL_CHARGE_MIN_TEMP_cC          0   /**< Tcl */
#define BMS_CELL_CHARGE_MAX_TEMP_cC       4500   /**< Tcm */
#define BMS_CELL_DISCHARGE_MIN_TEMP_cC   (-2000) /**< Tdl */
#define BMS_CELL_DISCHARGE_MAX_TEMP_cC    6000   /**< Tdm */
#define BMS_CELL_SURFACE_MAX_CHARGE_cC    6000   /**< Tmax charging (note 4) */
#define BMS_CELL_SURFACE_MAX_DISCHARGE_cC 8000   /**< Tmax discharging (note 6) */
#define BMS_CELL_RECHARGE_RELEASE_cC      4500   /**< charge again only below (note 5) */
#define BMS_CELL_REDISCHARGE_RELEASE_cC   6000   /**< discharge again only below (note 7) */

/* =========================================================================
 * Pack geometry
 * ========================================================================= */
#define BMS_TOTAL_IC           2u                                    /**< LTC6813 in daisy chain */
#define BMS_CELLS_PER_IC       14u                                   /**< on C1..C14 of each IC */
#define BMS_SERIES_CELLS       (BMS_TOTAL_IC * BMS_CELLS_PER_IC)     /**< 28S */
#define BMS_PARALLEL_CELLS     16u                                   /**< 16P */
#define BMS_TOTAL_CELLS        BMS_SERIES_CELLS                      /**< measured voltages (one per series group) */
#define BMS_PACK_RATED_CAPACITY_mAh   (BMS_PARALLEL_CELLS * BMS_CELL_RATED_CAPACITY_mAh)    /**< 79 200 mAh */
#define BMS_PACK_TYPICAL_CAPACITY_mAh (BMS_PARALLEL_CELLS * BMS_CELL_TYPICAL_CAPACITY_mAh)  /**< 80 000 mAh */

/* =========================================================================
 * NTC thermistors (LTC6813 aux inputs)
 * ========================================================================= */
#define BMS_AUX_CH_PER_IC     9u    /**< a_codes[0..8]: GPIO1-5, Vref2, GPIO6-8 */
#define BMS_AUX_VREF2_IDX     5u    /**< a_codes[5] is Vref2, never an NTC */
#define BMS_NTC_PACK_COUNT    5u    /**< on the battery pack (2025 BMS board) */
#define BMS_NTC_TOTAL         5u    /**< pack only: no balance / critical NTC on the 2025 board */

/** What an NTC measures, i.e. where its value goes in AMS_BMS_Data_t. */
typedef enum {
    BMS_NTC_ROLE_PACK = 0,   /**< i16_pack_ntc_cC[], in table order */
    BMS_NTC_ROLE_BALANCE,    /**< i16_balance_ntc_cC (balancing resistors area) */
    BMS_NTC_ROLE_CRITICAL,   /**< i16_critical_ntc_cC (critical point of the pack) */
} AMS_BmsNtcRole_t;

/** One NTC: which IC and aux input it is wired to, and its role. */
typedef struct {
    uint8_t          ui8_ic;        /**< 0 .. BMS_TOTAL_IC-1 */
    uint8_t          ui8_aux_idx;   /**< 0 .. BMS_AUX_CH_PER_IC-1, never BMS_AUX_VREF2_IDX */
    AMS_BmsNtcRole_t e_role;
} AMS_BmsNtcMapEntry_t;

/**
 * @brief  The NTC map (BMS_NTC_TOTAL entries). PACK entries fill
 *         i16_pack_ntc_cC[] in the order they appear in the table.
 *         2025 BMS board wiring (see the file header).
 */
const AMS_BmsNtcMapEntry_t *p_BmsConfig_GetNtcMap(void);

/* =========================================================================
 * Safety output BMS_OK (PG10) / CHARGE_OK (PG11) — ProgramaAlcaniz_2025
 * limits, made fail-safe. See Algorithms/AMS_bms_safety_output.h.
 * ========================================================================= */
#define BMS_SAFETY_CELL_UV_mV          2700u   /**< 2025: cell < 2.7 V = voltage fault */
#define BMS_SAFETY_CELL_OV_mV          4300u   /**< 2025: cell > 4.3 V = voltage fault (ABOVE BMS_CELL_ABS_MAX_mV: pending decision) */
#define BMS_SAFETY_CELL_OT_cC          6000    /**< 2025: hottest NTC > 60.0 C = temperature fault */
#define BMS_SAFETY_VOLTAGE_TRIP_MS     8000u   /**< 2025: 8 consecutive 1 s samples */
#define BMS_SAFETY_TEMP_TRIP_MS        20000u  /**< 2025: 20 consecutive 1 s samples */

#endif /* AMS_BMS_CONFIG_H_ */
