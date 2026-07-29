#ifndef SHT31_H
#define SHT31_H

#include <zephyr/drivers/i2c.h>


#define SHT30_ADDR 0x44
#define SHT30_MEASURE_HIGHREP_SINGLE 0x2C06
#define SHT30_READ_LEN 6
#define SHT31_CMD_SLEEP          0x3093  

int sht31_init(const struct device *i2c_dev);
uint8_t sht3x_Detect(void);
int sht31_read(const struct device *i2c_dev, float *temperature, float *humidity);
int sht31_send_command(const struct device *i2c_dev,uint16_t command);
int sht31_sleep(const struct device *i2c_dev);
void sht31Data(float* tem,float* hum);
#endif

