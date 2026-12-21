#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "MPU6050.h"
#include "Timer.h"
#include "sr04.h"
#include "Serial.h"

int16_t AX, AY, AZ, GX, GY, GZ;			//定义用于存放各个数据的变量
uint16_t DistanceCm;

int main(void)
{
	/*模块初始化*/
	OLED_Init();		//OLED初始化
	MPU6050_Init();		//MPU6050初始化
	Timer_Init();			//初始化TIM4，为超声波提供1us计时基准
	Serial_Init();
	SR04_Init();
	Delay_ms(100);			//等待超声波模块稳定
	OLED_ShowString(1, 1, "D:      cm");	//OLED第一行显示距离，单位cm
	
	while (1)
	{
		MPU6050_GetData(&AX, &AY, &AZ, &GX, &GY, &GZ);		//获取MPU6050的数据
		OLED_ShowSignedNum(2, 1, AX, 5);					//OLED显示数据
		OLED_ShowSignedNum(3, 1, AY, 5);
		OLED_ShowSignedNum(4, 1, AZ, 5);
		OLED_ShowSignedNum(2, 8, GX, 5);
		OLED_ShowSignedNum(3, 8, GY, 5);
		OLED_ShowSignedNum(4, 8, GZ, 5);

		DistanceCm = SR04_GetDistanceCm();
		if (DistanceCm == SR04_DISTANCE_INVALID)
		{
			OLED_ShowString(1, 4, "---");
			Serial_Printf("Distance: timeout\r\n");
		}
		else
		{
			OLED_ShowNum(1, 4, DistanceCm, 3);
			Serial_Printf("Distance: %d cm\r\n", DistanceCm);
		}
		Delay_ms(100);			//每100ms测距一次，避免超声波回波互相干扰
	}
}
