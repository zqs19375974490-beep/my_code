#include "stm32f10x.h"
#include "Timer.h"

/**
  * @brief  Configure TIM4 as a free-running 1 us timer for SR04 echo timing.
  * @note   TIM4 does not use an interrupt. Its counter wraps every 65.536 ms.
  */
void Timer_Init(void)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
	TIM_InternalClockConfig(TIM4);

	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructure.TIM_Period = 65535;
	TIM_TimeBaseInitStructure.TIM_Prescaler = 72 - 1; //PSC
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;  //ARR
	TIM_TimeBaseInit(TIM4, &TIM_TimeBaseInitStructure);

	TIM_ClearFlag(TIM4, TIM_FLAG_Update);
	TIM_SetCounter(TIM4, 0);
	TIM_Cmd(TIM4, ENABLE);
}

//72M / 72 = 72000000 / 72 = 1000000Hz 100khz
//1/100000 = 0.00001 = 1us
