#ifndef __JOY_H
#define __JOY_H

#include "stm32f10x.h"

// 摇杆数据结构体
typedef struct {
    int16_t x;      // X轴值，中心为0，向右为正
    int16_t y;      // Y轴值，中心为0，向上为正
    uint8_t sw;     // 开关状态，0表示OFF，1表示ON
} JoystickData_t;

// 函数声明
void Joy_Init(void);
JoystickData_t Joy_GetData(void);
void Joy_DisplayData(JoystickData_t *data);

#endif
