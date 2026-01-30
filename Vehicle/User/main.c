// Receiver_main.c - 接收端主函数
#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "Motor.h"      // 添加电机头文件
#include "SerialRx.h"

int main(void)
{
    SystemInit();
    
    // 初始化
    OLED_Init();          // OLED初始化
    Motor_Init();         // 电机1初始化
    Motor2_Init();        // 电机2初始化
    SerialRX_Init(9600);  // 初始化接收端串口，注意：实际波特率可能需要调整
    
    // OLED显示初始化界面
    OLED_Clear();
    OLED_ShowString(1, 1, "L Spd:");  // Left Speed
    OLED_ShowString(1, 8, "R Spd:");  // Right Speed
    OLED_ShowString(2, 1, "X Val:");
    OLED_ShowString(2, 8, "Y Val:");
    OLED_ShowString(4, 1, "SW:");
    OLED_ShowString(5, 1, "Pkt:");
    OLED_ShowString(6, 1, "Status:");
    OLED_ShowString(7, 1, "Waiting");
    
    // 初始化时让两个电机都停止
    Motor_SetSpeed(0);    // 电机1停止
    Motor2_SetSpeed(0);   // 电机2停止
    
    while(1)
    {
        // 解析并控制底盘
        ParseAndControlChassis();
        
        // 显示通信状态
        ShowCommunicationStatus();
        
        // 延时
        Delay_ms(10);
    }
}
