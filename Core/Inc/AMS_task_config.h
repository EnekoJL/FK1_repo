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
 *    - TASK_GPS_ENABLE      : GPS NMEA on USART6 (PC6/PC7, DMA)
 *    - TASK_BMS_ENABLE      : LTC6813 BMS on SPI2 + BMS_OK / CHARGE_OK safety outputs
 *
 * @author  Eneko Juanena
 */
#ifndef AMS_TASK_CONFIG_H_
#define AMS_TASK_CONFIG_H_

#define TASK_ADC_ENABLE          1  /**< ADC1: 12 V, MCU temp       */
#define TASK_SD_CARD_ENABLE      1  /**< SD Card / Logger task      */
#define TASK_CAN_ENABLE          1  /**< CAN2 RX: inverter + IVT-S  */
#define TASK_GPS_ENABLE          1  /**< GPS NMEA task (USART6)     */
#define TASK_BMS_ENABLE          1  /**< LTC6813 BMS task (SPI2)    */

#endif /* AMS_TASK_CONFIG_H_ */
