#ifndef __NBINIT_H__
#define __NBINIT_H__

#include <zephyr/types.h>
#include <ctype.h>
#include <stdio.h>
#include "stdlib.h"
#include "stdbool.h"

#define nbiot_stack 	"NRF9151-001"
#define UDP_PRO   0x02
#define MQTT_PRO  0x03
#define TCP_PRO   0x04

#define firmware_title      "CO2-FE"
#define AT_VERSION_STRING 	"v1.0.0"
#define product_id 			0x01

typedef enum
{
 model1 =1,
 model2 ,
 model3 ,
 model4 ,
 model5 ,
 model6 ,
}model;

typedef enum
{
	fail = 0,
	success ,
	sending,
	running,
	upgrading,
	no_status,
	invalid,
	search,
	gps_locating,	
	effective 
}NBState;

typedef struct
{
	uint8_t 	singal;										//Signal strength, always less than 99 
	uint8_t  	uplink_flag;								 //Send flag 
	uint8_t     first_flag;										 //DNS flag 
	uint8_t  	recieve_flag;				 				 //Serial reception completion flag
	uint8_t		recieve_ack_flag;
	uint8_t     resend_count;
	uint8_t     ack_send_flag;
	uint8_t		imsi[16];						 				 //IMSI number
	uint8_t		imei[16];						 				 //IMEI number
	uint8_t		date[30];	
	uint8_t 	lte_connect;	
	uint8_t 	socket_connect;	
	uint8_t 	succes_Status;		
	uint8_t 	cert_status;	
}NB;

typedef struct
{
	uint8_t*		pwd;		   	 		//System password
	uint8_t			pwd_flag;		 		//Password correct flag
	uint8_t			fdr_flag;		 		//FDR flag
	uint8_t  		mod;				   	//mode
	uint8_t  		inmod;			   	//Interrupt mode
	uint32_t 		tdc;				   	//Send cycle
	uint16_t 		power_time;	 		//Power on time 
	uint32_t 		uplink_count; 	//Number of postings
	uint8_t  		protocol;		 		//protocol
	uint16_t 		rxdl;				 		//Receiving time
	uint8_t         csq_time;
    uint8_t         dns_time;	
    uint8_t         ddns_flag;	
	uint8_t  		platform;		
	bool  		    tlsmod;		 
	uint32_t  		user_tag;		
	uint8_t			log_seq;
	uint8_t			downlink_debug;
	uint8_t			gps_flag;	
	uint8_t	        gnss_timer;	
	uint16_t        gps_tdc;
	uint8_t			retransmission_flag;
	uint8_t			catm1mode;			
	uint8_t			nbmode;		
	uint8_t			lte_prefer;		
	uint8_t			mqtt_qos;	
	uint8_t			udpmode;	
	uint16_t		sfntime;		  
}SYSTEM;

typedef struct
{
	uint8_t  deui[16];
	uint8_t  ccid[16];
	uint8_t  add[70];
	uint16_t  add_port;
	uint8_t  add_ip[50];
	uint8_t  dns_add[41];
	uint8_t  apn[41];
	uint8_t  client[129];
	uint8_t  uname[129];
	uint8_t  pwd[201];
	uint8_t  pubtopic[129];
	uint8_t  subtopic[129];
	uint8_t  operator_code[64];	
	uint8_t  apnusername[21];
	uint8_t  apnpassword[21];	
}USER;



extern SYSTEM sys;
extern USER user;
extern NB nb;

uint8_t BSP_sensor_Init(void);
void watch_bme280_co2(uint8_t flag1,uint8_t flag2);
uint16_t string_touint(void);
void new_firmware_update(void);
void rxPayLoadDeal(char* payload);
void StrToHex(char *pbDest, char *pszSrc, int nLen);
void User_Init(void);
int socket_connect(void);
int user_udp_event(void);
int user_tcp_event(void);
int user_mqtt_event(void);
void display_status(uint8_t status,uint16_t co2,int16_t tmp,uint16_t hum,uint16_t press,int16_t rssi,uint16_t bat,uint8_t nosleep);
void display_freq(char *str1,char *str2);
#endif