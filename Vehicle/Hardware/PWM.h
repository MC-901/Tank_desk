#ifndef __PWM_H
#define __PWM_H

void PWM_Init(void);
void PWM_SetCompare1(uint16_t Compare);  // 电机 1 PWM (TIM2_CH1, PA0)
void PWM_SetCompare2(uint16_t Compare);  // 电机 2 PWM (TIM2_CH2, PA1)

#endif
