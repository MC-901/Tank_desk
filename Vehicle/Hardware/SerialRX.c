// SerialRx.c
#include "SerialRx.h"
#include "Motor.h"        // 电机控制相关
#include "OLED.h"         // OLED显示相关
#include "stm32f10x.h"
#include "stm32f10x_usart.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "misc.h"
#include <string.h>
#include <math.h>

// 全局变量定义
uint8_t rx_buffer[RX_BUFFER_SIZE];
uint8_t rx_index = 0;
volatile uint8_t rx_complete = 0;
ChassisCtrl_t chassis_cmd;
uint32_t packet_count = 0;  // 接收的数据包计数
uint8_t last_received_status = 0;  // 上次接收状态

/**
 * @brief  初始化串口1接收端
 * @param  bound: 波特率
 * @retval None
 */
void SerialRX_Init(u32 bound)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    // 使能时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1, ENABLE);
    
    // 配置PA10为浮空输入(RX) - 只配置接收引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 配置串口参数
    USART_InitStructure.USART_BaudRate = bound;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx;  // 只启用接收模式
    USART_Init(USART1, &USART_InitStructure);
    
    // 配置中断
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    // 使能串口中断
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART1, ENABLE);
}

/**
 * @brief  串口1中断服务函数
 * @param  None
 * @retval None
 */
void USART1_IRQHandler(void)
{
    if(USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        uint8_t data = USART_ReceiveData(USART1) & 0xFF;
        
        // 检查是否是帧头(0xAA)
        if(data == 0xAA) {
            rx_buffer[0] = data;
            rx_index = 1;
            last_received_status = 1;  // 帧头接收成功
        }
        // 处理数据包的其他部分
        else if(rx_index > 0 && rx_index < 8) {
            rx_buffer[rx_index++] = data;
            
            // 检查是否收到了完整的8字节数据包
            if(rx_index == 8) {
                // 验证帧尾是否为0x55
                if(rx_buffer[7] == 0x55) {
                    // 计算校验和
                    uint8_t calculated_checksum = rx_buffer[1] + rx_buffer[2] + 
                                                 rx_buffer[3] + rx_buffer[4] + 
                                                 rx_buffer[5];
                                                 
                    if(rx_buffer[6] == calculated_checksum) {
                        rx_complete = 1;  // 数据包完整有效
                        packet_count++;   // 增加计数
                        last_received_status = 2;  // 数据包接收成功
                    } else {
                        last_received_status = 3;  // 校验和错误
                    }
                } else {
                    last_received_status = 4;  // 帧尾错误
                }
                
                // 重置接收索引，准备接收下一包
                rx_index = 0;
            }
        }
        // 如果接收到的不是帧头且不在接收过程中，重置
        else {
            rx_index = 0;
            last_received_status = 0;  // 重置状态
        }
        
        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
    }
}

/**
 * @brief  解析接收到的数据并控制底盘
 * @param  None
 * @retval None
 */
void ParseAndControlChassis(void)
{
    if(rx_complete) {
        // 从字节流中重构X和Y值
        int16_t x_raw = ((int16_t)rx_buffer[1] << 8) | rx_buffer[2];  // X轴值
        int16_t y_raw = ((int16_t)rx_buffer[3] << 8) | rx_buffer[4];  // Y轴值
        uint8_t sw = rx_buffer[5];                                    // 开关状态
        
        // 验证数值范围
        if(x_raw >= -1000 && x_raw <= 1000 && 
           y_raw >= -1000 && y_raw <= 1000) {
            
            // 更新全局变量
            chassis_cmd.x_value = x_raw;
            chassis_cmd.y_value = y_raw;
            
            // 执行底盘控制
            ControlChassisMovement();
            
            // 在OLED上显示当前值
            OLED_ShowSignedNum(2, 1, chassis_cmd.x_value, 5);   // X轴值
            OLED_ShowSignedNum(2, 8, chassis_cmd.y_value, 5);   // Y轴值
            OLED_ShowNum(4, 1, sw, 1);                         // 显示开关状态
            OLED_ShowString(4, 3, sw ? "ON " : "OFF");         // 显示开关状态文字
            OLED_ShowNum(5, 1, packet_count % 1000, 4);        // 显示接收包数量
            OLED_ShowString(6, 1, "Recv OK");                  // 显示接收状态
            
        } else {
            OLED_ShowString(3, 5, "Value Error!");             // 数值超出范围
            last_received_status = 5;
        }
        
        // 重置接收完成标志
        rx_complete = 0;
    }
}

/**
 * @brief  显示通信状态
 * @param  None
 * @retval None
 */
void ShowCommunicationStatus(void)
{
    switch(last_received_status) {
        case 0:
            OLED_ShowString(7, 1, "Waiting");
            break;
        case 1:
            OLED_ShowString(7, 1, "Header ");
            break;
        case 2:
            OLED_ShowString(7, 1, "Packet OK");
            break;
        case 3:
            OLED_ShowString(7, 1, "CS Error");
            break;
        case 4:
            OLED_ShowString(7, 1, "Tail Err");
            break;
        case 5:
            OLED_ShowString(7, 1, "Range Err");
            break;
        default:
            OLED_ShowString(7, 1, "Unknown ");
            break;
    }
}

/**
 * @brief  控制底盘运动
 * @param  None
 * @retval None
 */
void ControlChassisMovement(void)
{
    // 将X和Y值转换为左右轮速度
    // X值控制左右运动，Y值控制前后运动
    // 组合计算：左轮 = Y - X，右轮 = Y + X
    int16_t left_speed = chassis_cmd.y_value - chassis_cmd.x_value;
    int16_t right_speed = chassis_cmd.y_value + chassis_cmd.x_value;
    
    // 限制速度范围
    if(left_speed > 1000) left_speed = 1000;
    if(left_speed < -1000) left_speed = -1000;
    if(right_speed > 1000) right_speed = 1000;
    if(right_speed < -1000) right_speed = -1000;
    
    // 将速度从-1000~1000转换为-100~100（适配电机驱动范围）
    left_speed = left_speed / 10;
    right_speed = right_speed / 10;
    
    // 设置电机速度
    SetMotorSpeed(left_speed, right_speed);
    
    // 显示当前电机速度
    OLED_ShowSignedNum(1, 4, left_speed, 3);
    OLED_ShowSignedNum(1, 11, right_speed, 3);
}

/**
 * @brief  设置电机速度
 * @param  left_speed: 左轮速度 (-100 ~ 100)
 * @param  right_speed: 右轮速度 (-100 ~ 100)
 * @retval None
 */
void SetMotorSpeed(int16_t left_speed, int16_t right_speed)
{
    // 限制速度范围
    if(left_speed > 100) left_speed = 100;
    if(left_speed < -100) left_speed = -100;
    if(right_speed > 100) right_speed = 100;
    if(right_speed < -100) right_speed = -100;
    
    // 设置电机速度
    Motor_SetSpeed((int8_t)left_speed);   // 左侧电机
    Motor2_SetSpeed((int8_t)right_speed); // 右侧电机
}

/**
 * @brief  停止所有电机
 * @param  None
 * @retval None
 */
void StopAllMotors(void)
{
    Motor_SetSpeed(0);
    Motor2_SetSpeed(0);
}
