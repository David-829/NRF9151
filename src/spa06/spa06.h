#ifndef SPA06_H
#define SPA06_H

#include <zephyr/types.h>
#include <stdint.h>
#include <stdbool.h> 


#define HW_ADR 0x76
#define CONTINUOUS_PRESSURE     1
#define CONTINUOUS_TEMPERATURE  2
#define CONTINUOUS_P_AND_T      3
#define PRESSURE_SENSOR     0
#define TEMPERATURE_SENSOR  1


struct spl07_003_calib_param_t {	
    int16_t c0;
    int16_t c1;
    int32_t c00;
    int32_t c10;
    int16_t c01;
    int16_t c11;
    int16_t c20;
    int16_t c21;
    int16_t c30;
    int16_t c31;
    int16_t c40;
};

struct spl07_003_t {	
    struct spl07_003_calib_param_t calib_param;/**<calibration data*/	
    uint8_t chip_id; /**<chip id*/	
    int32_t i32rawPressure;
    int32_t i32rawTemperature;
    int32_t i32kP;    
    int32_t i32kT;
};

void spl07_003_init(void);
void spl07_003_rateset(uint8_t iSensor, uint8_t u8OverSmpl, uint8_t u8SmplRate);
void spl07_003_start_temperature(void);
void spl07_003_start_pressure(void);
void spl07_003_start_continuous(uint8_t mode);
void spl07_003_get_raw_temp(void);
void spl07_003_get_raw_pressure(void);
float spl07_003_get_temperature(void);
float spl07_003_get_pressure(void);
#endif

