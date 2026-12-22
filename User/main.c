#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "MPU6050.h"
#include "Timer.h"
#include "sr04.h"
#include "Serial.h"
#include "Key.h"
#include "LED.h"
#include "inv_mpu.h"
#include <stdio.h>

u8 MPU_Get_Gyroscope(short *gx,short *gy,short *gz);
u8 MPU_Get_Accelerometer(short *ax,short *ay,short *az);

float Pitch,Roll,Yaw;               //俯仰角默认跟中值一样，翻滚角，偏航角
int16_t ax,ay,az,gx,gy,gz;          //加速度，陀螺仪角速度
uint16_t DistanceCm;
int16_t AlarmThreshold = 100;   // 报警阈值 T，单位cm，初始20

#define THRESHOLD_STEP  5      // 每次按加减 5cm
#define THRESHOLD_MIN   20      // 最小边界
#define THRESHOLD_MAX   200    // 最大边界



int main(void)
{
	/*模块初始化*/
	OLED_Init();		//OLED初始化
	MPU6050_Init();		//MPU6050初始化
	MPU6050_DMP_Init();
	Timer_Init();			//初始化TIM4，为超声波提供1us计时基准
	Serial_Init();
	SR04_Init();
	Key_Init();
	Delay_ms(100);			//等待超声波模块稳定

	LED_Init();
	
	while (1)
	{
		
	uint8_t key = Key_GetNum();
	Delay_ms(20);   // 20ms 发一次，约 50Hz，防止串口刷太快模型抖动

if (key == 1)          // PB1 增加
{
    if (AlarmThreshold + THRESHOLD_STEP <= THRESHOLD_MAX)
        AlarmThreshold += THRESHOLD_STEP;
}
else if (key == 2)     // PB0 减小
{
    if (AlarmThreshold - THRESHOLD_STEP >= THRESHOLD_MIN)
        AlarmThreshold -= THRESHOLD_STEP;
}
if (MPU6050_DMP_Get_Data(&Pitch, &Roll, &Yaw) == 0)
	{
		Serial_Printf("%.2f,%.2f,%.2f\r\n", Roll, Pitch, Yaw);
	}

		MPU_Get_Gyroscope(&gx,&gy,&gz);
MPU_Get_Accelerometer(&ax,&ay,&az);
		OLED_ShowSignedNum(2, 1, Pitch, 5);					//OLED显示数据
		OLED_ShowSignedNum(3, 1, Roll, 5);
		OLED_ShowSignedNum(4, 1, Yaw, 5);
		OLED_ShowSignedNum(2, 8, gx, 5);
		OLED_ShowSignedNum(3, 8, gy, 5);
		OLED_ShowSignedNum(4, 8, gz, 5);

		DistanceCm = SR04_GetDistanceCm();
		if (DistanceCm == SR04_DISTANCE_INVALID)
		{
			OLED_ShowString(1, 4, "---");
			Serial_Printf("Distance: timeout\r\n");
			LED1_OFF();   // 超时安全关灯，不动T
		}
		else

			OLED_ShowNum(1, 4, DistanceCm, 3);
			Serial_Printf("Distance: %d cm\r\n", DistanceCm);
		
				{           // 任务3：三个区间
            if (DistanceCm <= AlarmThreshold / 2)        // 近距离：快闪
            {
                LED1_Turn();                              // 每100ms翻一次
            }
            else if (DistanceCm <= AlarmThreshold)       // 预警：慢闪
            {
                static uint8_t cnt = 0;
                cnt++;
                if (cnt >= 5) { cnt = 0; LED1_Turn(); }  // 约500ms翻一次
            }
            else                                         // 安全：熄灭
            {
                LED1_OFF();
            }

		}
		  // ======= 第5点就加在这里 =======
        OLED_ShowNum(1, 12, AlarmThreshold, 3);
        Serial_Printf("Threshold: %d cm\r\n", AlarmThreshold);
        // ===============================

			
			
		
		Delay_ms(100);			//每100ms测距一次，避免超声波回波互相干扰
	}
}