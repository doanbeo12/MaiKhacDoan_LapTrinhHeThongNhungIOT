/*
 * 002led_button.c
 *
 *  Created on: Feb 1, 2019
 *      Author: admin
 */
#include "stm32f401re_rcc.h"
#include "stm32f401re_gpio.h"
#include "stm32f401re_adc.h"
#include "stm32f401re_dma.h"
#include "stm32f401re_usart.h"
#include "timer.h"
//---------------------------------------------------------------------------
static void AppInitCommon(void);
void LightSensor_Init1(void);
static void USART1_Init(void);
uint16_t Read_ADC_Light(void);
static void MultiSensorScan(void);
uint16_t LightSensor_MeasureUseDMA(void);
//---------------------------------------------------------------------------
#define USART2_TX					GPIO_Pin_2
#define USART2_Baud					9600

#define ADC_PORT				    GPIOC
#define ADC_PIN             	    GPIO_Pin_5

#define ADCx_SENSOR                	ADC1
#define ADCx_CLK                 	RCC_APB2Periph_ADC1
#define DMA_CHANNELx             	DMA_Channel_0
#define DMA_STREAMx              	DMA2_Stream0
#define ADCx_DR_ADDRESS          	((uint32_t)0x4001204C)

//---------------------------------------------------------------------------
static __IO uint16_t uhADCConvertedValue = 0;
uint16_t Light;

//---------------------------------------------------------------------------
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
	LightSensor_Init1();

	// Initializes USART-------------------------------------------------------
	USART1_Init();

}

/**
 * @func   Read_ADC_Light
 * @brief  Read light sensor
 * @param  None
 * @retval None
 */
uint16_t Read_ADC_Light(void)
{
	uint32_t result;
	// Start ADCx software conversion
	ADC_SoftwareStartConv(ADC1);

	// Wait for ADC conversion complete
	while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC)) {};

	// Read value
	result = ADC_GetConversionValue(ADC1);

	return result;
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
		Light = LightSensor_MeasureUseDMA();
		USART_SendData(USART2, Light);
	}

	dwTimeInit = dwTimeCurrent;
}

/**
 * @func   LightSensor_MeasureUseDMAMode
 * @brief  Measure value ADC in mode DMA
 * @param  None
 * @retval Value of ADC
 */
uint16_t
LightSensor_MeasureUseDMA(void) {
	return uhADCConvertedValue;
}

/**
 * @func   Read ADC1
 * @brief  Initializes Read Temperature
 * @param  None
 * @retval None
 */
void LightSensor_Init1(void)
{
	ADC_InitTypeDef       ADC_InitStructure;
	ADC_CommonInitTypeDef ADC_CommonInitStructure;
	DMA_InitTypeDef       DMA_InitStructure;

	/* Enable peripheral clocks *************************************************/
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);
	RCC_APB2PeriphClockCmd(ADCx_CLK, ENABLE);

	GPIO_InitTypeDef GPIO_InitStructure;

	/* GPIOA, GPIOB and GPIOE Clocks enable */
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);

	GPIO_InitStructure.GPIO_Pin = ADC_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(ADC_PORT, &GPIO_InitStructure);

	/* ADC Deinitialization *****************************************************/
	ADC_DeInit();

	/* ADC Common Init **********************************************************/
	ADC_CommonInitStructure.ADC_Mode = ADC_Mode_Independent;
	ADC_CommonInitStructure.ADC_Prescaler = ADC_Prescaler_Div2;
	ADC_CommonInitStructure.ADC_DMAAccessMode = ADC_DMAAccessMode_Disabled;
	ADC_CommonInitStructure.ADC_TwoSamplingDelay = ADC_TwoSamplingDelay_5Cycles;
	ADC_CommonInit(&ADC_CommonInitStructure);

	/* ADC1 Init ****************************************************************/
	ADC_InitStructure.ADC_Resolution = ADC_Resolution_12b;
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;
	ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;
	ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_T1_CC1;
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
	ADC_InitStructure.ADC_NbrOfConversion = 1;
	ADC_Init(ADCx_SENSOR, &ADC_InitStructure);

		/* DMA2_Stream0 channel0 configuration **************************************/
	DMA_DeInit(DMA2_Stream0);
	DMA_InitStructure.DMA_Channel = DMA_CHANNELx;
	DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)ADCx_DR_ADDRESS;
	DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)&uhADCConvertedValue;
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory;
	DMA_InitStructure.DMA_BufferSize = 1;
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Disable;
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
	DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;
	DMA_InitStructure.DMA_Priority = DMA_Priority_High;
	DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;
	DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_HalfFull;
	DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;
	DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
	DMA_Init(DMA_STREAMx, &DMA_InitStructure);

		/* DMA2_Stream0 enable */
	DMA_Cmd(DMA_STREAMx, ENABLE);

		/* Enable DMA request after last transfer (Single-ADC mode) */
	ADC_DMARequestAfterLastTransferCmd(ADCx_SENSOR, ENABLE);

		/* Enable ADC1 DMA */
	ADC_DMACmd(ADCx_SENSOR, ENABLE);

	/* ADC1 regular channel15 configuration *************************************/
	ADC_RegularChannelConfig(ADC1, ADC_Channel_15, 1, ADC_SampleTime_15Cycles);

	/* Enable ADC1 */
	ADC_Cmd(ADC1, ENABLE);

	/* Start ADC1 Software Conversion */
	ADC_SoftwareStartConv(ADC1);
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
