#ifndef __SERVICE_H
#define __SERVICE_H

#include "setup.h"

typedef enum
{
    SWITCH_RELEASED = 0,
    SWITCH_PRESSED = 1
} SwitchState_t;

void Service_Init(void);
uint32_t Service_GetTickMs(void);
SwitchState_t Service_GetSwitchState(void);
uint8_t Service_GetAndClearSwitchAction(void);
uint8_t Service_GetMode(void);
void Service_ClearSleepCnt(void);
uint8_t Service_IsSleepTimeoutReached(void);
uint16_t Service_GetBatteryMilliVolts(void);
uint16_t Service_GetBatteryRawCode(void);
uint8_t Service_GetAndClearBatterySampleReady(void);
void Service_BatteryAdcIrqHandler(void);
void SysTick_Handler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI7_0_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

#endif /* __SERVICE_H */
