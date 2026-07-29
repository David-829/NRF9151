#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "payload.h"
#include "I2C_A/I2C_A.h"
#include "sht4x/sht4x.h"
#include "ndir/ndir.h"
#include "spa06/spa06.h"
#include "nbInit/nbInit.h"
#include <modem/modem_battery.h>
#include "timer.h"

static char sensor_data[CONFIG_DATA_UPLOAD_SIZE_BYTES]={0};
SENSOR sensor ={.data=sensor_data};
static float record_temp=0.0,record_hum=0.0,record_press=0.0;
static int16_t temp_tmp=0;
static uint16_t hum_tmp=0;		
static uint16_t press_temp;
static uint16_t co2_temp=0;
extern bool bme280_templs,bme280_temphs,co2_templs,co2_temphs;
void collect_data(SENSOR* Sensor)
{	
	modem_battery_voltage_get(&Sensor->bat_mv);
	printk("Bat:%d mv\n",Sensor->bat_mv);	

	TMP117_I2C_GPIO_MODE_Config();	
	sht4x_data_t get_sht4x_data;
	sht4x_get_data(&get_sht4x_data);				
	Sensor->temperature=get_sht4x_data.temp_sht;
	Sensor->humidity=get_sht4x_data.hum_sht;	
	temp_tmp=get_sht4x_data.temp_sht*10;
	hum_tmp=get_sht4x_data.hum_sht*10;
	
	spl07_003_start_temperature();
	k_sleep(K_MSEC(70));
	spl07_003_get_raw_temp();
	spl07_003_start_pressure();
	k_sleep(K_MSEC(70));
	spl07_003_get_raw_pressure();
	spl07_003_get_temperature();
	Sensor->pressure=spl07_003_get_pressure();
	press_temp=Sensor->pressure;	

	co2_temp=iic_co2_sensor_send(Sensor->pressure);
	if(co2_temp>=10000)
	{
		k_sleep(K_MSEC(1000));
		co2_temp=iic_co2_sensor_send(Sensor->pressure);
	}
	Sensor->co2=co2_temp;
	printk("temperature: %.2f, humidity: %.1f, pressure: %.2f, co2:%d\r\n",Sensor->temperature,Sensor->humidity,Sensor->pressure,Sensor->co2);
}

void txPayLoadDeal(SENSOR* Sensor)
{	
	memset(Sensor->data,0,sizeof((char*)Sensor->data));
    Sensor->data_len = 0;

	struct tm localtime;
	SysTimeLocalTime( sensor.time_stamp, &localtime ); 	
	sprintf(Sensor->data+strlen(Sensor->data), "{\"IMEI\":\"%s\",\"IMSI\":\"%s\",\"Model\":\"%s\",\"fcnt\":\"%d\",\"signal\":\"%d\",\"bat\":%.2f,\"temperature\":%.1f,\"humidity\":%.1f,\"pressure\": %.1f,\"co2\":%d,\"TEMPL_flag\":%d,\"TEMPH_flag\":%d,\"CO2L_flag\":%d,\"CO2H_flag\":%d,\"time\":\"%d-%d-%dT%02d:%02d:%02dZ\",\"latitude\":%f,\"longitude\":%f,\"gps_time\":\"%02u/%02u/%02u,%02u:%02u:%02u\"}\0",
	user.deui,user.ccid,firmware_title,sys.uplink_count,nb.singal,Sensor->bat_mv/1000.0,Sensor->temperature,Sensor->humidity,Sensor->pressure,Sensor->co2,
	bme280_templs,bme280_temphs,co2_templs,co2_temphs,
	localtime.tm_year+1900,localtime.tm_mon,localtime.tm_mday,localtime.tm_hour,localtime.tm_min,localtime.tm_sec,
	sensor.latitude,sensor.longitude,sensor.gps_year,sensor.gps_month,sensor.gps_day,sensor.gps_hour,
	sensor.gps_minute,sensor.gps_seconds);      
    
    Sensor->data_len = strlen(Sensor->data);
	display_status(1,co2_temp,temp_tmp,hum_tmp,press_temp,nb.singal,Sensor->bat_mv,0);	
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