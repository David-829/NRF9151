#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "payload.h"
#include "sht31/sht31.h"
#include "nbInit/nbInit.h"
#include <modem/modem_battery.h>
#include "timer.h"

static char sensor_data[CONFIG_DATA_UPLOAD_SIZE_BYTES]={0};
SENSOR sensor ={.data=sensor_data};
extern unsigned char BW_Image[5808];
extern uint8_t  alarm_flags;

void collect_data(SENSOR* Sensor)
{	
	modem_battery_voltage_get(&Sensor->bat_mv);
	printk("Bat:%d mv\n",Sensor->bat_mv);	
    sht31Data(&Sensor->temSHT,&Sensor->humSHT);    
}

void txPayLoadDeal(SENSOR* Sensor)
{	
    char screen_data[10];	
	uint16_t fabs_value;
	memset(Sensor->data,0,sizeof((char*)Sensor->data));
    Sensor->data_len = 0;

	struct tm localtime;
	SysTimeLocalTime( sensor.time_stamp, &localtime ); 	  	
	sprintf(Sensor->data+strlen(Sensor->data), "{\"IMEI\":\"%s\",\"IMSI\":\"%s\",\"Model\":\"%s\",\"fcnt\":\"%d\",\"signal\":\"%d\",\"bat\":%.2f,\"temperature\":%.1f,\"humidity\":%.1f,\"alarm\":\"%d\",\"i_flag\":\"%d\",\"time\":\"%d-%d-%dT%02d:%02d:%02dZ\",\"latitude\":%f,\"longitude\":%f,\"gps_time\":\"%02u/%02u/%02u,%02u:%02u:%02u\"}\0",
	user.deui,user.ccid,firmware_title,sys.uplink_count,nb.singal,Sensor->bat_mv/1000.0,Sensor->temSHT,Sensor->humSHT,alarm_flags,sys.exit_flag,localtime.tm_year+1900,localtime.tm_mon,localtime.tm_mday,localtime.tm_hour,localtime.tm_min,localtime.tm_sec,
	sensor.latitude,sensor.longitude,sensor.gps_year,sensor.gps_month,sensor.gps_day,sensor.gps_hour,
	sensor.gps_minute,sensor.gps_seconds);      
    
    Sensor->data_len = strlen(Sensor->data);

	EPD_GPIO_Init();
    Paint_NewImage(BW_Image, EPD_WIDTH, EPD_HEIGHT, 90, WHITE); //Set screen size and display orientation
	EPD_HW_Init_GUI();
	Paint_SelectImage(BW_Image);//Set the virtual canvas data storage location
	Paint_Clear(WHITE);
	EPD_HW_Init_Fast();
     memcpy(BW_Image,dragino_data,5808);	
	 	
	if(Sensor->bat_mv>3300)
	 Paint_DrawString_CN(220, 2, "4", &Font_bat, WHITE, BLACK);		
	else if(Sensor->bat_mv>3100)	
	 Paint_DrawString_CN(220, 2, "3", &Font_bat, WHITE, BLACK);	
	else if(Sensor->bat_mv>3000)	
	 Paint_DrawString_CN(220, 2, "1", &Font_bat, WHITE, BLACK);	
	else if(Sensor->bat_mv>2800)	
	 Paint_DrawString_CN(220, 2, "1", &Font_bat, WHITE, BLACK);		
	else
	 Paint_DrawString_CN(220, 2, "0", &Font_bat, WHITE, BLACK);	


	if(nb.singal>25)
	 Paint_DrawString_CN(188, 3, "4", &Font_signal, WHITE, BLACK);	
	else if(nb.singal>20)	
	 Paint_DrawString_CN(188, 3, "3", &Font_signal, WHITE, BLACK);	
	else if(nb.singal>12)	
	 Paint_DrawString_CN(188, 3, "2", &Font_signal, WHITE, BLACK);	
	else
	 Paint_DrawString_CN(188, 3, "1", &Font_signal, WHITE, BLACK);			

    memset(screen_data,0,sizeof(screen_data));
    if(Sensor->temSHT<0)
	{
	 Paint_DrawString_CN(0, 68, "-", &Font70, WHITE, BLACK);	
	}
	sprintf(screen_data,"%d",(int8_t)Sensor->temSHT);
	Paint_DrawString_CN(20, 60, (const char*)screen_data, &Font80, WHITE, BLACK);	
 	fabs_value=fabs(Sensor->temSHT*10);	
	fabs_value = fabs_value%10;
    sprintf(screen_data,"%d",fabs_value);
	Paint_DrawString_CN(100, 102, ".", &Font40, WHITE, BLACK);		
	Paint_DrawString_CN(110, 102,  (const char*)screen_data, &Font40, WHITE, BLACK);

    sprintf(screen_data,"%d",(int8_t)Sensor->humSHT);	
	Paint_DrawString_CN(150, 78, (const char*)screen_data, &Font60, WHITE, BLACK);	
	Paint_DrawString_CN(220, 102, ".", &Font40, WHITE, BLACK);		
	fabs_value=Sensor->humSHT*10;	
	fabs_value = fabs_value%10;	
    sprintf(screen_data,"%d",fabs_value);		
	Paint_DrawString_CN(230, 111, (const char*)screen_data, &Font30, WHITE, BLACK);		 
	EPD_WhiteScreen_ALL_Fast(BW_Image);
	EPD_DeepSleep();
}

void downilnk_check_data(SENSOR* Sensor)
{
	memset(Sensor->data,0,sizeof((char*)Sensor->data));
    Sensor->data_len = 0;
	sprintf(Sensor->data+strlen(Sensor->data), "{\"IMEI\":\"%s\",\"Image Version\":\"%s\",\"NB-IoT Stack\":\"%s\",\"Model\":\"%s\"}",user.deui,AT_VERSION_STRING,nbiot_stack,firmware_title);
    Sensor->data_len = strlen(Sensor->data);
}

void downilnk_ack_data(SENSOR* Sensor)
{
	memset(Sensor->data,0,sizeof((char*)Sensor->data));
    Sensor->data_len = 0;
	sprintf(Sensor->data+strlen(Sensor->data), "{\"IMEI\":\"%s\",\"Downklink_Ack\":\"success\"}",user.deui);	 
    Sensor->data_len = strlen(Sensor->data);
}