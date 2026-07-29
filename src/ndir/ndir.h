#ifndef NDIR_H
#define NDIR_H

#include <zephyr/types.h>
#include <zephyr/drivers/uart.h>
#define CO2_TX_RX_CON_PIN		   2

void CRC16(uint8_t *ptr,uint16_t len,uint8_t crcdata[]);
uint8_t check_returndata(void);
void send_command(uint8_t num,uint8_t commanddata[],uint8_t commandlen,uint8_t crc);
uint8_t send_command_temp(uint8_t num,uint8_t commanddata[],uint8_t commandlen,uint8_t crc);
void Init_measurement_mode(void);
void swtich_ABC_cal(void);
void send_uart_data(uint8_t *txdata,uint8_t txdatalen);
uint16_t co2_sensor_send(uint16_t press_compen);
uint8_t calibration_mode(uint8_t yy,uint16_t zz);
int uart_setting(void);
void uart_IoInit(uint8_t status);	
void uart1_cb(const struct device *dev,struct uart_event *evt, void *user_data);
void ndir_on(void);
void ndir_off(void);
void uart1_suspend(void);
#endif

