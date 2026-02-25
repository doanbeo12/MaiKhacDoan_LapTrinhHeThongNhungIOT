/*******************************************************************************
 *
 * Copyright (c) 2020
 * Lumi, JSC.
 * All Rights Reserved
 *
 * Description: Lab16.1
 *
 * Author: Developer embedded team
 *
 * Last Changed By:  $Author: HoangNH $
 * Revision:         $Revision: 1.0 $
 * Last Changed:     $Date: 10/7/2020 $
 *
 ******************************************************************************/

#include "stm32f401re_rcc.h"
#include "stm32f401re_gpio.h"
#include "stm32f401re_adc.h"
#include "stm32f401re_usart.h"
#include "timer.h"

//-----------------------------------------------------------------------------
static void AppInitCommon(void);
static void USART1_Init(void);
static void ADCTemperature_Init();
static void Cover_Temperature(void);
static void MultiSensorScan(void);

//-----------------------------------------------------------------------------
#define USART2_TX					GPIO_Pin_2
#define USART2_Baud					9600

//-----------------------------------------------------------------------------
uint16_t Timer_Tick = 1000;
int main(void)
{
	AppInitCommon();

	while(1)
	{
		MultiSensorScan();
	}
}

/**
 * @func   Initializes
 * @brief  Initializes All Periperal
 * @param  None
 * @retval None
 */
static void
AppInitCommon(void)
{
	// Use clock is 84MHz------------------------------------------------------
	SystemCoreClockUpdate();

	// Initializes system tick-------------------------------------------------
	TimerInit();

	// Initializes Read Temperature--------------------------------------------
	ADCTemperature_Init();

	// Initializes USART-------------------------------------------------------
	USART1_Init();

	//Start ADC----------------------------------------------------------------
	ADC_SoftwareStartConv(ADC1);
}

/**
 * @func   multiSensorScan
 * @brief  scan multiple sensor
 * @param  None
 * @retval None
 */
static void
MultiSensorScan(void)
{
	uint32_t dwTimeCurrent;
	static uint32_t dwTimeTotal, dwTimeInit;

	dwTimeCurrent = GetMilSecTick();

	if (dwTimeCurrent >= dwTimeInit)
	{
		dwTimeTotal += dwTimeCurrent - dwTimeInit;
	}
	else
	{
		dwTimeTotal += 0xFFFFFFFFU - dwTimeCurrent + dwTimeInit;
	}

	if (dwTimeTotal >= 1000)
	{
		// Time scan 1s------------------------------------------------------
		dwTimeTotal = 0;
		Cover_Temperature();
	}

	dwTimeInit = dwTimeCurrent;
}

/**
 * @func   Cover_Temperature
 * @brief  Read Temperature sensor internal STM32F4
 * @param  None
 * @retval None
 */
static void
Cover_Temperature(void)
{
	float TemperatureValueLast, TemperatureValue;

	// Wait Cover Finish------------------------------------------------------
	while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);

	// Save ADC1 value--------------------------------------------------------
	TemperatureValue = ADC_GetConversionValue(ADC1);

	// Reading in mV----------------------------------------------------------
	TemperatureValue *= 3300;

	TemperatureValue /= 4096;

	// Reading in Volts-------------------------------------------------------
	TemperatureValue /= (float)1000.0;

	// Subtract the reference voltage at 25°C---------------------------------
	TemperatureValue -= (float)0.760;

	// Divide by slope 2.5mV--------------------------------------------------
	TemperatureValue /= (float)0.0025;

	// Add the 25°C-----------------------------------------------------------
	TemperatureValueLast = TemperatureValue + (float)25.0;

	USART_SendData(USART2, TemperatureValueLast);
}

/**
 * @func   Read ADC1
 * @brief  Initializes Read Temperature
 * @param  None
 * @retval None
 */
static void
ADCTemperature_Init()
{
	ADC_InitTypeDef          ADC_InitStructure;
	ADC_CommonInitTypeDef    ADC_CommonInitStructure;

	//Enable peripheral clocks -----------------------------------------------
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1 , ENABLE);

	// ADC Deinitialization --------------------------------------------------
	ADC_DeInit();

	// ADC Common Init--------------------------------------------------------
	ADC_CommonInitStructure.ADC_Mode = ADC_Mode_Independent;
	ADC_CommonInitStructure.ADC_Prescaler = ADC_Prescaler_Div2;
	ADC_CommonInitStructure.ADC_DMAAccessMode = ADC_DMAAccessMode_Disabled;
	ADC_CommonInitStructure.ADC_TwoSamplingDelay = ADC_TwoSamplingDelay_5Cycles;
	ADC_CommonInit(&ADC_CommonInitStructure);

	// ADC1 Init--------------------------------------------------------------
	ADC_InitStructure.ADC_Resolution = ADC_Resolution_12b;
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;
	ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;
	ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_T1_CC1;
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
	ADC_InitStructure.ADC_NbrOfConversion = 1;
	ADC_Init(ADC1, &ADC_InitStructure);

	ADC_RegularChannelConfig(ADC1, ADC_Channel_TempSensor, 1, ADC_SampleTime_144Cycles);

	ADC_TempSensorVrefintCmd(ENABLE);
	// Enable ADC1------------------------------------------------------------
	ADC_Cmd(ADC1, ENABLE);
}

/**
 * @func   Use USART2
 * @brief  Initializes USART2
 * @param  None
 * @retval None
 */
static
void USART1_Init(void)
{
    GPIO_InitTypeDef     GPIO_InitStructure;
    USART_InitTypeDef    USART_InitStructure;

    // Enable GPIO clock -----------------------------------------------------
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);

    // Configure USART Tx as alternate function push-pull---------------------
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;

    GPIO_InitStructure.GPIO_Pin = USART2_TX;
    GPIO_Init(GPIOA, &GPIO_InitStructure);


    // Connect USART pins-----------------------------------------------------
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_USART2);

	// Enable USART clock-----------------------------------------------------
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2,ENABLE);

    USART_InitStructure.USART_BaudRate = USART2_Baud;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx;

    USART_Init(USART2, &USART_InitStructure);

	// Enable USART-----------------------------------------------------------
    USART_Cmd(USART2, ENABLE);
}

/* END_FILE */
