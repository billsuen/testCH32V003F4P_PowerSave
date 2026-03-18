#include "service.h"
#include "powerSave.h"

static volatile uint32_t systemTickMs = 0;
static volatile uint16_t sleepCnt = 0;
static volatile uint8_t debounceCnt = 0;
static volatile uint8_t switchActionPending = 0;
static volatile uint8_t Mode = 0;
static volatile SwitchState_t switchStableState = SWITCH_RELEASED;

typedef enum
{
    BATTERY_MEASURE_IDLE = 0,
    BATTERY_MEASURE_BLANKING = 1
} BatteryMeasureState_t;

typedef struct
{
    BatteryMeasureState_t state;
    uint32_t nextRequestTickMs;
    uint16_t lastRawCode;
    uint16_t lastVddMv;
    uint8_t sampleReady;
} BatteryMeasureContext_t;

static volatile BatteryMeasureContext_t g_batteryMeasure =
{
    BATTERY_MEASURE_IDLE,
    0U,
    0U,
    0U,
    0U
};

static SwitchState_t Service_ReadSwitchRaw(void);
static void Service_BatteryMeasureTick(void);
static uint16_t Service_ConvertVrefCodeToVddMv(uint16_t adcCode);

void Service_Init(void)
{
    SwitchState_t initialState = Service_ReadSwitchRaw();

    systemTickMs = 0;
    sleepCnt = 0;
    debounceCnt = 0;
    switchActionPending = 0;
    Mode = 0;
    switchStableState = initialState;
    g_batteryMeasure.state = BATTERY_MEASURE_IDLE;
    g_batteryMeasure.nextRequestTickMs = BATTERY_MEASURE_INTERVAL_MS;
    g_batteryMeasure.lastRawCode = 0U;
    g_batteryMeasure.lastVddMv = 0U;
    g_batteryMeasure.sampleReady = 0U;
}

void SysTick_Handler(void)
{
    SwitchState_t rawState;
    SwitchState_t previousStableState;

    if(SysTick->SR & (1U << 0))
    {
        SysTick->SR = 0;
    }

    PowerSave_Tick();

    systemTickMs++;
    Service_BatteryMeasureTick();

    /* Only mode 0 is allowed to fall into standby, so the 1-second sleep
     * timeout is accumulated only in that mode. */
    if(Mode == 0U)
    {
        if(sleepCnt < SLEEP_SETTING)
        {
            sleepCnt++;
        }
    }

    /* EXTI only arms the debounce window. The stable state is sampled here
     * after 10 ms to keep the edge ISR short and deterministic. */
    if(debounceCnt > 0U)
    {
        debounceCnt--;

        if(debounceCnt == 0U)
        {
            rawState = ((SWITCH_GPIO_PORT->INDR & SWITCH_GPIO_PIN) == 0U) ?
                       SWITCH_PRESSED : SWITCH_RELEASED;
            previousStableState = switchStableState;
            switchStableState = rawState;

            if((previousStableState == SWITCH_PRESSED) &&
               (switchStableState == SWITCH_RELEASED))
            {
                switchActionPending = 1U;
                Mode++;

                if(Mode > 2U)
                {
                    Mode = 0U;
                }
            }
        }
    }
}

void EXTI7_0_IRQHandler(void)
{
    if((EXTI->INTFR & EXTI_Line3) != 0U)
    {
        EXTI->INTFR = EXTI_Line3;
        /* Any switch edge cancels the standby idle timeout immediately and
         * restarts the debounce window. */
        sleepCnt = 0U;
        debounceCnt = DEBOUNCE_SETTING;
    }
}

uint32_t Service_GetTickMs(void)
{
    return systemTickMs;
}

SwitchState_t Service_GetSwitchState(void)
{
    return switchStableState;
}

uint8_t Service_GetAndClearSwitchAction(void)
{
    uint8_t actionPending;

    __disable_irq();
    actionPending = switchActionPending;
    switchActionPending = 0U;
    __enable_irq();

    return actionPending;
}

uint8_t Service_GetMode(void)
{
    return Mode;
}

void Service_ClearSleepCnt(void)
{
    sleepCnt = 0U;
}

uint8_t Service_IsSleepTimeoutReached(void)
{
    return (uint8_t)(sleepCnt >= SLEEP_SETTING);
}

uint16_t Service_GetBatteryMilliVolts(void)
{
    return g_batteryMeasure.lastVddMv;
}

uint16_t Service_GetBatteryRawCode(void)
{
    return g_batteryMeasure.lastRawCode;
}

uint8_t Service_GetAndClearBatterySampleReady(void)
{
    uint8_t sampleReady;

    __disable_irq();
    sampleReady = g_batteryMeasure.sampleReady;
    g_batteryMeasure.sampleReady = 0U;
    __enable_irq();

    return sampleReady;
}

void Service_BatteryAdcIrqHandler(void)
{
    uint16_t rawCode;
    uint16_t vddMv;

    if(ADC_GetITStatus(ADC1, ADC_IT_EOC) == RESET)
    {
        return;
    }

    rawCode = ADC_GetConversionValue(ADC1);
    ADC_ClearITPendingBit(ADC1, ADC_IT_EOC);

    Setup_StopBatterySampleTrigger();
    Setup_ForceLedDutyOutput(Setup_GetLedDuty());
    g_batteryMeasure.state = BATTERY_MEASURE_IDLE;
    g_batteryMeasure.nextRequestTickMs = systemTickMs + BATTERY_MEASURE_INTERVAL_MS;

    if(rawCode == 0U)
    {
        return;
    }

    vddMv = Service_ConvertVrefCodeToVddMv(rawCode);

    g_batteryMeasure.lastRawCode = rawCode;
    if(g_batteryMeasure.lastVddMv == 0U)
    {
        g_batteryMeasure.lastVddMv = vddMv;
    }
    else
    {
        g_batteryMeasure.lastVddMv =
            (uint16_t)(((uint32_t)g_batteryMeasure.lastVddMv * 3U + vddMv + 2U) / 4U);
    }
    g_batteryMeasure.sampleReady = 1U;
}

static SwitchState_t Service_ReadSwitchRaw(void)
{
    return ((SWITCH_GPIO_PORT->INDR & SWITCH_GPIO_PIN) == 0U) ?
           SWITCH_PRESSED : SWITCH_RELEASED;
}

static void Service_BatteryMeasureTick(void)
{
    uint16_t activeDuty;

    if(g_batteryMeasure.state != BATTERY_MEASURE_IDLE)
    {
        return;
    }

    if(systemTickMs < g_batteryMeasure.nextRequestTickMs)
    {
        return;
    }

    activeDuty = Setup_GetLedDuty();
    if(activeDuty == 0U)
    {
        g_batteryMeasure.nextRequestTickMs = systemTickMs + BATTERY_MEASURE_INTERVAL_MS;
        return;
    }

    g_batteryMeasure.state = BATTERY_MEASURE_BLANKING;
    Setup_ForceLedDutyOutput(0U);
    Setup_StartBatterySampleTrigger(BATTERY_PWM_BLANK_US);
}

static uint16_t Service_ConvertVrefCodeToVddMv(uint16_t adcCode)
{
    uint32_t numerator;

    numerator = ((uint32_t)BATTERY_VREFINT_MV * BATTERY_ADC_MAX_CODE) + (adcCode / 2U);
    return (uint16_t)(numerator / adcCode);
}
