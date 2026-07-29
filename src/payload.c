#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "payload.h"
#include "sht31/sht31.h"
#include "DS18B20/DS18B20.h"
#include "adc/adc.h"
#include "nbInit/nbInit.h"
#include <modem/modem_battery.h>
#include "timer.h"
#include "I2C_A/I2C_A.h"
#include "ult/ult.h"
#include "TMP117_I2C/TMP117_I2C.h"
#include "weight/weight.h"
#include <zephyr/drivers/gpio.h>
#include <nrfx_wdt.h>

static char sensor_data[CONFIG_DATA_UPLOAD_SIZE_BYTES]={0};
SENSOR sensor ={.data=sensor_data};
static const struct device *gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));
static float tmp117_temp_record=10;
extern uint8_t i2c_flags;
extern uint8_t mode2_flag;
static nrfx_wdt_t wdt = NRFX_WDT_INSTANCE(0);
static nrfx_wdt_channel_id wdt_channel_id;
extern bool bh1750flags;

void collect_data(SENSOR* Sensor)
{	
	modem_battery_voltage_get(&Sensor->bat_mv);
	printk("Bat:%d mv\n",Sensor->bat_mv);	

	gpio_pin_set(gpio_dev, CONFIG_Power_5v_Pin, 0);
	k_sleep(K_MSEC(1000));
	if(sys.power_time!=0)
	{
		for(uint16_t i=0;i<=(uint16_t)(sys.power_time/100);i++)
		{
			k_sleep(K_MSEC(100));
			if((i%99==0)&&(i!=0))
			 {
				nrfx_wdt_channel_feed(&wdt, wdt_channel_id);		 
			 }				 
		}
	}		

    if(sys.mod==1 || sys.mod==3 || sys.mod==8)
	{
		I2C_GPIO_MODE_Config();	
		if(i2c_flags==1)
		{
			sht3x_data_t get_sht3x_data;	
			sht3x_get_data(&get_sht3x_data);	  
			Sensor->temSHT=get_sht3x_data.temp_sht;
			Sensor->humSHT=get_sht3x_data.hum_sht;	
			printk("temp: %.2f°C, hum: %.1f%%\r\n",Sensor->temSHT,Sensor->humSHT);	
		} 
		if(i2c_flags==2)
		{
			Sensor->illuminance=I2C_read_data();	
		} 
		I2C_GPIO_MODE_ANALOG();	
	}

    if(sys.mod!=7&& sys.mod!=8)
	{
		Sensor->adc1=ADC_data(SAADC_PA4_PIN); 
	    if(sys.mod==3)	
		{ 
			Sensor->adc2=ADC_data(SAADC_PA5_PIN); 
			Sensor->adc3=ADC_data(SAADC_PA8_PIN); 				
		}
	}

    if(sys.mod==1)
	{
		Sensor->exit_level_pa4= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pa4);	
		Sensor->temDs18b20_1=(int)(DS18B20_GetTemp_SkipRom(1)*10);
		Sensor->exit_level= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pin);	
	}
    else if(sys.mod==2)
	{
		Sensor->exit_level_pa4= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pa4);
		Sensor->temDs18b20_1=(int)(DS18B20_GetTemp_SkipRom(1)*10);
		Sensor->exit_level= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pin);	
		if(mode2_flag==1)
		{			
			I2C_GPIO_MODE_Config();
			LidarLite_init();			 
			Sensor->distance=LidarLite();	
			I2C_GPIO_MODE_ANALOG();				
			printk("lidar_lite_distance:%d cm\r\n",(Sensor->distance/10));
			k_sleep(K_MSEC(20));			
		}
		else if(mode2_flag==2)
		{
			GPIO_ULT_INPUT_Init();
			GPIO_ULT_OUTPUT_Init();	
			Sensor->distance=ULT_test();
			GPIO_ULT_INPUT_DeInit();
			GPIO_ULT_OUTPUT_DeInit();	
			printk("ULT_distance:%d mm\r\n",Sensor->distance);
			k_sleep(K_MSEC(20));		
		}
		else
		{
			Sensor->distance = 65535;				
		} 			
	}
	else if(sys.mod==3)
	{
		Sensor->exit_level_pa4= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pa4);			
		Sensor->exit_level= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pin);				    		
	}
	else if(sys.mod==4)
	{		
		Sensor->exit_level_pa4= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pa4);	
		Sensor->temDs18b20_1=(int)(DS18B20_GetTemp_SkipRom(1)*10);
		Sensor->temDs18b20_2=(int)(DS18B20_GetTemp_SkipRom(2)*10);
		Sensor->temDs18b20_3=(int)(DS18B20_GetTemp_SkipRom(3)*10);				
		Sensor->exit_level= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pin);	
	}	
	else if(sys.mod==5)
	{
		Sensor->exit_level_pa4= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pa4);	
		Sensor->temDs18b20_1=(int)(DS18B20_GetTemp_SkipRom(1)*10);	
		Sensor->exit_level= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pin);				
		WEIGHT_SCK_Init();
		WEIGHT_DOUT_Init();		 
		Sensor->Weight=Get_Weight();		
		WEIGHT_SCK_DeInit();
		WEIGHT_DOUT_DeInit();					
		printk("HX711_Weight:%d g\r\n",(int)Sensor->Weight);
		k_sleep(K_MSEC(20));				    		
	}	
	else if(sys.mod==6)
	{		
		Sensor->temDs18b20_1=(int)(DS18B20_GetTemp_SkipRom(1)*10);	
		Sensor->exit_level_pa4= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pa4);			
	}
	else if(sys.mod==7)
	{	
		Sensor->adc2=ADC_data(SAADC_PA5_PIN); 
		Sensor->exit_level_pa4= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pa4);			
		Sensor->exit_level_pa8= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pa8);			
		Sensor->exit_level= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pin);			
		Sensor->temDs18b20_1=(int)(DS18B20_GetTemp_SkipRom(1)*10);	
	}
	else if(sys.mod==8)
	{		
		Sensor->exit_level_pa4= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pa4);	
	}
	else if(sys.mod==9)
	{
		Sensor->exit_level_pa4= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pa4);	
		Sensor->temDs18b20_1=(int)(DS18B20_GetTemp_SkipRom(1)*10);		
		Sensor->exit_level= gpio_pin_get(gpio_dev,CONFIG_Interrupt_Pin);						
		TMP117_I2C_GPIO_MODE_Config();
		Sensor->temp_tmp117=get_tmp117_temp();
		
		if(Sensor->temp_tmp117-tmp117_temp_record>20 || Sensor->temp_tmp117-tmp117_temp_record<-20)
		{
			TMP117_soft_reset();
			Sensor->temp_tmp117=get_tmp117_temp();
		}
		
		if(Sensor->temp_tmp117!=327.67)
		{
			tmp117_temp_record=Sensor->temp_tmp117;
		}	
			if(Sensor->temp_tmp117!=327.67)
			{			
				printk("TMP117_temp=%.2f\n\r",Sensor->temp_tmp117);
			}
			else
			{
				printk("TMP117_temp=NULL\n\r");				
			}			
	}
		gpio_pin_set(gpio_dev, CONFIG_Power_5v_Pin, 1);					
}

void txPayLoadDeal(SENSOR* Sensor)
{	
	memset(Sensor->data,0,sizeof((char*)Sensor->data));
    Sensor->data_len = 0;
	struct tm localtime;
	SysTimeLocalTime( sensor.time_stamp, &localtime ); 	  	
	sprintf(Sensor->data+strlen(Sensor->data), "{\"IMEI\":\"%s\",\"IMSI\":\"%s\",\"Model\":\"%s\",\"fcnt\":\"%d\",\"mod\":%d,\"signal\":\"%d\",\"bat\":%.2f,",user.deui,user.ccid,firmware_title,sys.uplink_count,sys.mod,nb.singal,Sensor->bat_mv/1000.0);    
    if(sys.mod==1)
	{
		sprintf(Sensor->data+strlen(Sensor->data), "\"DS18B20_Temp\":%.1f,",(float)sensor.temDs18b20_1/10.0);	
        sprintf(Sensor->data+strlen(Sensor->data), "\"digital_in\":%d,",sensor.exit_level_pa4);	
	    sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt\":%d,",sensor.exit_state);		
		sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt_level\":%d,",sensor.exit_level);	
		sprintf(Sensor->data+strlen(Sensor->data), "\"adc1\":%d,",sensor.adc1);	
		if(bh1750flags==1)
			sprintf(Sensor->data+strlen(Sensor->data), "\"illuminance\":%d",sensor.illuminance);	
		else
			sprintf(Sensor->data+strlen(Sensor->data), "\"temperature\":%.1f,\"humidity\":%.1f",sensor.temSHT,sensor.humSHT);	
	}
    else if(sys.mod==2)
	{
		sprintf(Sensor->data+strlen(Sensor->data), "\"DS18B20_Temp\":%.1f,",(float)sensor.temDs18b20_1/10.0);	
        sprintf(Sensor->data+strlen(Sensor->data), "\"digital_in\":%d,",sensor.exit_level_pa4);	
	    sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt\":%d,",sensor.exit_state);	
		sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt_level\":%d,",sensor.exit_level);			
		sprintf(Sensor->data+strlen(Sensor->data), "\"adc1\":%d,",sensor.adc1);
		sprintf(Sensor->data+strlen(Sensor->data), "\"distance\":%d",sensor.distance);	 			
	}
	else if(sys.mod==3)
	{			
		sprintf(Sensor->data+strlen(Sensor->data), "\"adc1\":%d,",sensor.adc1);
        sprintf(Sensor->data+strlen(Sensor->data), "\"digital_in\":%d,",sensor.exit_level_pa4);	
	    sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt\":%d,",sensor.exit_state);
		sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt_level\":%d,",sensor.exit_level);	
		sprintf(Sensor->data+strlen(Sensor->data), "\"adc2\":%d,",sensor.adc2);	
		if(bh1750flags==1)
			sprintf(Sensor->data+strlen(Sensor->data), "\"illuminance\":%d,",sensor.illuminance);	
		else
			sprintf(Sensor->data+strlen(Sensor->data), "\"temperature\":%.1f,\"humidity\":%.1f,",sensor.temSHT,sensor.humSHT);				
		sprintf(Sensor->data+strlen(Sensor->data), "\"adc3\":%d",sensor.adc3);				    		
	}
	else if(sys.mod==4)
	{		
		sprintf(Sensor->data+strlen(Sensor->data), "\"DS18B20_Temp\":%.1f,",(float)sensor.temDs18b20_1/10.0);	
		sprintf(Sensor->data+strlen(Sensor->data), "\"adc1\":%d,",sensor.adc1);
        sprintf(Sensor->data+strlen(Sensor->data), "\"digital_in\":%d,",sensor.exit_level_pa4);	
	    sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt\":%d,",sensor.exit_state);
		sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt_level\":%d,",sensor.exit_level);	
		sprintf(Sensor->data+strlen(Sensor->data), "\"DS18B20_Temp2\":%.1f,",(float)sensor.temDs18b20_2/10.0);	
		sprintf(Sensor->data+strlen(Sensor->data), "\"DS18B20_Temp3\":%.1f",(float)sensor.temDs18b20_3/10.0);	
	}	
	else if(sys.mod==5)
	{
		sprintf(Sensor->data+strlen(Sensor->data), "\"DS18B20_Temp\":%.1f,",(float)sensor.temDs18b20_1/10.0);	
		sprintf(Sensor->data+strlen(Sensor->data), "\"adc1\":%d,",sensor.adc1);
        sprintf(Sensor->data+strlen(Sensor->data), "\"digital_in\":%d,",sensor.exit_level_pa4);	
	    sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt\":%d,",sensor.exit_state);
		sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt_level\":%d,",sensor.exit_level);					
		sprintf(Sensor->data+strlen(Sensor->data), "\"weight\":%lld",sensor.Weight);					    		
	}	
	else if(sys.mod==6)
	{
		sprintf(Sensor->data+strlen(Sensor->data), "\"DS18B20_Temp\":%.1f,",(float)sensor.temDs18b20_1/10.0);			
		sprintf(Sensor->data+strlen(Sensor->data), "\"adc1\":%d,",sensor.adc1);	
        sprintf(Sensor->data+strlen(Sensor->data), "\"digital_in\":%d,",sensor.exit_level_pa4);						
		sprintf(Sensor->data+strlen(Sensor->data), "\"count\":%lld",sensor.exit_count);			
	}
	else if(sys.mod==7)
	{	
		if(sensor.count_mode==1)
		{
			sprintf(Sensor->data+strlen(Sensor->data), "\"count1\":%lld,",sensor.exit_count);	
			sprintf(Sensor->data+strlen(Sensor->data), "\"count2\":%lld,",sensor.exit_count_pa4);	
			sprintf(Sensor->data+strlen(Sensor->data), "\"count3\":%lld",sensor.exit_count_pa8);				
		}
		else
		{
			sprintf(Sensor->data+strlen(Sensor->data), "\"adc2\":%d,",sensor.adc2);	
			sprintf(Sensor->data+strlen(Sensor->data), "\"DS18B20_Temp\":%.1f,",(float)sensor.temDs18b20_1/10.0);
			sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt\":%d,",sensor.exit_state);
			sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt_level\":%d,",sensor.exit_level);
			sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt_pa4\":%d,",sensor.exit_state_pa4);
			sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt_level_pa4\":%d,",sensor.exit_level_pa4);
			sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt_pa8\":%d,",sensor.exit_state_pa8);
			sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt_level_pa8\":%d",sensor.exit_level_pa8);			
		}
	}
	else if(sys.mod==8)
	{		
		sprintf(Sensor->data+strlen(Sensor->data), "\"digital_in\":%d,",sensor.exit_level_pa4);			
		sprintf(Sensor->data+strlen(Sensor->data), "\"count\":%lld,",sensor.exit_count_pa8);
		sprintf(Sensor->data+strlen(Sensor->data), "\"temperature\":%.1f,\"humidity\":%.1f",sensor.temSHT,sensor.humSHT);		
	}
	else if(sys.mod==9)
	{
		sprintf(Sensor->data+strlen(Sensor->data), "\"DS18B20_Temp\":%.1f,",(float)sensor.temDs18b20_1/10.0);		
		sprintf(Sensor->data+strlen(Sensor->data), "\"adc1\":%d,",sensor.adc1);	
		sprintf(Sensor->data+strlen(Sensor->data), "\"digital_in\":%d,",sensor.exit_level_pa4);					
		sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt\":%d,",sensor.exit_state);
		sprintf(Sensor->data+strlen(Sensor->data), "\"interrupt_level\":%d,",sensor.exit_level);	
		sprintf(Sensor->data+strlen(Sensor->data), "\"temperature\":%.2f",sensor.temp_tmp117);			
	}	
	
	sprintf(Sensor->data+strlen(Sensor->data),",\"time\":\"%d-%d-%dT%02d:%02d:%02dZ\",\"latitude\":%f,\"longitude\":%f,\"gps_time\":\"%02u/%02u/%02u,%02u:%02u:%02u\"}\0",localtime.tm_year+1900,localtime.tm_mon,localtime.tm_mday,localtime.tm_hour,localtime.tm_min,localtime.tm_sec,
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