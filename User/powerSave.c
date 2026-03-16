#include "powerSave.h"

/* Internal power-save state */
typedef struct
{
    bool     running;          /* true when PWM is enabled */
    uint32_t delayCounterMs;   /* initial 180-second delay counter */
    uint16_t stepCounterMs;    /* 2-second interval counter */
    uint16_t currentLimit;     /* current maximum allowed PWM duty */
} PowerSaveContext_t;

static volatile PowerSaveContext_t g_powerSave;

/* -------------------------------------------------------------------------- */
/* Initialize internal state                                                  */
/* -------------------------------------------------------------------------- */
void PowerSave_Init(void)
{
    g_powerSave.running        = false;
    g_powerSave.delayCounterMs = 0UL;
    g_powerSave.stepCounterMs  = 0U;
    g_powerSave.currentLimit   = POWERSAVE_PWM_MAX;
}

/* -------------------------------------------------------------------------- */
/* Start timing from zero when PWM is enabled                                 */
/* -------------------------------------------------------------------------- */
void PowerSave_Start(void)
{
    g_powerSave.running        = true;
    g_powerSave.delayCounterMs = POWERSAVE_DELAY_MS;
    g_powerSave.stepCounterMs  = POWERSAVE_STEP_MS;
    g_powerSave.currentLimit   = POWERSAVE_PWM_MAX;
}

/* -------------------------------------------------------------------------- */
/* Stop timing and clear state when PWM is disabled                           */
/* -------------------------------------------------------------------------- */
void PowerSave_Stop(void)
{
    g_powerSave.running        = false;
    g_powerSave.delayCounterMs = 0UL;
    g_powerSave.stepCounterMs  = 0U;
    g_powerSave.currentLimit   = POWERSAVE_PWM_MAX;
}

/* -------------------------------------------------------------------------- */
/* 1 ms periodic update                                                       */
/* No division and no modulo are used in ISR context.                         */
/* -------------------------------------------------------------------------- */
void PowerSave_Tick(void)
{
    uint16_t nextLimit;

    if (g_powerSave.running == false)
    {
        return;
    }

    /* Keep full output for the first 180 seconds */
    if (g_powerSave.delayCounterMs > 0UL)
    {
        g_powerSave.delayCounterMs--;
        return;
    }

    /* After 180 seconds, reduce the maximum limit every 2 seconds */
    if (g_powerSave.currentLimit <= POWERSAVE_PWM_70_PERCENT)
    {
        g_powerSave.currentLimit = POWERSAVE_PWM_70_PERCENT;
        return;
    }

    if (g_powerSave.stepCounterMs > 1U)
    {
        g_powerSave.stepCounterMs--;
        return;
    }

    /* Reload reduction interval counter */
    g_powerSave.stepCounterMs = POWERSAVE_STEP_MS;

    /* Reduce output limit by about 1% */
    if (g_powerSave.currentLimit > POWERSAVE_STEP_PWM)
    {
        nextLimit = (uint16_t)(g_powerSave.currentLimit - POWERSAVE_STEP_PWM);
    }
    else
    {
        nextLimit = 0U;
    }

    /* Clamp final limit to 70% */
    if (nextLimit < POWERSAVE_PWM_70_PERCENT)
    {
        nextLimit = POWERSAVE_PWM_70_PERCENT;
    }

    g_powerSave.currentLimit = nextLimit;
}

/* -------------------------------------------------------------------------- */
/* Apply current maximum allowed duty to requested duty                       */
/* Actual PWM output = min(requestedDuty, currentLimit)                       */
/* -------------------------------------------------------------------------- */
uint16_t PowerSave_ApplyLimit(uint16_t requestedDuty)
{
    if (requestedDuty > POWERSAVE_PWM_MAX)
    {
        requestedDuty = POWERSAVE_PWM_MAX;
    }

    if (g_powerSave.running == false)
    {
        return requestedDuty;
    }

    if (requestedDuty > g_powerSave.currentLimit)
    {
        return g_powerSave.currentLimit;
    }

    return requestedDuty;
}

/* -------------------------------------------------------------------------- */
/* Return current output limit                                                */
/* -------------------------------------------------------------------------- */
uint16_t PowerSave_GetCurrentLimit(void)
{
    return g_powerSave.currentLimit;
}

/* -------------------------------------------------------------------------- */
/* Return running state                                                       */
/* -------------------------------------------------------------------------- */
bool PowerSave_IsRunning(void)
{
    return g_powerSave.running;
}
