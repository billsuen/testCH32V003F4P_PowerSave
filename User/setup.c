#include "setup.h"

static volatile uint16_t ledDuty = LED_PWM_DEFAULT_DUTY;
static const uint32_t SETUP_ADC_TSVREFE = 0x00800000U;

static void Setup_Gpio(void);
static void Setup_SwitchExti(void);
static void Setup_SysTick(void);
static void Setup_Tim1Pwm(void);
static void Setup_BatterySense(void);
static void Setup_ConfigurePwmPin(void);
static void Setup_ConfigureSwitchPin(void);
static void Setup_ConfigureUnusedPinsForStandby(void);

void Setup_Init(void)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
    Setup_Gpio();
    Setup_SwitchExti();
    Setup_Tim1Pwm();
    Setup_BatterySense();
    Setup_SysTick();
}

void Setup_SetLedDuty(uint16_t duty)
{
    if(duty > LED_PWM_RESOLUTION)
    {
        duty = LED_PWM_RESOLUTION;
    }

    ledDuty = duty;
    TIM_SetCompare1(TIM1, duty);
}

uint16_t Setup_GetLedDuty(void)
{
    return ledDuty;
}

void Setup_ForceLedDutyOutput(uint16_t duty)
{
    if(duty > LED_PWM_RESOLUTION)
    {
        duty = LED_PWM_RESOLUTION;
    }

    TIM_SetCompare1(TIM1, duty);
}

void Setup_StartBatterySampleTrigger(uint16_t settleTimeUs)
{
    uint16_t arrValue;

    if(settleTimeUs < 2U)
    {
        settleTimeUs = 2U;
    }

    arrValue = (uint16_t)(settleTimeUs + 2U);

    TIM_Cmd(TIM2, DISABLE);
    TIM_SetCounter(TIM2, 0U);
    TIM_SetCompare1(TIM2, settleTimeUs);
    TIM_SetAutoreload(TIM2, arrValue);
    TIM_ClearFlag(TIM2, TIM_FLAG_CC1 | TIM_FLAG_Update);
    TIM_GenerateEvent(TIM2, TIM_EventSource_Update);
    TIM_Cmd(TIM2, ENABLE);
}

void Setup_StopBatterySampleTrigger(void)
{
    TIM_Cmd(TIM2, DISABLE);
    TIM_ClearFlag(TIM2, TIM_FLAG_CC1 | TIM_FLAG_Update);
}

void Setup_PrepareForStandby(void)
{
    /* Stop active peripherals and put high-risk pins into analog mode to
     * minimize board-level leakage before entering standby. */
    TIM1->BDTR = 0;
    TIM1->CCER = 0;
    TIM1->CTLR1 = 0;
    TIM1->CTLR2 = 0;
    TIM1->DMAINTENR = 0;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, DISABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, DISABLE);

    ADC_Cmd(ADC1, DISABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, DISABLE);

    USART_Cmd(USART1, DISABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, DISABLE);

    GPIOD->CFGLR &= ~((uint32_t)0xFU << (2U * 4U));
    GPIOD->CFGLR |= ((uint32_t)GPIO_Mode_AIN << (2U * 4U));

    GPIOD->CFGLR &= ~((uint32_t)0xFU << (5U * 4U));
    GPIOD->CFGLR |= ((uint32_t)GPIO_Mode_AIN << (5U * 4U));

    Setup_ConfigureUnusedPinsForStandby();
}

void Setup_RestoreAfterStandby(void)
{
    /* Standby wake-up may leave clock-dependent peripherals out of sync.
     * Restore the GPIO mux, PWM output path, and printf UART explicitly. */
    SystemCoreClockUpdate();
    Setup_ConfigurePwmPin();
    Setup_ConfigureSwitchPin();
    Setup_Tim1Pwm();
    Setup_BatterySense();
    Setup_SetLedDuty(ledDuty);
    USART_Printf_Init(57600);
}

static void Setup_Gpio(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_AFIO, ENABLE);

    AFIO->PCFR1 &= ~(AFIO_PCFR1_TIM1_REMAP | AFIO_PCFR1_TIM1_1_RM);

    Setup_ConfigurePwmPin();
    Setup_ConfigureSwitchPin();
}

static void Setup_SysTick(void)
{
    NVIC_EnableIRQ(SysTick_IRQn);
    SysTick->CTLR = 0;
    SysTick->SR = 0;
    SysTick->CNT = 0;
    SysTick->CMP = (SystemCoreClock / 1000U) - 1U;
    SysTick->CTLR = (1U << 0) | (1U << 1) | (1U << 2) | (1U << 3);
}

static void Setup_SwitchExti(void)
{
    /* PD3 is the only wake source. Keep EXTI on interrupt mode only because
     * standby entry uses WFI, not WFE. */
    AFIO->EXTICR &= ~((uint32_t)0x3U << (3U * 2U));
    AFIO->EXTICR |= ((uint32_t)GPIO_PortSourceGPIOD << (3U * 2U));

    EXTI->INTENR |= EXTI_Line3;
    EXTI->EVENR &= ~EXTI_Line3;
    EXTI->RTENR |= EXTI_Line3;
    EXTI->FTENR |= EXTI_Line3;
    EXTI->INTFR = EXTI_Line3;

    NVIC_EnableIRQ(EXTI7_0_IRQn);
}

static void Setup_Tim1Pwm(void)
{
    uint32_t pwmDivider = (LED_PWM_RESOLUTION + 1U) * LED_PWM_TARGET_HZ;
    uint32_t prescaler = (SystemCoreClock + (pwmDivider / 2U)) / pwmDivider;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);

    RCC_APB2PeriphResetCmd(RCC_APB2Periph_TIM1, ENABLE);
    RCC_APB2PeriphResetCmd(RCC_APB2Periph_TIM1, DISABLE);

    if(prescaler == 0U)
    {
        prescaler = 1U;
    }

    TIM1->CTLR1 = 0;
    TIM1->CTLR2 = 0;
    TIM1->SMCFGR = 0;
    TIM1->DMAINTENR = 0;
    TIM1->INTFR = 0;
    TIM1->CHCTLR1 = 0;
    TIM1->CHCTLR2 = 0;
    TIM1->CCER = 0;
    TIM1->PSC = (uint16_t)(prescaler - 1U);
    TIM1->ATRLR = LED_PWM_RESOLUTION;
    TIM1->RPTCR = 0;
    TIM1->CH1CVR = LED_PWM_DEFAULT_DUTY;

    TIM1->CHCTLR1 |= TIM_OCMode_PWM1 | TIM_OC1PE;
    TIM1->CCER |= TIM_CC1E | TIM_CC1P;
    TIM1->BDTR = TIM_MOE;
    TIM1->CTLR1 |= TIM_ARPE;
    TIM1->SWEVGR = TIM_UG;
    TIM1->CTLR1 |= TIM_CEN;
}

static void Setup_BatterySense(void)
{
    ADC_InitTypeDef adcInit;
    TIM_TimeBaseInitTypeDef timBase;
    TIM_OCInitTypeDef ocInit;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    RCC_ADCCLKConfig(RCC_PCLK2_Div8);

    ADC_DeInit(ADC1);
    ADC_StructInit(&adcInit);
    adcInit.ADC_ExternalTrigConv = ADC_ExternalTrigConv_T2_CC1;
    ADC_Init(ADC1, &adcInit);
    ADC1->CTLR2 |= SETUP_ADC_TSVREFE;
    ADC_RegularChannelConfig(ADC1, ADC_Channel_Vrefint, 1U, BATTERY_ADC_SAMPLE_TIME);
    ADC_ITConfig(ADC1, ADC_IT_EOC, ENABLE);
    ADC_ExternalTrigConvCmd(ADC1, ENABLE);
    ADC_Cmd(ADC1, ENABLE);

    ADC_ResetCalibration(ADC1);
    while(ADC_GetResetCalibrationStatus(ADC1) != RESET)
    {
    }

    ADC_StartCalibration(ADC1);
    while(ADC_GetCalibrationStatus(ADC1) != RESET)
    {
    }

    TIM_TimeBaseStructInit(&timBase);
    timBase.TIM_Prescaler = 47U;
    timBase.TIM_CounterMode = TIM_CounterMode_Up;
    timBase.TIM_Period = BATTERY_PWM_BLANK_US + 2U;
    timBase.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM2, &timBase);
    TIM_SelectOnePulseMode(TIM2, TIM_OPMode_Single);

    TIM_OCStructInit(&ocInit);
    ocInit.TIM_OCMode = TIM_OCMode_Timing;
    ocInit.TIM_OutputState = TIM_OutputState_Disable;
    ocInit.TIM_Pulse = BATTERY_PWM_BLANK_US;
    TIM_OC1Init(TIM2, &ocInit);
    TIM_CCxCmd(TIM2, TIM_Channel_1, TIM_CCx_Disable);
    TIM_Cmd(TIM2, DISABLE);

    NVIC_EnableIRQ(ADC_IRQn);
}

static void Setup_ConfigurePwmPin(void)
{
    /* PD2: TIM1_CH1 alternate-function push-pull for the active-low LED PWM. */
    GPIOD->CFGLR &= ~((uint32_t)0xFU << (2U * 4U));
    GPIOD->CFGLR |= ((uint32_t)0xBU << (2U * 4U));
}

static void Setup_ConfigureSwitchPin(void)
{
    /* PD3 uses an external pull-up resistor, so floating input avoids the
     * extra leakage of enabling the internal pull-up. */
    GPIOD->CFGLR &= ~((uint32_t)0xFU << (3U * 4U));
    GPIOD->CFGLR |= ((uint32_t)GPIO_Mode_IN_FLOATING << (3U * 4U));
}

static void Setup_ConfigureUnusedPinsForStandby(void)
{
    /* Unused GPIOs are switched to analog input to reduce pad leakage during
     * standby current measurements. */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC | RCC_APB2Periph_GPIOD, ENABLE);

    GPIOA->CFGLR = 0x00000000U;
    GPIOC->CFGLR = 0x00000000U;

    GPIOD->CFGLR &= ~((uint32_t)0xFU << (0U * 4U));
    GPIOD->CFGLR |= ((uint32_t)GPIO_Mode_AIN << (0U * 4U));

    GPIOD->CFGLR &= ~((uint32_t)0xFU << (1U * 4U));
    GPIOD->CFGLR |= ((uint32_t)GPIO_Mode_AIN << (1U * 4U));

    GPIOD->CFGLR &= ~((uint32_t)0xFU << (4U * 4U));
    GPIOD->CFGLR |= ((uint32_t)GPIO_Mode_AIN << (4U * 4U));

    GPIOD->CFGLR &= ~((uint32_t)0xFU << (6U * 4U));
    GPIOD->CFGLR |= ((uint32_t)GPIO_Mode_AIN << (6U * 4U));

    GPIOD->CFGLR &= ~((uint32_t)0xFU << (7U * 4U));
    GPIOD->CFGLR |= ((uint32_t)GPIO_Mode_AIN << (7U * 4U));
}
