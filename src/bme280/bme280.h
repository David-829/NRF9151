#ifndef BME280_H
#define BME280_H

#include <zephyr/types.h>

typedef struct
{
  uint16_t dig_t1;
  int16_t dig_t2;
  int16_t dig_t3;
  uint16_t dig_p1;
  int16_t dig_p2;
  int16_t dig_p3;
  int16_t dig_p4;
  int16_t dig_p5;
  int16_t dig_p6;
  int16_t dig_p7;
  int16_t dig_p8;
  int16_t dig_p9;
  uint8_t dig_h1;
  int16_t dig_h2;
  uint8_t dig_h3;
  int16_t dig_h4;
  int16_t dig_h5;
  int8_t dig_h6;
  int32_t t_fine;
}bme280_calib_data;

typedef struct 
{
  uint32_t pressure;
  int32_t temperature;
  uint32_t humidity;
}bme280_data;

typedef struct 
{
  uint32_t pressure;
  uint32_t temperature;
  uint32_t humidity;
}bme280_uncomp_data;

typedef struct 
{
  float pressure;
  float temperature;
  float humidity;
}bme280_reading_data;

#define BME280_REGISTER_DIG_T1  0x88
#define BME280_REGISTER_DIG_T2  0x8A
#define BME280_REGISTER_DIG_T3  0x8C

#define BME280_REGISTER_DIG_P1  0x8E
#define BME280_REGISTER_DIG_P2  0x90
#define BME280_REGISTER_DIG_P3  0x92
#define BME280_REGISTER_DIG_P4  0x94
#define BME280_REGISTER_DIG_P5  0x96
#define BME280_REGISTER_DIG_P6  0x98
#define BME280_REGISTER_DIG_P7  0x9A
#define BME280_REGISTER_DIG_P8  0x9C
#define BME280_REGISTER_DIG_P9  0x9E

#define BME280_REGISTER_DIG_H1  0xA1
#define BME280_REGISTER_DIG_H2  0xE1
#define BME280_REGISTER_DIG_H3  0xE3
#define BME280_REGISTER_DIG_H4  0xE4
#define BME280_REGISTER_DIG_H5  0xE5
#define BME280_REGISTER_DIG_H6  0xE7

#define BME280_REGISTER_CHIPID    0xD0
#define BME280_REGISTER_VERSION   0xD1
#define BME280_REGISTER_SOFTRESET 0xE0

#define BME280_REGISTER_CAL26     0xE1

#define BME280_REGISTER_CONTROLHUMID  0xF2
#define BME280_REGISTER_STATUS  			0XF3
#define BME280_REGISTER_CONTROL  			0xF4
#define BME280_REGISTER_CONFIG  			0xF5
#define BME280_REGISTER_PRESSUREDATA  0xF7
#define BME280_REGISTER_TEMPDATA  		0xFA
#define BME280_REGISTER_HUMIDDATA  		0xFD
	
void SPI_Iodeinit(void);
void BME280_GPIO_Init(void);
void BME280_init(void);
uint8_t BME280_Read(uint8_t addr);
void BME280_Write(uint8_t addr,uint8_t wdata);
void BME280_readdate(bme280_reading_data *bme280,uint8_t sw1,uint8_t sw2,uint8_t sw3);
void parse_temp_press_calib_data(bme280_calib_data *calib_data);
void parse_humidity_calib_data(bme280_calib_data *calib_data);
float compensate_temperature(bme280_uncomp_data *uncomp_data,bme280_calib_data *calib_data);
float compensate_pressure(bme280_uncomp_data *uncomp_data,bme280_calib_data *calib_data);
float compensate_humidity(bme280_uncomp_data *uncomp_data,bme280_calib_data *calib_data);

#endif