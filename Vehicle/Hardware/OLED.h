// OLED.h
#ifndef __OLED_H
#define __OLED_H

#include "stm32f10x.h"

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char);
void OLED_ShowString(uint8_t Line, uint8_t Column, const char *String);  // 添加 const
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Num, uint8_t Length);
void OLED_ShowHex(uint8_t Line, uint8_t Column, uint32_t Num, uint8_t Length);
void OLED_ShowBin(uint8_t Line, uint8_t Column, uint32_t Num, uint8_t Length);

#endif
