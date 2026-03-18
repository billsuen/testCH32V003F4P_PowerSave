/********************************** (C) COPYRIGHT *******************************
 * File Name          : main.c
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2023/12/25
 * Description        : Main program body.
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/*
 *@Note
 *Multiprocessor communication mode routine:
 *Master:USART1_Tx(PD5)\USART1_Rx(PD6).
 *This routine demonstrates that USART1 receives the data sent by CH341 and inverts
 *it and sends it (baud rate 115200).
 *
 *Hardware connection:PD5 -- Rx
 *                     PD6 -- Tx
 *
 */

#include "debug.h"
#include "powerSave.h"
#include "service.h"
#include "setup.h"

static void Main_EnterStandbyIfReady(uint8_t currentMode);


/*********************************************************************
 * @fn      main
 *
 * @brief   Main program.
 *
 * @return  none
 */
int main(void)
{
    uint8_t currentMode;
    uint8_t previousMode = 0xFFU;
    uint16_t requestedDuty = 0U;
    uint16_t limitedDuty;
    uint16_t appliedDuty = 0xFFFFU;
    uint16_t batteryMv;
    uint16_t batteryRaw;

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    SystemCoreClockUpdate();
#if (SDI_PRINT == SDI_PR_OPEN)
    USART_Printf_Init(57600);
#else
    USART_Printf_Init(57600);
#endif
    printf("SystemClk:%d\r\n",SystemCoreClock);
    printf( "ChipID:%08x\r\n", DBGMCU_GetCHIPID() );

    Setup_Init();
    PowerSave_Init();
    Service_Init();

    while(1)
    {
        currentMode = Service_GetMode();

        if(currentMode != previousMode)
        {
            previousMode = currentMode;

            switch(currentMode)
            {
                case 0:
                    requestedDuty = 0U;
                    break;

                case 1:
                    requestedDuty = 300U;
                    break;

                case 2:
                    requestedDuty = 1023U;
                    break;

                default:
                    requestedDuty = 0U;
                    break;
            }
        }

        if(requestedDuty > POWERSAVE_PWM_70_PERCENT)
        {
            if(PowerSave_IsRunning() == false)
            {
                PowerSave_Start();
            }
        }
        else if(PowerSave_IsRunning() != false)
        {
            PowerSave_Stop();
        }

        limitedDuty = PowerSave_ApplyLimit(requestedDuty);

        if(limitedDuty != appliedDuty)
        {
            appliedDuty = limitedDuty;
            Setup_SetLedDuty(appliedDuty);
            printf("PWM duty:%u\r\n", appliedDuty);
        }

        if(Service_GetAndClearBatterySampleReady() != 0U)
        {
            batteryMv = Service_GetBatteryMilliVolts();
            batteryRaw = Service_GetBatteryRawCode();
            printf("VDD:%umV VrefCode:%u\r\n", batteryMv, batteryRaw);
        }

        Main_EnterStandbyIfReady(currentMode);
    }
}

static void Main_EnterStandbyIfReady(uint8_t currentMode)
{
    if(currentMode != 0U)
    {
        Service_ClearSleepCnt();
        return;
    }

    if(Service_IsSleepTimeoutReached() == 0U)
    {
        return;
    }

    /* Enter standby only after mode 0 has been idle for 1 second. The
     * prepare/restore pair keeps the standby current low and restores the
     * clock-dependent peripherals after wake-up. */
    printf("enter standby mode\r\n");
    Setup_PrepareForStandby();
    PWR_EnterSTANDBYMode(PWR_STANDBYEntry_WFI);
    Setup_RestoreAfterStandby();
}
