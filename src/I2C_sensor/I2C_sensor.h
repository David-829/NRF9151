
#ifndef I2C_SENSOR_H
#define I2C_SENSOR_H


#include <zephyr/types.h>
	 

uint16_t bh1750_read(void);
uint16_t I2C_read_data(void);
void LidarLite_init(void);
uint16_t LidarLite(void);
uint16_t waitbusy(uint8_t mode);

#endif 

