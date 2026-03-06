#include "stm32f10x.h"
#include "Timer.h"
#include "OLED.h"
#include "nrf24l01.h"
#include "Motor.h"

int main(void)
{
    SystemInit();
    Timer_Init();
    OLED_Init();
    OLED_Clear();
    
    // 初始化电机
    Motor_Init();
    Motor2_Init();
    
    // 初始化 NRF24L01（接收模式）
    NRF24L01_Init();
    NRF24L01_SetMode(NRF_MODE_RX);
    
    // 显示状态
    OLED_ShowString(1, 1, "NRF24L01 RX");
    OLED_ShowString(2, 1, "Waiting...");
    
    uint32_t last_motor_time = 0;
    uint32_t last_led_time = 0;
    uint8_t count = 0;
    uint8_t data[8];
    int8_t speed_x = 0;
    int8_t speed_y = 0;
    
    // 配置 GPIOC13 为 LED
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    while(1)
    {
        // 非阻塞式 LED 闪烁（每 500ms）
        if(Timer_GetTick() - last_led_time >= 500) {
            last_led_time = Timer_GetTick();
            GPIO_WriteBit(GPIOC, GPIO_Pin_13, 
                         (BitAction)(1 - GPIO_ReadOutputDataBit(GPIOC, GPIO_Pin_13)));
        }
        
        // NRF24 数据接收
        if(NRF24L01_DataAvailable()) {
            NRF24L01_ReadData(data);
            
            // 解析摇杆数据（0~255 映射到 -100~100）
            speed_x = (int8_t)((int16_t)data[0] * 200 / 255 - 100);
            speed_y = (int8_t)((int16_t)data[1] * 200 / 255 - 100);
            
            // 显示原始数据
            OLED_ShowString(3, 1, "X:      ");
            OLED_ShowNum(3, 3, data[0], 3);
            
            OLED_ShowString(4, 1, "Y:      ");
            OLED_ShowNum(4, 3, data[1], 3);
            
            // 显示解析后速度
            OLED_ShowString(5, 1, "SX:     ");
            OLED_ShowNum(5, 4, speed_x, 3);
            
            OLED_ShowString(6, 1, "SY:     ");
            OLED_ShowNum(6, 4, speed_y, 3);
            
            // 非阻塞式电机控制（每 50ms）
            if(Timer_GetTick() - last_motor_time >= 50) {
                last_motor_time = Timer_GetTick();
                
                // 控制电机
                Motor_SetSpeed(speed_y);    // Y 轴控制前进/后退
                Motor2_SetSpeed(speed_x);   // X 轴控制转向
            }
            
            count++;
        }
        
        Timer_Delay_ms(10);
    }
}
