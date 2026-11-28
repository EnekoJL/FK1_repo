/**
 * @file    AMS_task_config.h
 * @brief   Compile-time enable flags of the RTOS tasks (Testing_FK1).
 *
 *  Copied from AMS_GitHub and trimmed: Testing_FK1 has no LiveLink, no pump
 *  and no USB recovery mode. Set a flag to 0 and the task exits at once
 *  (osThreadExit in its main.c body): its Broker domain then goes stale and
 *  the dashboard shows "---" for it.
 *
 *    - TASK_ADC_ENABLE      : ADC1 = 12 V battery (PB1), MCU temperature, VREFINT
 *    - TASK_SD_CARD_ENABLE  : SD binary logger (recording toggled by the Aux button)
 *    - TASK_CAN_ENABLE      : CAN2 RX: Sevcon inverter + IVT-S current sensor
 *    - TASK_GPS_ENABLE      : GPS NMEA on the UART chosen by GPS_UART_SELECT
 *    - TASK_BMS_ENABLE      : LTC6813 BMS on SPI2 + BMS_OK / CHARGE_OK safety outputs
 *
 *  FEATURE_SIM_DATA_ENABLE — BENCH ONLY, NEVER 1 ON THE BIKE.
 *    1 = AMS_Sim_Task invents a riding session (Algorithms/AMS_sim_lap.c):
 *        12 V / MCU ADC, GPS, BMS (28 cells, 5 NTCs) and the Sevcon / IVT-S
 *        CAN frames. The real ADC, GPS and BMS tasks do not run (one writer
 *        per Broker domain); the CAN task runs without CAN2 and decodes the
 *        simulated frames. Dashboard, buttons, SD recording, Algorithms task
 *        and Broker stay real. BMS_OK / CHARGE_OK (PG10 / PG11) stay LOW: the
 *        safety loop is never closed on invented data. Shows: the SIM chip
 *        on the dashboard, a console line at boot, FW_BUILD_FLAG_SIM_DATA in
 *        every SD file header, and SD files named 20260101_HHMMSS.bin.
 *    Set it here, or build with -DFEATURE_SIM_DATA_ENABLE=1.
 *
 *  GPS_UART_SELECT — which UART the GPS task reads (115200 8N1).
 *    6 = USART6, PC6 TX / PC7 RX, DMA2 Stream1: the GPS module (bike).
 *    3 = USART3, PB10 / PB11 = ST-LINK USB virtual COM port: a GPS emulator
 *        on the PC (bench). Interrupt reception (HAL_UARTEx_ReceiveToIdle_IT,
 *        no DMA). USART3 is also the AMS_LOG console: the console lines go to
 *        the emulator, and PuTTY cannot open the same COM port meanwhile.
 *    Set it here, or build with -DGPS_UART_SELECT=3.
 *
 * @author  Eneko Juanena
 */
#ifndef AMS_TASK_CONFIG_H_
#define AMS_TASK_CONFIG_H_

#define TASK_ADC_ENABLE          1  /**< ADC1: 12 V, MCU temp       */
#define TASK_SD_CARD_ENABLE      1  /**< SD Card / Logger task      */
#define TASK_CAN_ENABLE          1  /**< CAN2 RX: inverter + IVT-S  */
#define TASK_GPS_ENABLE          1  /**< GPS NMEA task              */
#define TASK_BMS_ENABLE          1  /**< LTC6813 BMS task (SPI2)    */

#ifndef FEATURE_SIM_DATA_ENABLE
#define FEATURE_SIM_DATA_ENABLE  1  /**< BENCH ONLY: invented data (AMS_Sim_Task) */
#endif

#ifndef GPS_UART_SELECT
#define GPS_UART_SELECT          3  /**< 6 = GPS module (PC6/PC7), 3 = PC emulator (ST-LINK VCP) */
#endif
#if (GPS_UART_SELECT != 3) && (GPS_UART_SELECT != 6)
#error "GPS_UART_SELECT must be 3 (USART3, ST-LINK VCP) or 6 (USART6, PC6/PC7)"
#endif

/* Derived (do not edit): which tasks really run */
#define AMS_RUN_ADC_TASK  (TASK_ADC_ENABLE && !FEATURE_SIM_DATA_ENABLE)
#define AMS_RUN_GPS_TASK  (TASK_GPS_ENABLE && !FEATURE_SIM_DATA_ENABLE)
#define AMS_RUN_BMS_TASK  (TASK_BMS_ENABLE && !FEATURE_SIM_DATA_ENABLE)
#define AMS_RUN_CAN_TASK  (TASK_CAN_ENABLE || FEATURE_SIM_DATA_ENABLE)   /* decodes the simulated frames */

#endif /* AMS_TASK_CONFIG_H_ */
