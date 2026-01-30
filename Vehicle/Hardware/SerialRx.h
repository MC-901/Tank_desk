// SerialRx.h
#ifndef __SERIALRX_H
#define __SERIALRX_H

#include "stm32f10x.h"
#include <stdint.h>
#include "OLED.h"  // 添加OLED头文件支持

// 定义缓冲区大小
#define RX_BUFFER_SIZE 16

// 底盘控制结构体
typedef struct {
    int16_t x_value;      // X轴值 (-1000 ~ 1000)
    int16_t y_value;      // Y轴值 (-1000 ~ 1000)
} ChassisCtrl_t;

// 全局变量声明
extern uint8_t rx_buffer[RX_BUFFER_SIZE];
extern uint8_t rx_index;
extern volatile uint8_t rx_complete;
extern ChassisCtrl_t chassis_cmd;
extern uint32_t packet_count;
extern uint8_t last_received_status;

// 函数声明
void SerialRX_Init(u32 bound);
void ParseAndControlChassis(void);
void ControlChassisMovement(void);
void SetMotorSpeed(int16_t left_speed, int16_t right_speed);
void StopAllMotors(void);
void ShowCommunicationStatus(void);  // 添加此函数声明

#endif
