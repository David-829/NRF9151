#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <hal/nrf_gpio.h>
#include "I2C_sensor.h"
#include "I2C_A/I2C_A.h"


extern bool bh1750flags;
extern bool iic_noack;

uint16_t bh1750_read(void)
{
	uint8_t rxdata[2];	
	uint16_t AD_code;
	uint16_t luminance;	
	
	I2C_GPIO_MODE_Config();
	
	k_sleep(K_MSEC(10));;
	I2C_Write_Byte(0x23,0x01); 
	I2C_Write_Byte(0x23,0x20);  
    k_sleep(K_MSEC(200));	
    I2C_Read_Len(0x23,0x00,2,rxdata);
	I2C_Write_Byte(0x23,0x07);	

	if(iic_noack==1)
	{
		luminance=0;	
	}
	else
	{
		AD_code=(rxdata[0]<<8)+rxdata[1];
		luminance=AD_code/1.2;
  }
	
	iic_noack=0;
	
	return luminance;
}

uint16_t I2C_read_data(void)
{	
	uint16_t illuminance=0;
	bh1750flags=1;		
	illuminance=bh1750_read();				
	printk("BH1750_lum:%d\r\n",illuminance);	
	k_sleep(K_MSEC(20));					

  return illuminance;
}

void LidarLite_init(void)
{
   uint8_t sigCountMax[1]={0x80};
   uint8_t acqConfigReg[1]={0x08};
   uint8_t refCountMax[1]={0x05};
   uint8_t thresholdBypass[1]={0x00};	
   waitbusy(1); 
	 I2C_Write_reg_Len(0x62,0x02,1,sigCountMax);
   waitbusy(1); 
	 I2C_Write_reg_Len(0x62,0x04,1,acqConfigReg);
   waitbusy(1);
   I2C_Write_reg_Len(0x62,0x12,1,refCountMax);	 
   waitbusy(1); 
	 I2C_Write_reg_Len(0x62,0x1c,1,thresholdBypass);	 
   waitbusy(1);	
}

uint16_t LidarLite(void)
{
	uint8_t dataByte[1]={0x04};
  uint8_t rxdata1[1];
	uint8_t rxdata2[1];
	uint16_t distance;
  waitbusy(1);
  I2C_Write_reg_Len(0x62,0x00,1,dataByte);
  if(waitbusy(2)<999)
	{		
		I2C_Read_reg_Len(0x62,0x0f,1,rxdata1);
		I2C_Read_reg_Len(0x62,0x10,1,rxdata2);
		distance=(rxdata1[0]<<8)+rxdata2[0];
		if(distance>4000)
		{
			distance=0;			
			return distance;			
		}
		else
		{
			return distance*10;	
		}			
	}
	else
	{
	 distance=65535;
	 return distance;			
	}	
}

uint16_t waitbusy(uint8_t mode)
{
  uint16_t busyCounter = 0;
	uint8_t busy[1]={0x01};
  while (busy[0])      
  {
   if((mode==1)&&(busyCounter > 99))
   {
		return busyCounter;			 
   }
	 
   if((mode==2)&&(busyCounter > 999))
   {
		return busyCounter;			 
   }	 
	 I2C_Read_reg_Len(0x62,0x01,1,busy);
	 busy[0] &=0x01;
	 busyCounter++;
  }
	return busyCounter;	
}
/******************* (C) COPYRIGHT 2011 STMicroelectronics *****END OF FILE****/
