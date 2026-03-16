#ifndef POWERSAVE_H
#define POWERSAVE_H

#include <stdint.h>
#include <stdbool.h>

/* 10-bit PWM full scale */
#define POWERSAVE_PWM_MAX        (1023U)

/* 70% of 1023 ~= 716.1, use 716 */
#define POWERSAVE_PWM_70_PERCENT (716U)

/* Time base is 1 ms tick */
#define POWERSAVE_DELAY_MS       (180000UL) /* 180 seconds */
#define POWERSAVE_STEP_MS        (2000U)    /* 2 seconds per reduction step */

/* Approximate 1% of 10-bit PWM */
#define POWERSAVE_STEP_PWM       (10U)

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize power-save module */
void PowerSave_Init(void);

/* Start power-save timing when PWM is enabled */
void PowerSave_Start(void);

/* Stop power-save timing and clear internal state when PWM is disabled */
void PowerSave_Stop(void);

/* Call this function every 1 ms from timer ISR or system tick */
void PowerSave_Tick(void);

/* Apply current power-save limit to requested duty */
uint16_t PowerSave_ApplyLimit(uint16_t requestedDuty);

/* Get current maximum allowed PWM duty */
uint16_t PowerSave_GetCurrentLimit(void);

/* Check whether power-save timing is active */
bool PowerSave_IsRunning(void);

#ifdef __cplusplus
}
#endif

#endif /* POWERSAVE_H */