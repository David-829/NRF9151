#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "payload.h"
#include "mr03/mr03.h"
#include "nbInit/nbInit.h"
#include <modem/modem_battery.h>
#include "timer.h"
#include <nrfx_wdt.h>
#include <zephyr/drivers/gpio.h>
#include <hal/nrf_gpio.h>

static char sensor_data[CONFIG_DATA_UPLOAD_SIZE_BYTES]={0};
SENSOR sensor ={.data=sensor_data};
extern uint8_t  alarm_flags;
static const struct device *gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));
static nrfx_wdt_t wdt = NRFX_WDT_INSTANCE(0);
static nrfx_wdt_channel_id wdt_channel_id;

void collect_data(SENSOR* Sensor)
{	
	modem_battery_voltage_get(&Sensor->bat_mv);
	printk("Bat:%d mv\n",Sensor->bat_mv);	
	gpio_pin_set(gpio_dev, CONFIG_Power_5v_Pin, 0);//Enable 5v power supply	
	k_sleep(K_MSEC(2000));
	if(sys.power_time!=0)
	{
		for(int i=0;i<=(int)(sys.power_time/100);i++)
		{
			 k_sleep(K_MSEC(100));
       if((i%99==0)&&(i!=0))
			 {
			  nrfx_wdt_channel_feed(&wdt, wdt_channel_id);
			 }
		}
	}		
    uart_IoInit(1);
	LMDS_Init();	
	LMDS_getData();	
  	LMDS_DeInit();	 
	Sensor->distance = LMDS_Data_processing();		
	gpio_pin_set(gpio_dev, CONFIG_Power_5v_Pin, 1);//Disable 5v power supply	
}

void txPayLoadDeal(SENSOR* Sensor)
{	
	memset(Sensor->data,0,sizeof((char*)Sensor->data));
    Sensor->data_len = 0;
	struct tm localtime;
	SysTimeLocalTime( sensor.time_stamp, &localtime ); 	  	
	sprintf(Sensor->data+strlen(Sensor->data), "{\"IMEI\":\"%s\",\"IMSI\":\"%s\",\"Model\":\"%s\",\"fcnt\":\"%d\",\"signal\":\"%d\",\"bat\":%.2f,\"distance\":%d,\"alarm\":\"%d\",\"i_flag\":\"%d\",\"time\":\"%d-%d-%dT%02d:%02d:%02dZ\",\"latitude\":%f,\"longitude\":%f,\"gps_time\":\"%02u/%02u/%02u,%02u:%02u:%02u\"}\0",
	user.deui,user.ccid,firmware_title,sys.uplink_count,nb.singal,Sensor->bat_mv/1000.0,Sensor->distance,alarm_flags,sys.exit_flag,localtime.tm_year+1900,localtime.tm_mon,localtime.tm_mday,localtime.tm_hour,localtime.tm_min,localtime.tm_sec,
	sensor.latitude,sensor.longitude,sensor.gps_year,sensor.gps_month,sensor.gps_day,sensor.gps_hour,
	sensor.gps_minute,sensor.gps_seconds);      
    Sensor->data_len = strlen(Sensor->data);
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