#ifndef __NRF24L01_H
#define __NRF24L01_H

#include "stm32f10x.h"

// 模式定义
#define NRF_MODE_TX         0
#define NRF_MODE_RX         1

// 函数声明
void NRF24L01_Init(void);
uint8_t NRF24L01_DataAvailable(void);
void NRF24L01_ReadData(uint8_t *buf);
void NRF24L01_SetMode(uint8_t mode);
void NRF24L01_SendData(uint8_t* data, uint8_t len);
uint8_t NRF24L01_Transmit(uint8_t* data, uint8_t len);

#endif
