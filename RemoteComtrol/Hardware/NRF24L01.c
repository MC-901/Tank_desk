#include "nrf24l01.h"
#include "Timer.h"

// 寄存器定义
#define NRF_REG_CONFIG      0x00
#define NRF_REG_EN_AA       0x01
#define NRF_REG_SETUP_AW    0x03
#define NRF_REG_SETUP_RETR  0x04
#define NRF_REG_RF_CH       0x05
#define NRF_REG_RF_SETUP    0x06
#define NRF_REG_STATUS      0x07
#define NRF_REG_RX_ADDR_P0  0x0A
#define NRF_REG_TX_ADDR     0x10
#define NRF_REG_RX_PW_P0    0x11
#define NRF_CMD_W_REGISTER  0x20
#define NRF_CMD_R_REGISTER  0x00
#define NRF_CMD_R_RX_PAYLOAD 0x61
#define NRF_CMD_W_TX_PAYLOAD 0xA0
#define NRF_CMD_FLUSH_TX    0xE1
#define NRF_CMD_FLUSH_RX    0xE2
#define NRF_CMD_NOP         0xFF

// 引脚定义（全部 GPIOA）
#define NRF_CE_PORT   GPIOA
#define NRF_CE_PIN    GPIO_Pin_4
#define NRF_CSN_PORT  GPIOA
#define NRF_CSN_PIN   GPIO_Pin_3
#define NRF_SPI       SPI1

// 引脚控制
#define NRF_CE_HIGH()   GPIO_SetBits(NRF_CE_PORT, NRF_CE_PIN)
#define NRF_CE_LOW()    GPIO_ResetBits(NRF_CE_PORT, NRF_CE_PIN)
#define NRF_CSN_HIGH()  GPIO_SetBits(NRF_CSN_PORT, NRF_CSN_PIN)
#define NRF_CSN_LOW()   GPIO_ResetBits(NRF_CSN_PORT, NRF_CSN_PIN)

// SPI 读写
static uint8_t NRF_SPI_ReadWriteByte(uint8_t byte)
{
    while(SPI_I2S_GetFlagStatus(NRF_SPI, SPI_I2S_FLAG_TXE) == RESET);
    SPI_I2S_SendData(NRF_SPI, byte);
    while(SPI_I2S_GetFlagStatus(NRF_SPI, SPI_I2S_FLAG_RXNE) == RESET);
    return SPI_I2S_ReceiveData(NRF_SPI);
}

// 写寄存器
static void NRF_WriteReg(uint8_t reg, uint8_t value)
{
    NRF_CSN_LOW();
    NRF_SPI_ReadWriteByte(NRF_CMD_W_REGISTER | reg);
    NRF_SPI_ReadWriteByte(value);
    NRF_CSN_HIGH();
}

// 读寄存器
static uint8_t NRF_ReadReg(uint8_t reg)
{
    uint8_t value;
    NRF_CSN_LOW();
    NRF_SPI_ReadWriteByte(NRF_CMD_R_REGISTER | reg);
    value = NRF_SPI_ReadWriteByte(0xFF);
    NRF_CSN_HIGH();
    return value;
}

// 初始化
void NRF24L01_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);
    
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Pin = NRF_CE_PIN | NRF_CSN_PIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5 | GPIO_Pin_7;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    SPI_InitTypeDef SPI_InitStructure;
    SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
    SPI_InitStructure.SPI_Mode = SPI_Mode_Master;
    SPI_InitStructure.SPI_DataSize = SPI_DataSize_8b;
    SPI_InitStructure.SPI_CPOL = SPI_CPOL_Low;
    SPI_InitStructure.SPI_CPHA = SPI_CPHA_1Edge;
    SPI_InitStructure.SPI_NSS = SPI_NSS_Soft;
    SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_4;
    SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB;
    SPI_InitStructure.SPI_CRCPolynomial = 7;
    SPI_Init(NRF_SPI, &SPI_InitStructure);
    SPI_Cmd(NRF_SPI, ENABLE);
    
    NRF_CE_LOW();
    NRF_CSN_HIGH();
    Timer_Delay_ms(100);
    
    // 配置与接收端一致
    NRF_WriteReg(NRF_REG_EN_AA, 0x00);
    NRF_WriteReg(NRF_REG_SETUP_AW, 0x03);
    NRF_WriteReg(NRF_REG_SETUP_RETR, 0x00);
    NRF_WriteReg(NRF_REG_RF_CH, 0x40);      // 频道 64（与 RX 一致）
    NRF_WriteReg(NRF_REG_RF_SETUP, 0x07);
    NRF_WriteReg(NRF_REG_RX_PW_P0, 0x20);
    
    // 地址与接收端一致
    uint8_t addr[5] = {0xE7, 0xE7, 0xE7, 0xE7, 0xE7};
    
    NRF_CSN_LOW();
    NRF_SPI_ReadWriteByte(NRF_CMD_W_REGISTER | NRF_REG_RX_ADDR_P0);
    for(int i = 0; i < 5; i++) NRF_SPI_ReadWriteByte(addr[i]);
    NRF_CSN_HIGH();
    
    NRF_CSN_LOW();
    NRF_SPI_ReadWriteByte(NRF_CMD_W_REGISTER | NRF_REG_TX_ADDR);
    for(int i = 0; i < 5; i++) NRF_SPI_ReadWriteByte(addr[i]);
    NRF_CSN_HIGH();
    
    NRF_WriteReg(NRF_REG_STATUS, 0x70);
    NRF_CSN_LOW();
    NRF_SPI_ReadWriteByte(NRF_CMD_FLUSH_RX);
    NRF_CSN_HIGH();
    NRF_CSN_LOW();
    NRF_SPI_ReadWriteByte(NRF_CMD_FLUSH_TX);
    NRF_CSN_HIGH();
}

// 设置模式
void NRF24L01_SetMode(uint8_t mode)
{
    uint8_t config = 0x0E;
    
    if(mode == NRF_MODE_TX) {
        config |= 0x02;
    } else {
        config |= 0x01;
    }
    
    NRF_WriteReg(NRF_REG_CONFIG, config);
}

// 发送数据（带确认）
uint8_t NRF24L01_Transmit(uint8_t* data, uint8_t len)
{
    uint8_t status;
    uint8_t retry = 0;
    
    NRF_CE_LOW();
    
    // 写入 TX 缓冲区
    NRF_CSN_LOW();
    NRF_SPI_ReadWriteByte(NRF_CMD_W_TX_PAYLOAD);
    for(int i = 0; i < len; i++) {
        NRF_SPI_ReadWriteByte(data[i]);
    }
    NRF_CSN_HIGH();
    
    // 启动发送
    NRF_CE_HIGH();
    Timer_Delay_ms(1);
    
    // 等待发送完成（最多 10ms）
    while(retry < 10) {
        status = NRF_ReadReg(NRF_REG_STATUS);
        
        // 发送成功
        if(status & 0x20) {
            NRF_WriteReg(NRF_REG_STATUS, 0x20);  // 清除中断
            NRF_CE_LOW();
            return 1;
        }
        
        // 发送失败（达到最大重传）
        if(status & 0x10) {
            NRF_WriteReg(NRF_REG_STATUS, 0x10);
            NRF_CSN_LOW();
            NRF_SPI_ReadWriteByte(NRF_CMD_FLUSH_TX);
            NRF_CSN_HIGH();
            NRF_CE_LOW();
            return 0;
        }
        
        retry++;
        Timer_Delay_ms(1);
    }
    
    NRF_CE_LOW();
    return 0;
}

// 发送数据（不带确认）
void NRF24L01_SendData(uint8_t* data, uint8_t len)
{
    NRF_CE_LOW();
    
    NRF_CSN_LOW();
    NRF_SPI_ReadWriteByte(NRF_CMD_W_TX_PAYLOAD);
    for(int i = 0; i < len; i++) {
        NRF_SPI_ReadWriteByte(data[i]);
    }
    NRF_CSN_HIGH();
    
    NRF_CE_HIGH();
    Timer_Delay_ms(1);
    NRF_CE_LOW();
}

// 检查是否有数据
uint8_t NRF24L01_DataAvailable(void)
{
    uint8_t status = NRF_ReadReg(NRF_REG_STATUS);
    return (status & 0x40) != 0;
}

// 读取数据
void NRF24L01_ReadData(uint8_t* data)
{
    NRF_CSN_LOW();
    NRF_SPI_ReadWriteByte(NRF_CMD_R_RX_PAYLOAD);
    for(int i = 0; i < 8; i++) {
        data[i] = NRF_SPI_ReadWriteByte(0xFF);
    }
    NRF_CSN_HIGH();
    
    NRF_WriteReg(NRF_REG_STATUS, 0x40);
}
