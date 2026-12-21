#include "stm32f10x.h"
#include "sr04.h"
#include "Delay.h"
#include "Timer.h"

#define TRIG_PORT	GPIOB
#define ECHO_PORT	GPIOB
#define TRIG_PIN	GPIO_Pin_12
#define ECHO_PIN	GPIO_Pin_13

/**
  * 等待ECHO到达指定电平，超时则返回0
  * 例如传入Bit_SET，就是等待ECHO到达高电平
  */
static uint8_t SR04_WaitForEcho(uint8_t TargetLevel, uint16_t Timeout)
{
	uint16_t StartTime;
	uint16_t ElapsedTime;

	StartTime = TIM_GetCounter(TIM4);
	
	while (GPIO_ReadInputDataBit(ECHO_PORT, ECHO_PIN) != TargetLevel) //读Echo电平，1 != -> 0 , 0  
	{
		ElapsedTime = TIM_GetCounter(TIM4) - StartTime;
		
		if (ElapsedTime > Timeout)
		{
			return 0;
		}
	}
	
	return 1;
}

void SR04_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

	GPIO_InitStructure.GPIO_Pin = TRIG_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(TRIG_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = ECHO_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(ECHO_PORT, &GPIO_InitStructure);

	GPIO_ResetBits(TRIG_PORT, TRIG_PIN);
}

/**
  * 获取一次超声波距离，单位：厘米
  * 返回SR04_DISTANCE_INVALID表示测量超时
  */
uint16_t SR04_GetDistanceCm(void)
{
	uint16_t StartTime;
	uint16_t EchoTime;
	uint16_t DistanceCm;
	static uint16_t Last_DistanceCm = 0;

	/* 给TRIG一个20微秒的高电平，启动测距 */
	GPIO_SetBits(TRIG_PORT, TRIG_PIN);
	Delay_us(20);
	GPIO_ResetBits(TRIG_PORT, TRIG_PIN);

	/* 等待回波开始，也就是等待ECHO变为高电平 */
	if (SR04_WaitForEcho(Bit_SET, 5000) == 0)
	{
		return SR04_DISTANCE_INVALID;
	}

	/* 记录回波开始时间，等待回波结束，也就是等待ECHO变为低电平 */
	StartTime = TIM_GetCounter(TIM4);
	if (SR04_WaitForEcho(Bit_RESET, 30000) == 0)
	{
		return SR04_DISTANCE_INVALID;
	}

	EchoTime = TIM_GetCounter(TIM4) - StartTime;
	DistanceCm = EchoTime * 340 / 20000;  //(us * m/s) / 2    m/s -> cm/us    100cm/1000'000 = 1/10000 

	/* 一阶低通滤波：新值 = 上次滤波值 * 0.7 + 本次距离 * 0.3 */
	DistanceCm = DistanceCm * 0.3 + Last_DistanceCm * 0.7;
	
	Last_DistanceCm = DistanceCm;

	return DistanceCm;
}
