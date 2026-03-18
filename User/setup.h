#ifndef __SETUP_H
#define __SETUP_H

#include "debug.h"

#define DEBOUNCE_SETTING       10U
#define SLEEP_SETTING          1000U
#define SWITCH_GPIO_PORT       GPIOD
#define SWITCH_GPIO_PIN        GPIO_Pin_3

#define LED_PWM_GPIO_PORT      GPIOD
#define LED_PWM_GPIO_PIN       GPIO_Pin_2

#define LED_PWM_RESOLUTION     1023U
#define LED_PWM_DEFAULT_DUTY   300U
#define LED_PWM_TARGET_HZ      8000U

#define BATTERY_MEASURE_INTERVAL_MS   10U
#define BATTERY_PWM_BLANK_US          40U
#define BATTERY_ADC_SAMPLE_TIME       ADC_SampleTime_15Cycles
#define BATTERY_VREFINT_MV            1200U
#define BATTERY_ADC_MAX_CODE          1023U

void Setup_Init(void);
void Setup_SetLedDuty(uint16_t duty);
uint16_t Setup_GetLedDuty(void);
void Setup_ForceLedDutyOutput(uint16_t duty);
void Setup_StartBatterySampleTrigger(uint16_t settleTimeUs);
void Setup_StopBatterySampleTrigger(void);
void Setup_PrepareForStandby(void);
void Setup_RestoreAfterStandby(void);

#endif /* __SETUP_H */
