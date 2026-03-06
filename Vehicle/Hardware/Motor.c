#include "stm32f10x.h"
#include "PWM.h"

/**
  * 函数：直流电机初始化
  */
void Motor_Init(void)
{
    /*先初始化 PWM，再初始化 GPIO 方向控制*/
    PWM_Init();
    
    /*开启时钟*/
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);  // 改为 GPIOB
    
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5;  // PB4, PB5 (原 PA4, PA5)
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    /*设置初始状态*/
    GPIO_SetBits(GPIOB, GPIO_Pin_4);   // PB4
    GPIO_ResetBits(GPIOB, GPIO_Pin_5); // PB5
    PWM_SetCompare2(0);
}

/**
  * 函数：直流电机设置速度
  */
void Motor_SetSpeed(int8_t Speed)
{
    if (Speed >= 0)
    {
        GPIO_SetBits(GPIOB, GPIO_Pin_4);   // PB4
        GPIO_ResetBits(GPIOB, GPIO_Pin_5); // PB5
        PWM_SetCompare2(Speed);
    }
    else
    {
        GPIO_ResetBits(GPIOB, GPIO_Pin_4); // PB4
        GPIO_SetBits(GPIOB, GPIO_Pin_5);   // PB5
        PWM_SetCompare2(-Speed);
    }
}

/**
  * 函数：直流电机 2 初始化
  */
void Motor2_Init(void)
{
    /*开启时钟*/
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_13;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    /*设置初始状态*/
    GPIO_SetBits(GPIOB, GPIO_Pin_12);
    GPIO_ResetBits(GPIOB, GPIO_Pin_13);
    PWM_SetCompare1(0);
}

/**
  * 函数：直流电机 2 设置速度
  */
void Motor2_SetSpeed(int8_t Speed)
{
    if (Speed >= 0)
    {
        GPIO_SetBits(GPIOB, GPIO_Pin_12);
        GPIO_ResetBits(GPIOB, GPIO_Pin_13);
        PWM_SetCompare1(Speed);
    }
    else
    {
        GPIO_ResetBits(GPIOB, GPIO_Pin_12);
        GPIO_SetBits(GPIOB, GPIO_Pin_13);
        PWM_SetCompare1(-Speed);
    }
}
