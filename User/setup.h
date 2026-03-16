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

void Setup_Init(void);
void Setup_SetLedDuty(uint16_t duty);
uint16_t Setup_GetLedDuty(void);
void Setup_PrepareForStandby(void);
void Setup_RestoreAfterStandby(void);

#endif /* __SETUP_H */
