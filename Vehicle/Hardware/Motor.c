#include "stm32f10x.h"                  // Device header
#include "PWM.h"

/**
  * 函    数：直流电机初始化
  * 参    数：无
  * 返 回 值：无
  */
void Motor_Init(void)
{
    /*先初始化PWM，再初始化GPIO方向控制*/
    PWM_Init();                             // 先初始化PWM
    
    /*开启时钟*/
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);     // 开启GPIOA的时钟
    
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);                    // 将PA4和PA5初始化为推挽输出    
    
    /*设置初始状态，避免电机乱转*/
    GPIO_SetBits(GPIOA, GPIO_Pin_4);                          // 设置默认方向
    GPIO_ResetBits(GPIOA, GPIO_Pin_5);
    PWM_SetCompare2(0);                                       // 初始PWM为0
}

/**
  * 函    数：直流电机设置速度
  * 参    数：Speed 要设置的速度，范围：-100~100
  * 返 回 值：无
  */
void Motor_SetSpeed(int8_t Speed)
{
    if (Speed >= 0)                                           // 如果设置正转的速度值
    {
        GPIO_SetBits(GPIOA, GPIO_Pin_4);                      // PA4置高电平
        GPIO_ResetBits(GPIOA, GPIO_Pin_5);                    // PA5置低电平，设置方向为正转
        PWM_SetCompare2(Speed);                               // PWM设置为速度值
    }
    else                                                      // 否则，即设置反转的速度值
    {
        GPIO_ResetBits(GPIOA, GPIO_Pin_4);                    // PA4置低电平
        GPIO_SetBits(GPIOA, GPIO_Pin_5);                      // PA5置高电平，设置方向为反转
        PWM_SetCompare2(-Speed);                              // PWM设置为负的速度值
    }
}

/**
  * 函    数：直流电机2初始化
  * 参    数：无
  * 返 回 值：无
  */
void Motor2_Init(void)
{
    /*开启时钟*/
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);     // 开启GPIOB的时钟
    
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_13;  // PB12, PB13 控制方向
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);                    // 将PB12和PB13初始化为推挽输出
    
    /*设置初始状态，避免电机乱转*/
    GPIO_SetBits(GPIOB, GPIO_Pin_12);                         // 设置默认方向
    GPIO_ResetBits(GPIOB, GPIO_Pin_13);
    PWM_SetCompare1(0);                                       // 初始PWM为0 (使用CH1)
}

/**
  * 函    数：直流电机2设置速度
  * 参    数：Speed 要设置的速度，范围：-100~100
  * 返 回 值：无
  */
void Motor2_SetSpeed(int8_t Speed)
{
    if (Speed >= 0)                                           // 如果设置正转的速度值
    {
        GPIO_SetBits(GPIOB, GPIO_Pin_12);                     // PB12置高电平
        GPIO_ResetBits(GPIOB, GPIO_Pin_13);                   // PB13置低电平，设置方向为正转
        PWM_SetCompare1(Speed);                               // PWM设置为速度值 (使用CH1)
    }
    else                                                      // 否则，即设置反转的速度值
    {
        GPIO_ResetBits(GPIOB, GPIO_Pin_12);                   // PB12置低电平
        GPIO_SetBits(GPIOB, GPIO_Pin_13);                     // PB13置高电平，设置方向为反转
        PWM_SetCompare1(-Speed);                              // PWM设置为负的速度值 (使用CH1)
    }
}
