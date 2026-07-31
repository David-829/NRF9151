#ifndef SHT31_H
#define SHT31_H

#include <zephyr/types.h>
#include <zephyr/drivers/uart.h>

void send_uart_data(uint8_t *txdata,uint8_t txdatalen);
int uart_setting(void);
void uart_IoInit(uint8_t status);	
void uart1_cb(const struct device *dev,struct uart_event *evt, void *user_data);
void MAX3485ESA_IoInit(void);
void MAX3485ESA_DeInit(void);
void uart1_suspend(void);
void bubleSort(uint16_t* data, uint8_t n);
void LMDS_memcpy(void);
void LMDS_Rest(void);
int LMDS_Data_processing(void);
void LMDS_getData(void);
void LMDS_Data_Read(void);
void LMDS_Init(void);
void LMDS_DeInit(void);
uint8_t LMDS_Connection_Test(void);
uint16_t GetCRC16(uint8_t *ptr,  uint8_t len);
uint8_t LMDS_Crc_Check(void);
#endif

