#ifndef PAYLOAD_H
#define PAYLOAD_H
#include <zephyr/types.h>
#include <ctype.h>
#include <stdio.h>
#include "stdlib.h"
#include "stdbool.h"

#define CONFIG_DX_BT24_RST_PIN  7
#define CONFIG_DX_BT24_KEY_PIN  4 
#define CONFIG_DX_BT24_LINK_PIN 1 
#define CONFIG_DX_BT24_WORK_PIN 0 
#define CONFIG_Power_5v_Pin     24

#define CONFIG_Interrupt_Pin    11
#define CONFIG_Interrupt_Pa4    19
#define CONFIG_Interrupt_Pa8    17

#define LED_RED_PIN    13
#define LED_GREEN_PIN  12
#define LED_BLUE_PIN   20

#define CONFIG_USERKEY_PIN   8

typedef struct
{
	uint8_t  	exit_state;
	uint8_t  	exit_level;
	uint8_t  	exit_state_pa4;
	uint8_t  	exit_level_pa4;
	uint8_t  	exit_state_pa8;
	uint8_t  	exit_level_pa8;		
	uint32_t 	exit_count;
	uint32_t 	exit_count_pa4;
	uint32_t 	exit_count_pa8;	
	uint8_t 	count_mode;
	uint32_t 	time_stamp;
	int 		temDs18b20_1;
	int 		temDs18b20_2;
	int 		temDs18b20_3;	
	float 		humSHT;
	float 		temSHT;
	float temp_tmp117;
	int32_t Weight;
	uint16_t 	adc1;
	uint16_t 	adc2;
	uint16_t 	adc3;
	uint16_t  distance;
	uint16_t illuminance;
	float 		GapValue;		
	int 	    bat_mv;
	char*  		data;	
	uint16_t  data_len;	
    double		latitude;	
    double		longitude;	
	uint16_t    gps_year;
	uint8_t     gps_month;
	uint8_t     gps_day;
	uint8_t     gps_hour;
	uint8_t    gps_minute;
	uint8_t    gps_seconds;		
}SENSOR;

void collect_data(SENSOR* Sensor);
void txPayLoadDeal(SENSOR* Sensor);
void downilnk_check_data(SENSOR* Sensor);
void downilnk_ack_data(SENSOR* Sensor);
extern SENSOR sensor;
#endif