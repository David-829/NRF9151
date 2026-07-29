#ifndef NDIR_H
#define NDIR_H

#include <zephyr/types.h>
#include <zephyr/drivers/uart.h>
#define CO2_TX_RX_CON_PIN		   19

void ndir_on(void);
void ndir_off(void);
void read_iic_id(void);
void iic_Init_measurement_mode(void);
void iic_swtich_ABC_cal(void);
uint16_t iic_co2_sensor_send(float press_compen);
uint8_t iic_calibration_mode(uint8_t yy,uint16_t zz);
uint8_t NDIR_I2C_Read_Len(uint8_t reg,uint8_t len,uint8_t *buf);
uint8_t NDIR_I2C_Wirte_Len(uint8_t reg,uint8_t len,const uint8_t *buf);
#endif

