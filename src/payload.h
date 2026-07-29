#ifndef PAYLOAD_H
#define PAYLOAD_H
#include <zephyr/types.h>
#include <ctype.h>
#include <stdio.h>
#include "stdlib.h"
#include "stdbool.h"
#include "EPD/Display_EPD_W21_spi.h"
#include "EPD/Display_EPD_W21.h"
#include "EPD/Ap_29demo.h"	
#include "GUI/GUI_Paint.h"
#include "Fonts/fonts.h"
#define CONFIG_DX_BT24_RST_PIN  7
//#define CONFIG_DX_BT24_KEY_PIN  4 
#define CONFIG_DX_BT24_LINK_PIN 0 
//#define CONFIG_DX_BT24_WORK_PIN 0 
#define CONFIG_Power_5v_Pin     24
#define buzzer_Pin     16
#define CONFIG_Interrupt_Pin    11


#define LED_RED_PIN    13
#define LED_GREEN_PIN  12
#define LED_BLUE_PIN   20

#define CONFIG_USERKEY_PIN   8

typedef struct
{
	uint8_t  	exit_state;
	uint8_t  	exit_level;
	uint32_t 	count;
	uint32_t 	time_stamp;
	float 		humSHT;
	float 		temSHT;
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