#ifndef __SR04_H__
#define __SR04_H__

#include "stm32f10x.h"

#define SR04_DISTANCE_INVALID	65535

void SR04_Init(void);

/* 返回经过一阶低通滤波的距离，单位：厘米 */
uint16_t SR04_GetDistanceCm(void);

#endif
