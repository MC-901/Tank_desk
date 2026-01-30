#include "stm32f10x.h"                  // Device header

/**
  * 函    数：PWM初始化
  * 参    数：无
  * 返 回 值：无
  */
void PWM_Init(void)
{
    /*开启时钟*/
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);  // 使用TIM3
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE); // 新增PB时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);

    /*GPIO初始化 - PA7对应TIM3_CH2 (电机1 PWM)*/
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;  // PA7 - 电机1 PWM
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /*GPIO初始化 - PA6对应TIM3_CH1 (电机2 PWM) - 替代PB0*/
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;  // PA6 - 电机2 PWM (替换PB0)
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /*配置时钟源*/
    TIM_InternalClockConfig(TIM3);

    /*时基单元初始化 - 统一频率*/
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInitStructure.TIM_Period = 7199;      // ARR = 7199 (7200-1)
    TIM_TimeBaseInitStructure.TIM_Prescaler = 0;      // PSC = 0
    TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure);

    /*输出比较初始化 - CH2 (电机1)*/ 
    TIM_OCInitTypeDef TIM_OCInitStructure;
    TIM_OCStructInit(&TIM_OCInitStructure);
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_Pulse = 0;  // 初始占空比为0
    TIM_OC2Init(TIM3, &TIM_OCInitStructure);  // TIM3_CH2

    /*输出比较初始化 - CH1 (电机2) - 替代CH3*/ 
    TIM_OCStructInit(&TIM_OCInitStructure);
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_Pulse = 0;  // 初始占空比为0
    TIM_OC1Init(TIM3, &TIM_OCInitStructure);  // TIM3_CH1 (替代CH3)

    /*TIM使能*/
    TIM_Cmd(TIM3, ENABLE);
}

/**
  * 函    数：PWM设置CCR (电机1)
  * 参    数：Compare 要写入的CCR的值，范围：0~100
  * 返 回 值：无
  */
void PWM_SetCompare2(uint16_t Compare)
{
    // 将0-100的值转换为0-7199的范围
    uint16_t pwm_value = (Compare * 7200) / 100;
    TIM_SetCompare2(TIM3, pwm_value);
}

/**
  * 函    数：PWM设置CCR (电机2) - 现在使用CH1
  * 参    数：Compare 要写入的CCR的值，范围：0~100
  * 返 回 值：无
  */
void PWM_SetCompare1(uint16_t Compare)  // 改为CH1
{
    // 将0-100的值转换为0-7199的范围
    uint16_t pwm_value = (Compare * 7200) / 100;
    TIM_SetCompare1(TIM3, pwm_value);
}
