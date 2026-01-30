#include "Joy.h"
#include "OLED.h"
#include "Delay.h"
#include <stdio.h>

// 摇杆中心值定义
#define JOYSTICK_CENTER_X    2048    // X轴中心值 (ADC 12位分辨率的一半)
#define JOYSTICK_CENTER_Y    2048    // Y轴中心值 (ADC 12位分辨率的一半)
#define JOYSTICK_DEADZONE    100     // 死区范围，防止抖动

/**
 * @brief  摇杆初始化
 * @param  无
 * @retval 无
 */
void Joy_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    ADC_InitTypeDef ADC_InitStructure;
    
    // 使能GPIOA和GPIOB时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB | 
                           RCC_APB2Periph_ADC1, ENABLE);
    
    // 使能ADC1时钟
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);  // 设置ADC时钟分频
    
    // 配置PA0 (A0) 和 PA1 (A1) 为模拟输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;  // 模拟输入模式
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 配置PB1 (B1) 为输入上拉模式（摇杆按键）
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  // 输入上拉
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    // 配置ADC1
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;              // 独立模式
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;                   // 非扫描模式
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;             // 非连续转换
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None; // 软件触发
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;          // 右对齐
    ADC_InitStructure.ADC_NbrOfChannel = 1;                         // 1个转换通道
    ADC_Init(ADC1, &ADC_InitStructure);
    
    // 配置ADC1的通道0 (PA0) 和通道1 (PA1)
    ADC_Cmd(ADC1, ENABLE);  // 使能ADC1
    
    // 校准ADC
    ADC_ResetCalibration(ADC1);
    while(ADC_GetResetCalibrationStatus(ADC1));
    ADC_StartCalibration(ADC1);
    while(ADC_GetCalibrationStatus(ADC1));
}

/**
 * @brief  读取单个ADC通道值
 * @param  ch ADC通道号
 * @retval ADC转换结果
 */
static uint16_t ADC_GetValue(uint8_t ch)
{
    // 设置指定通道
    ADC_RegularChannelConfig(ADC1, ch, 1, ADC_SampleTime_239Cycles5);
    
    // 启动ADC转换
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
    
    // 等待转换完成
    while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));
    
    // 返回转换结果
    return ADC_GetConversionValue(ADC1);
}

/**
 * @brief  将ADC值转换为以中心点为(0,0)的坐标值
 * @param  adc_value ADC原始值
 * @param  center_value 中心值
 * @retval 转换后的坐标值
 */
static int16_t ConvertToCenteredValue(uint16_t adc_value, uint16_t center_value)
{
    int16_t result;
    
    if(adc_value > center_value + JOYSTICK_DEADZONE) {
        // 值大于中心值加死区，返回正值
        result = (int16_t)((adc_value - center_value - JOYSTICK_DEADZONE) * 1000 / (4095 - center_value - JOYSTICK_DEADZONE));
    }
    else if(adc_value < center_value - JOYSTICK_DEADZONE) {
        // 值小于中心值减死区，返回负值
        result = (int16_t)((adc_value - center_value + JOYSTICK_DEADZONE) * 1000 / (center_value - JOYSTICK_DEADZONE));
    }
    else {
        // 在死区内，返回0
        result = 0;
    }
    
    // 限制范围
    if(result > 1000) result = 1000;
    if(result < -1000) result = -1000;
    
    return result;
}

/**
 * @brief  获取摇杆数据
 * @param  无
 * @retval 摇杆数据结构体
 */
JoystickData_t Joy_GetData(void)
{
    JoystickData_t data;
    uint16_t raw_x, raw_y;
    
    // 读取X轴原始值 (PA0 - ADC通道0)
    raw_x = ADC_GetValue(ADC_Channel_0);
    
    // 读取Y轴原始值 (PA1 - ADC通道1)
    raw_y = ADC_GetValue(ADC_Channel_1);
    
    // 读取开关状态 (PB1)
    data.sw = !GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1); // 按键按下时为0，所以取反
    
    // 将ADC值转换为以中心点为(0,0)的坐标值
    // X轴：向右为正方向
    data.x = ConvertToCenteredValue(raw_x, JOYSTICK_CENTER_X);
    
    // Y轴：向上为正方向（注意：对于摇杆，通常Y轴的物理方向和数学方向相反）
    // 所以需要反转Y轴值
    data.y = -ConvertToCenteredValue(raw_y, JOYSTICK_CENTER_Y);
    
    return data;
}

/**
 * @brief  在OLED上显示摇杆数据
 * @param  data 摇杆数据指针
 * @retval 无
 */
void Joy_DisplayData(JoystickData_t *data)
{
    // 清屏
    OLED_Clear();
    
    // 显示标题
    OLED_ShowString(1, 1, "Joystick Data:");
    
    // 显示X轴数据
    OLED_ShowString(2, 1, "X:");
    OLED_ShowSignedNum(2, 4, data->x, 5);  // 显示5位数字（包括符号）
    
    // 显示Y轴数据
    OLED_ShowString(3, 1, "Y:");
    OLED_ShowSignedNum(3, 4, data->y, 5);  // 显示5位数字（包括符号）
    
    // 显示开关状态
    OLED_ShowString(4, 1, "SW:");
    if(data->sw)
    {
        OLED_ShowString(4, 5, "ON ");
    }
    else
    {
        OLED_ShowString(4, 5, "OFF");
    }
    
    // 显示方向信息
    if(data->x > 500 && data->y > 500)
    {
        OLED_ShowString(5, 1, "Direction: NE");
    }
    else if(data->x > 500 && data->y < -500)
    {
        OLED_ShowString(5, 1, "Direction: SE");
    }
    else if(data->x < -500 && data->y > 500)
    {
        OLED_ShowString(5, 1, "Direction: NW");
    }
    else if(data->x < -500 && data->y < -500)
    {
        OLED_ShowString(5, 1, "Direction: SW");
    }
    else if(data->x > 500)
    {
        OLED_ShowString(5, 1, "Direction: E ");
    }
    else if(data->x < -500)
    {
        OLED_ShowString(5, 1, "Direction: W ");
    }
    else if(data->y > 500)
    {
        OLED_ShowString(5, 1, "Direction: N ");
    }
    else if(data->y < -500)
    {
        OLED_ShowString(5, 1, "Direction: S ");
    }
    else
    {
        OLED_ShowString(5, 1, "Direction: CTR");
    }
}
