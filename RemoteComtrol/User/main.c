#include "stm32f10x.h"
#include "Timer.h"
#include "OLED.h"
#include "Joy.h"
#include "nrf24l01.h"

int main(void)
{
    SystemInit();
    Timer_Init();
    OLED_Init();
    OLED_Clear();
    
    // 初始化摇杆
    Joy_Init();
    
    // 初始化 NRF24L01（发送模式）
    NRF24L01_Init();
    NRF24L01_SetMode(NRF_MODE_TX);
    
    // 显示状态
    OLED_ShowString(1, 1, "NRF24L01 TX");
    OLED_ShowString(2, 1, "Sending...");
    
    uint32_t last_send_time = 0;
    uint8_t send_count = 0;
    uint8_t send_ok = 0;
    uint8_t send_fail = 0;
    uint8_t data[8];
    
    // 配置 GPIOC13 为 LED
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    while(1)
    {
        // 读取摇杆数据
        JoystickData_t joy_data = Joy_GetData();
        
        // 打包数据（8 字节）
        // 将 -1000~1000 映射到 0~255
        data[0] = (uint8_t)((joy_data.x + 1000) * 255 / 2000);  // X 轴
        data[1] = (uint8_t)((joy_data.y + 1000) * 255 / 2000);  // Y 轴
        data[2] = joy_data.sw;                                   // 按键
        data[3] = send_count;                                    // 发送计数
        data[4] = 0x00;
        data[5] = 0x00;
        data[6] = 0x00;
        data[7] = 0x00;
        
        // 显示摇杆原始值
        OLED_ShowString(3, 1, "X:      ");
        OLED_ShowNum(3, 3, data[0], 3);
        
        OLED_ShowString(4, 1, "Y:      ");
        OLED_ShowNum(4, 3, data[1], 3);
        
        // 定时发送（每 50ms）
        if(Timer_GetTick() - last_send_time >= 50) {
            last_send_time = Timer_GetTick();
            
            // 发送数据
            if(NRF24L01_Transmit(data, 8)) {
                send_ok++;
            } else {
                send_fail++;
            }
            
            send_count++;
            
            // 显示发送状态
            OLED_ShowString(5, 1, "OK:     ");
            OLED_ShowNum(5, 4, send_ok, 3);
            
            OLED_ShowString(6, 1, "FAIL:   ");
            OLED_ShowNum(6, 4, send_fail, 3);
        }
        
        // LED 闪烁
        if(Timer_GetTick() % 200 < 100) {
            GPIO_SetBits(GPIOC, GPIO_Pin_13);
        } else {
            GPIO_ResetBits(GPIOC, GPIO_Pin_13);
        }
        
        Timer_Delay_ms(10);
    }
}
