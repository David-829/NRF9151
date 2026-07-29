#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/i2c.h>
#include "ndir.h"
#include <zephyr/logging/log.h>
#include "spa06/spa06.h"
#include <zephyr/drivers/gpio.h>
#include <hal/nrf_gpio.h>
#include <nrfx_wdt.h>
uint8_t compen[28];
uint8_t issss[4];
uint8_t flags_command[4];
uint8_t rxdata[4][100];
uint8_t response[1]={0x00};
bool receive_return_flag;
uint8_t receivr_return_issss;
uint8_t receive_returndatas[100];
extern uint8_t abc_Calibration;
static const struct device *gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));
static nrfx_wdt_t wdt = NRFX_WDT_INSTANCE(0);
static nrfx_wdt_channel_id wdt_channel_id;

void ndir_on(void)
{
   gpio_pin_configure(gpio_dev,CO2_TX_RX_CON_PIN, GPIO_OUTPUT_HIGH);
}

void ndir_off(void)
{
	gpio_pin_configure(gpio_dev,CO2_TX_RX_CON_PIN, GPIO_OUTPUT_LOW);	
}

void read_iic_id(void)
{
	uint8_t rxdata[11];
	uint8_t txdata[1]={0x01};
	
	NDIR_I2C_Read_Len(0x70,11,rxdata);

	NDIR_I2C_Wirte_Len(0xC3,1,txdata);
	k_sleep(K_MSEC(2500));
	NDIR_I2C_Read_Len(0x00,8,rxdata);
//	for(uint8_t u=0;u<11;u++)
//	{
//		MW_LOG(TS_OFF, VLEVEL_M,"%c",rxdata[u]);
//		k_sleep(K_MSEC(6));
//	}
//	MW_LOG(TS_OFF, VLEVEL_M,"\r\n");
}

void iic_Init_measurement_mode(void)
{
	uint8_t mode[1]={0x95};	
	uint8_t set_mode[1]={0x01};
	
	NDIR_I2C_Read_Len(mode[0],1,rxdata[3]);
	if(rxdata[3][0]!=0x01)
	{
		k_sleep(K_MSEC(50));	
		NDIR_I2C_Wirte_Len(mode[0],1,set_mode);
	}		
}

void iic_swtich_ABC_cal(void)
{
	uint8_t abc[1]={0xA5};
	uint8_t abc_period[1]={0x9A};
	uint8_t set_abc_on[1]={0xE0};
	uint8_t set_abc_off[1]={0xE2};
  uint8_t set_period_on[2]={0x00,0xB4};
  uint8_t set_period_off[2]={0x00,0x00};			
	
	NDIR_I2C_Read_Len(abc[0],1,rxdata[3]);
	k_sleep(K_MSEC(50));
	NDIR_I2C_Read_Len(abc_period[0],2,rxdata[2]);
	if(abc_Calibration==1)
	{
		if(rxdata[3][0]!=0xE0)
		{
			k_sleep(K_MSEC(50));
			NDIR_I2C_Wirte_Len(abc[0],1,set_abc_on);
		}
		if(((rxdata[2][0])<<8|rxdata[2][1])!=180)
		{
			k_sleep(K_MSEC(50));
			NDIR_I2C_Wirte_Len(abc_period[0],2,set_period_on);
		}	
	}
  else
	{
		if(rxdata[3][0]!=0xE2)
		{
			k_sleep(K_MSEC(50));
			NDIR_I2C_Wirte_Len(abc[0],1,set_abc_off);
		}
		if(((rxdata[2][0])<<8|rxdata[2][1])!=0)
		{
			k_sleep(K_MSEC(50));
			NDIR_I2C_Wirte_Len(abc_period[0],2,set_period_off);		
		}			
	}			
}

uint16_t iic_co2_sensor_send(float press_compen)
{
	uint16_t co2_value=0;
	uint8_t meas_command[29]={0x01};
	uint8_t no_meas_command[28];
	uint8_t addr_compen_mea[1]={0xC3};
	uint8_t addr_compen[1]={0xC4};
	uint8_t read_data[1]={0x00};	
	
	ndir_on();
	k_sleep(K_MSEC(50));
	nrfx_wdt_channel_feed(&wdt, wdt_channel_id);
	
  compen[24]= (int)(press_compen*10)>>8&0xff;
  compen[25]= (int)(press_compen*10)&0xff;
	for(uint8_t i=0;i<28;i++)
	{
		meas_command[1+i]=compen[i];
		no_meas_command[i]=compen[i];
	}
	
	if(abc_Calibration==1)
	{
    NDIR_I2C_Wirte_Len(addr_compen_mea[0],29,meas_command);		
	}
	else
	{
		NDIR_I2C_Wirte_Len(addr_compen[0],28,no_meas_command);			
	}
	
	k_sleep(K_MSEC(2600));
	NDIR_I2C_Read_Len(read_data[0],8,rxdata[2]);
	k_sleep(K_MSEC(50));
	NDIR_I2C_Read_Len(addr_compen[0],28,rxdata[0]);
	for(uint8_t k=0;k<28;k++)
	{
		compen[k]=rxdata[0][k];
	}
		
	ndir_off();
	
	co2_value=(rxdata[2][6]<<8) | rxdata[2][7];
	if(co2_value>10000)
	{
		co2_value=10000;
	}
	else if(co2_value<400)
	{
		co2_value=400;
	}
	
	return co2_value;
}

uint8_t iic_calibration_mode(uint8_t yy,uint16_t zz)
{
	uint8_t calstatus[8]= {0x81};
  uint8_t calstatus_value[8]= {0x00};	
  uint8_t calcommand[1]={0x82};
	uint8_t clearstatus[1]={0x00};
	uint8_t reset_vlule[2]= {0x7C,0x02};	
	uint8_t abccal_vlule[2]={0x7C,0x03};
	uint8_t target_init[1]={0x84};
	uint8_t target_init_value[2];
	uint8_t target_vlule[2]={0x7C,0x05};
	uint8_t back_vlule[2]=  {0x7C,0x06};
	uint8_t zero_vlule[2]=  {0x7C,0x07};
	uint8_t read_compen[1]={0xC4};
	uint8_t meas_command[29]={0x01};
	uint8_t init_meas[1]={0xC3};
	uint8_t init_meas_value[1]={0x01};
	uint8_t press_command[1]={0xDC};
	uint8_t press_vlule[2];
	
	NDIR_I2C_Wirte_Len(calstatus[0],1,calstatus_value);	
  if(yy==0)
	{
		k_sleep(K_MSEC(50));
		NDIR_I2C_Wirte_Len(calcommand[0],2,reset_vlule);	
	}	
	else if(yy==1)
	{
		if(abc_Calibration==1)
		{
			k_sleep(K_MSEC(50));
			NDIR_I2C_Wirte_Len(calcommand[0],2,abccal_vlule);	
		}			
	}	
	else if(yy==2)
	{
		k_sleep(K_MSEC(50));
		target_init_value[0]= zz>>8&0xff;
		target_init_value[1]= zz&0xff;		
		NDIR_I2C_Wirte_Len(target_init[0],2,target_init_value);		
		k_sleep(K_MSEC(50));
    NDIR_I2C_Wirte_Len(calcommand[0],2,target_vlule);		
	}
  else if(yy==3)
	{
		k_sleep(K_MSEC(50));
		NDIR_I2C_Wirte_Len(calcommand[0],2,back_vlule);	
	}	
	else if(yy==4)
	{
		k_sleep(K_MSEC(50));
    NDIR_I2C_Wirte_Len(calcommand[0],2,zero_vlule);			
	}
	
	float press_temp=0.0;
	TMP117_I2C_GPIO_MODE_Config();
	spl07_003_start_temperature();
	k_sleep(K_MSEC(70));
	spl07_003_get_raw_temp();
	spl07_003_start_pressure();
	k_sleep(K_MSEC(70));
	spl07_003_get_raw_pressure();
	spl07_003_get_temperature();
	press_temp=spl07_003_get_pressure();
	if(yy==1)
	{
		compen[24]= (int)(press_temp*10)>>8&0xff;
		compen[25]= (int)(press_temp*10)&0xff;
		for(uint8_t i=0;i<28;i++)
		{
			meas_command[1+i]=compen[i];
		}
		
		NDIR_I2C_Wirte_Len(init_meas[0],29,meas_command);			
	}
	else
	{
		press_vlule[0]= (int)(press_temp*10)>>8&0xff;
		press_vlule[1]= (int)(press_temp*10)&0xff;
		NDIR_I2C_Wirte_Len(press_command[0],2,press_vlule);
		k_sleep(K_MSEC(50));
    NDIR_I2C_Wirte_Len(init_meas[0],1,init_meas_value);		
	}
	
	k_sleep(K_MSEC(2600));
	NDIR_I2C_Read_Len(read_compen[0],28,rxdata[0]);
	for(uint8_t k=0;k<28;k++)
	{
		compen[k]=rxdata[0][k];
	}		
	
	k_sleep(K_MSEC(50));
	NDIR_I2C_Read_Len(calstatus[0],1,rxdata[3]);
	k_sleep(K_MSEC(50));	
	
	return rxdata[3][0];	
}

uint8_t NDIR_I2C_Read_Len(uint8_t reg,uint8_t len,uint8_t *buf)
{
	uint8_t kkk=0;
	TMP117_I2C_GPIO_MODE_Config();
	TMP117_I2C_Start();
  TMP117_I2C_SendByte((0x68<<1)|0); 
  TMP117_I2C_WaitAck();     
	TMP117_I2C_Stop();
	
	for(uint8_t j=0;j<3;j++)
	{
		kkk=TMP117_I2C_Read_Len(0x68,reg,len,buf);
		if(kkk==0)
			break;
		else
			k_sleep(K_MSEC(3));
	}
	return 0;
}

uint8_t NDIR_I2C_Wirte_Len(uint8_t reg,uint8_t len,const uint8_t *buf)
{
	uint8_t kkk=0;
	TMP117_I2C_GPIO_MODE_Config();
	TMP117_I2C_Start();
  TMP117_I2C_SendByte((0x68<<1)|0); 
  TMP117_I2C_WaitAck();     
	TMP117_I2C_Stop();

	for(uint8_t j=0;j<3;j++)
	{	
		kkk=TMP117_I2C_Write_Len(0x68,reg,len,buf);
		if(kkk==0)
			break;
		else
			k_sleep(K_MSEC(3));
	}
	return 0;
}
