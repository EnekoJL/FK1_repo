/**
 * @file    main.h  (TEST-ONLY STUB — not the real CubeMX-generated header)
 *
 * The real Core/Inc/main.h pulls in the entire STM32 HAL stack (stm32f4xx_hal.h
 * and every peripheral driver header transitively) — full of hardware register
 * definitions and ARM CMSIS core intrinsics that don't compile on a host x86
 * build. This stub declares only the specific types/macros/functions that
 * Middleware files under test actually reference, mirroring the real
 * definitions' shape exactly (same field names/types) so test code can
 * construct and pass them normally.
 *
 * Listed FIRST in project.yml's :include paths (same mechanism as
 * test/vendor_stubs/cmsis_os.h) so host test builds see this instead of the
 * real Core/Inc/main.h. TEST-ONLY — the real STM32CubeIDE target build never
 * sees this file.
 *
 * Add to this file (don't touch the real main.h) if a new file under test
 * needs another HAL type/macro/function — copy the real signature/shape
 * verbatim from the actual STM32 HAL headers.
 */
#ifndef MAIN_H_
#define MAIN_H_

#include <stdint.h>

typedef enum { HAL_OK = 0, HAL_ERROR = 1, HAL_BUSY = 2, HAL_TIMEOUT = 3 } HAL_StatusTypeDef;
typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET = 1 } GPIO_PinState;

/* Same register layout as the real stm32f469xx.h GPIO_TypeDef (volatile
 * qualifiers dropped): AMS_io_driver.c's b_IO_VerifyConfig() reads MODER. */
typedef struct {
    uint32_t MODER;
    uint32_t OTYPER;
    uint32_t OSPEEDR;
    uint32_t PUPDR;
    uint32_t IDR;
    uint32_t ODR;
    uint32_t BSRR;
    uint32_t LCKR;
    uint32_t AFR[2];
} GPIO_TypeDef;
typedef struct { uint32_t dummy; } CAN_HandleTypeDef;
/* Opaque: AMS_Pump_Control.c only passes the TIM3 handle on to the (mocked) pump driver. */
typedef struct { uint32_t dummy; } TIM_HandleTypeDef;
typedef struct { uint32_t StdId; uint32_t ExtId; uint32_t IDE; uint32_t RTR; uint32_t DLC; } CAN_RxHeaderTypeDef;

/* Values copied verbatim from stm32f4xx_hal_can.h — kept in sync by hand,
 * same reasoning as every other stub in this file (see header comment). */
#define CAN_ID_STD                  (0x00000000U)
#define CAN_ID_EXT                  (0x00000004U)
#define CAN_RTR_DATA                (0x00000000U)
#define CAN_RTR_REMOTE              (0x00000002U)
#define HAL_CAN_ERROR_RX_FOV0       (0x00000200U)

/* DMA_HandleTypeDef is opaque here — test code only ever checks whether a
 * UART_HandleTypeDef's hdmarx is NULL or non-NULL, never dereferences it. */
typedef struct { uint32_t dummy; } DMA_HandleTypeDef;

/* USART register block is opaque here: AMS_gps_driver.c only compares
 * huart->Instance against USART3/USART6. The test that owns that file
 * defines stub_USART3/stub_USART6 (test_AMS_gps_driver.c does). */
typedef struct { uint32_t dummy; } USART_TypeDef;
extern USART_TypeDef stub_USART3, stub_USART6;
#define USART3 (&stub_USART3)
#define USART6 (&stub_USART6)

/* Same values as stm32f4xx_hal_uart.h (only the two the GPS driver reads) */
typedef enum {
    HAL_UART_STATE_READY   = 0x20U,
    HAL_UART_STATE_BUSY_RX = 0x22U
} HAL_UART_StateTypeDef;

typedef struct {
    USART_TypeDef         *Instance;
    DMA_HandleTypeDef     *hdmarx; /* NULL when no DMA stream is wired for this UART */
    HAL_UART_StateTypeDef  RxState; /* AMS_gps_driver.c's error callback reads it */
} UART_HandleTypeDef;

/* Same values as stm32f469xx.h */
typedef enum { USART3_IRQn = 39, USART6_IRQn = 71 } IRQn_Type;
void HAL_NVIC_SetPriority(IRQn_Type IRQn, uint32_t PreemptPriority, uint32_t SubPriority);
void HAL_NVIC_EnableIRQ(IRQn_Type IRQn);
void HAL_NVIC_DisableIRQ(IRQn_Type IRQn);

#define GPIO_PIN_0  ((uint16_t)0x0001)
#define GPIO_PIN_1  ((uint16_t)0x0002)
#define GPIO_PIN_2  ((uint16_t)0x0004)
#define GPIO_PIN_10 ((uint16_t)0x0400)
#define GPIO_PIN_11 ((uint16_t)0x0800)
#define GPIO_PIN_12 ((uint16_t)0x1000)
#define GPIO_PIN_13 ((uint16_t)0x2000)
#define GPIO_NOPULL    0x00000000U   /* same values as stm32f4xx_hal_gpio.h */
#define GPIO_PULLUP    0x00000001U
#define GPIO_PULLDOWN  0x00000002U
#define GPIO_PIN_3  ((uint16_t)0x0008)
#define GPIO_PIN_4  ((uint16_t)0x0010)
#define GPIO_PIN_5  ((uint16_t)0x0020)
#define GPIO_PIN_6  ((uint16_t)0x0040)
#define GPIO_PIN_14 ((uint16_t)0x4000)

/* Real main.h resolves GPIOx to the register block address. Here they point
 * at plain structs that the test owning AMS_io_driver.c must define
 * (test_AMS_io_driver.c does): b_IO_VerifyConfig() reads MODER/PUPDR, so a
 * test can set those fields and check the result. HAL_GPIO_* are mocked. */
extern GPIO_TypeDef stub_GPIOA, stub_GPIOD, stub_GPIOG, stub_GPIOK;
#define GPIOA (&stub_GPIOA)
#define Boton_Azul_Pin        GPIO_PIN_0
#define Boton_Azul_GPIO_Port  GPIOA
/* Testing_FK1's CubeMX label for the same pin (PA0, blue B1) */
#define USER_BUTTON_Pin        GPIO_PIN_0
#define USER_BUTTON_GPIO_Port  GPIOA

/* LED user labels (AMS_io_driver.c's table) */
#define GPIOD (&stub_GPIOD)
#define GPIOG (&stub_GPIOG)
#define GPIOK (&stub_GPIOK)
#define LED1_Pin        GPIO_PIN_6
#define LED1_GPIO_Port  GPIOG
#define LED2_Pin        GPIO_PIN_4
#define LED2_GPIO_Port  GPIOD
#define LED3_Pin        GPIO_PIN_5
#define LED3_GPIO_Port  GPIOD
#define LED4_Pin        GPIO_PIN_3
#define LED4_GPIO_Port  GPIOK
#define Aux_Button_Pin        GPIO_PIN_14
#define Aux_Button_GPIO_Port  GPIOG

/* Safety I/O and external LED added in CubeMX on 2026-10-17 */
#define LED_BLINK_Pin           GPIO_PIN_2
#define LED_BLINK_GPIO_Port     GPIOA
#define BMS_OK_Pin              GPIO_PIN_10
#define BMS_OK_GPIO_Port        GPIOG
#define CHARGE_OK_Pin           GPIO_PIN_11
#define CHARGE_OK_GPIO_Port     GPIOG
#define DRIVE_INPUT_Pin         GPIO_PIN_12
#define DRIVE_INPUT_GPIO_Port   GPIOG
#define CHARGE_INPUT_Pin        GPIO_PIN_13
#define CHARGE_INPUT_GPIO_Port  GPIOG

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);
void HAL_GPIO_WritePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, GPIO_PinState PinState);
void HAL_GPIO_TogglePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);
void Error_Handler(void);
/* CMSIS core intrinsic (cmsis_gcc.h, reached through main.h on target):
 * 0 = thread mode, else the active exception number. AMS_Logger_Task.c uses
 * it to pick the ISR-safe critical section. */
uint32_t __get_IPSR(void);
uint32_t HAL_GetTick(void);

/* Same fields as stm32f4xx_hal_sd.h (AMS_sd_block.c reads LogBlockNbr/Size) */
typedef struct {
    uint32_t CardType;
    uint32_t CardVersion;
    uint32_t Class;
    uint32_t RelCardAdd;
    uint32_t BlockNbr;
    uint32_t BlockSize;
    uint32_t LogBlockNbr;
    uint32_t LogBlockSize;
} HAL_SD_CardInfoTypeDef;

HAL_StatusTypeDef HAL_UARTEx_ReceiveToIdle_DMA(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size);
HAL_StatusTypeDef HAL_UARTEx_ReceiveToIdle_IT(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size);
HAL_StatusTypeDef HAL_UART_AbortReceive(UART_HandleTypeDef *huart);
/* UART TX (AMS_uart_tx.c) */
HAL_StatusTypeDef HAL_UART_Transmit_IT(UART_HandleTypeDef *huart, const uint8_t *pData, uint16_t Size);
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart, const uint8_t *pData, uint16_t Size, uint32_t Timeout);
HAL_StatusTypeDef HAL_UART_AbortTransmit(UART_HandleTypeDef *huart);

/* Real __HAL_DMA_DISABLE_IT is a register-level macro (not a real function,
 * can't be CMock-mocked). Tests only care about which reception function
 * gets armed (DMA vs IT) in AMS_gps_driver.c, not this side effect. */
#define __HAL_DMA_DISABLE_IT(__HANDLE__, __INTERRUPT__) ((void)0)
#define DMA_IT_HT 0x00000004U

#endif /* MAIN_H_ */
