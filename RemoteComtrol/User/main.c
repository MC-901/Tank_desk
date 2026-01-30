// main.c
#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "Serial.h"
#include "Joy.h"

int main(void)
{
    /*模块初始化*/
    OLED_Init();        // OLED初始化
    
    // 显示校准提示
    OLED_ShowString(1, 1, "Calibrating...");
    OLED_ShowString(2, 1, "Keep Joystick");
    OLED_ShowString(3, 1, "at CENTER!");
    Delay_ms(2000);     // 等待2秒让用户将摇杆置于中心位置
    
    Joy_Init();         // 摇杆初始化（包含动态校准）
    
    /*显示静态字符串*/
    OLED_ShowString(1, 1, "Joystick Data:");
    
    /*串口初始化*/
    Serial_Init();      // 串口初始化
    
    JoystickData_t joy_data;
    
    while (1)
    {
        // 读取摇杆数据
        joy_data = Joy_GetData();
        
        // 显示摇杆数据
        Joy_DisplayData(&joy_data);
        
        // 发送摇杆数据到另一个C8T6
        Serial_SendJoystickData(joy_data.x, joy_data.y, joy_data.sw);
        
        // 延时一段时间
        Delay_ms(50);  // 减少发送频率，避免数据过多 
        
        // 如果有串口数据，则继续处理（保留原有功能）
        if (Serial_GetRxFlag() == 1)
        {
            uint8_t RxData = Serial_GetRxData();     // 获取串口接收的数据
            Serial_SendByte(RxData);                 // 串口将收到的数据回传回去，用于测试
            OLED_ShowHexNum(8, 8, RxData, 2);       // 在屏幕底部显示串口接收的数据
        }
    }
}
