#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "DS18B20.h"
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <hal/nrf_gpio.h>
#include <zephyr/dt-bindings/gpio/nordic-nrf-gpio.h>
static const struct device *gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));

#define DOUT_PIN           3
#define DOUT_READ()        gpio_pin_get(gpio_dev,DOUT_PIN)  
#define DOUT_0             gpio_pin_set(gpio_dev, DOUT_PIN, 0)
#define DOUT_1             gpio_pin_set(gpio_dev, DOUT_PIN, 1) 	 


#define DOUT2_PIN           29
#define DOUT2_READ()        gpio_pin_get(gpio_dev,DOUT2_PIN)
#define DOUT2_0             gpio_pin_set(gpio_dev,DOUT2_PIN,0)
#define DOUT2_1             gpio_pin_set(gpio_dev,DOUT2_PIN,1)

#define DOUT3_PIN           28
#define DOUT3_READ()        gpio_pin_get(gpio_dev,DOUT3_PIN)
#define DOUT3_0             gpio_pin_set(gpio_dev,DOUT3_PIN,0)
#define DOUT3_1             gpio_pin_set(gpio_dev,DOUT3_PIN,1)

void DS18B20_delay(uint16_t time)
{
    k_busy_wait(time);
}

uint8_t DS18B20_Init(uint8_t num)
{ 
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

  DS18B20_Mode_Out_PP(num);
  
  if(num)
   DOUT_1;
  else if(num==2)
   DOUT2_1;  
  else if(num==3)
   DOUT3_1;

  DS18B20_delay(10);      
  DS18B20_Rst(num);

  return DS18B20_Presence(num);
}

void DS18B20_Mode_IPU(uint8_t num)
{
	if(num==1)
	{
     gpio_pin_configure(gpio_dev,DOUT_PIN, GPIO_INPUT | GPIO_PULL_UP);
	}
    else if(num==2)
	{
     gpio_pin_configure(gpio_dev,DOUT2_PIN, GPIO_INPUT | GPIO_PULL_UP);
	}
	else if(num==3)
	{
     gpio_pin_configure(gpio_dev,DOUT3_PIN, GPIO_INPUT | GPIO_PULL_UP);		
	}	
}

void DS18B20_Mode_Out_PP(uint8_t num)
{ 
	if(num==1)
	{	
      gpio_pin_configure(gpio_dev,DOUT_PIN, GPIO_OUTPUT_HIGH |GPIO_OPEN_DRAIN| NRF_GPIO_DRIVE_H0);   
    }
	else if(num==2)
	{	
      gpio_pin_configure(gpio_dev,DOUT2_PIN, GPIO_OUTPUT_HIGH |GPIO_OPEN_DRAIN| NRF_GPIO_DRIVE_H0); 
    }
	else if(num==3)
	{	
      gpio_pin_configure(gpio_dev,DOUT3_PIN, GPIO_OUTPUT_HIGH |GPIO_OPEN_DRAIN| NRF_GPIO_DRIVE_H0); 
    }	

}

void DS18B20_IoDeInit(uint8_t num)
{
	if(num==1)
	{
      gpio_pin_configure(gpio_dev,DOUT_PIN, GPIO_DISCONNECTED); 
	}
	else if(num==2)
	{
      gpio_pin_configure(gpio_dev,DOUT2_PIN, GPIO_DISCONNECTED); 
	}
	else if(num==3)
	{
      gpio_pin_configure(gpio_dev,DOUT3_PIN, GPIO_DISCONNECTED); 		
	}	
}

void DS18B20_Rst(uint8_t num)
{
	if(num==1)
	{
		DS18B20_Mode_Out_PP(1);
		
		DOUT_0;

		DS18B20_delay(550);
		
		DOUT_1;
					
		DS18B20_delay(18);
	}
	else if(num==2)
	{
		DS18B20_Mode_Out_PP(2);
			
		DOUT2_0;
	
		DS18B20_delay(550);
			
		DOUT2_1;
				
		DS18B20_delay(18);
	}
	else if(num==3)
	{
		DS18B20_Mode_Out_PP(3);
			
		DOUT3_0;
	
		DS18B20_delay(550);
			
		DOUT3_1;
				
		DS18B20_delay(18);
	}	
}

uint8_t DS18B20_Presence(uint8_t num)
{
  uint8_t pulse_time = 0;
	
  if(num==1)
	{        
		DS18B20_Mode_IPU(1);
		DS18B20_delay(5);
		while( DOUT_READ() && pulse_time<65 )
		{
						pulse_time++;
						DS18B20_delay(1);
		}        

		if( pulse_time >=65 )
						return 1;
		else
						pulse_time = 0;
		
		pulse_time = 0;
		while( (!DOUT_READ()) && pulse_time<245 )
		{
						pulse_time++;
						DS18B20_delay(1);
		}        

		if( pulse_time >=245 )
						return 1;
		else
		{
				DS18B20_delay(50);	
						return 0;
		}
	}
  else if(num==2)
	{        
		DS18B20_Mode_IPU(2);
		DS18B20_delay(5);
		while( DOUT2_READ() && pulse_time<65 )
		{
						pulse_time++;
						DS18B20_delay(1);
		}        

		if( pulse_time >=65 )
						return 1;
		else
						pulse_time = 0;
		
		pulse_time = 0;
		while( (!DOUT2_READ()) && pulse_time<245 )
		{
						pulse_time++;
						DS18B20_delay(1);
		}        

		if( pulse_time >=245 )
						return 1;
		else
		{
				DS18B20_delay(50);	
						return 0;
		}
	 }
   else if(num==3)
	 {        
		DS18B20_Mode_IPU(3);
		DS18B20_delay(5);
		while( DOUT3_READ() && pulse_time<65 )
		{
						pulse_time++;
						DS18B20_delay(1);
		}        

		if( pulse_time >=65 )
						return 1;
		else
						pulse_time = 0;
		
		pulse_time = 0;
		while( (!DOUT3_READ()) && pulse_time<245 )
		{
						pulse_time++;
						DS18B20_delay(1);
		}        

		if( pulse_time >=245 )
						return 1;
		else
		{
				DS18B20_delay(50);	
						return 0;
		}
	 }
				
	 return 0;	
}

uint8_t DS18B20_ReadBit(uint8_t num)
{
	uint8_t dat=0;
				 
	 if(num==1)
	 {               
		DS18B20_Mode_Out_PP(1);

		DOUT_0;
		DS18B20_delay(3);
		//DOUT_1;
		DS18B20_Mode_IPU(1);
		//Delay_us(2);
		DS18B20_delay(4);
		if( DOUT_READ()==1)
						dat = 1;
		else
						dat = 0;
		

		DS18B20_delay(55);

		DS18B20_Mode_Out_PP(1);
		DOUT_1;
		DS18B20_delay(2);	
		return dat;
	  }    
	  else if(num==2)
	 {               
		DS18B20_Mode_Out_PP(2);

		DOUT2_0;
		DS18B20_delay(3);
		//DOUT_1;
		DS18B20_Mode_IPU(2);
		//Delay_us(2);
		DS18B20_delay(4);
		if( DOUT2_READ()==1)
						dat = 1;
		else
						dat = 0;
		

		DS18B20_delay(55);

		DS18B20_Mode_Out_PP(2);
		DOUT2_1;
		DS18B20_delay(2);	
		return dat;
	 }  
	  else if(num==3)
	 {               
		DS18B20_Mode_Out_PP(3);

		DOUT3_0;
		DS18B20_delay(3);
		//DOUT_1;
		DS18B20_Mode_IPU(3);
		//Delay_us(2);
		DS18B20_delay(4);
		if( DOUT3_READ()==1)
						dat = 1;
		else
						dat = 0;
		

		DS18B20_delay(55);

		DS18B20_Mode_Out_PP(3);
		DOUT3_1;
		DS18B20_delay(2);	
		return dat;
	 }  	
}

uint8_t DS18B20_Read2Bit(uint8_t num)
{
	 uint8_t dat=0,i=0;
			
	 for(i=0;i<2;i++)
	 {
			dat=dat<<1;
			
			DS18B20_Mode_Out_PP(num);

			DOUT_0;
			DS18B20_delay(10);
			//DOUT_1;
			DS18B20_Mode_IPU(num);
			//Delay_us(2);
			
			if( DOUT_READ()==1)
							dat |= 0x01;
			
			DS18B20_delay(45);
	 }
	 
	 return dat;
}

uint8_t DS18B20_ReadByte(uint8_t num)
{
    uint8_t i = 0;
    uint8_t dat = 0;
    for (i = 0; i < 8; i++) {
        // DS18B20 是 低位先出
        if (DS18B20_ReadBit(num)) {
            dat |= 0x01 << i;
        }
    }
    return dat;
}

void DS18B20_WriteByte(uint8_t dat,uint8_t num)
{
	uint8_t i, testb=0;	
	 
	 if(num==1)
	 {
		DS18B20_Mode_Out_PP(1);

		for( i=0; i<8; i++ )
		{
						testb = dat&0x01;
						dat = dat>>1;                
					
						if (testb)
						{                        
										DOUT_0;
										/* 1us < ???? < 15us */
										DS18B20_delay(6);
										
										DOUT_1;
										DS18B20_delay(65);
						}                
						else
						{                        
										DOUT_0;
										/* 60us < Tx 0 < 120us */
										DS18B20_delay(62);
										
										DOUT_1;                
										/* 1us < Trec(????) < ???*/
										DS18B20_delay(12);
						}
		}
		DS18B20_delay(5); 
	  }
	  else if(num==2)
	 {
		DS18B20_Mode_Out_PP(2);

		for( i=0; i<8; i++ )
		{
						testb = dat&0x01;
						dat = dat>>1;                
					
						if (testb)
						{                        
										DOUT2_0;
										/* 1us < ???? < 15us */
										DS18B20_delay(6);
										
										DOUT2_1;
										DS18B20_delay(65);
						}                
						else
						{                        
										DOUT2_0;
										/* 60us < Tx 0 < 120us */
										DS18B20_delay(62);
										
										DOUT2_1;                
										/* 1us < Trec(????) < ???*/
										DS18B20_delay(12);
						}
		}
		DS18B20_delay(5); 
	  }
	  else if(num==3)
	  {
		DS18B20_Mode_Out_PP(3);

		for( i=0; i<8; i++ )
		{
						testb = dat&0x01;
						dat = dat>>1;                
					
						if (testb)
						{                        
										DOUT3_0;
										/* 1us < ???? < 15us */
										DS18B20_delay(6);
										
										DOUT3_1;
										DS18B20_delay(65);
						}                
						else
						{                        
										DOUT3_0;
										/* 60us < Tx 0 < 120us */
										DS18B20_delay(62);
										
										DOUT3_1;                
										/* 1us < Trec(????) < ???*/
										DS18B20_delay(12);
						}
		}
		DS18B20_delay(5); 
	  }	 
}

void DS18B20_SkipRom( uint8_t num )
{
	DS18B20_Rst(num);
	DS18B20_delay(10); 	
	DS18B20_Init(num);                
	DS18B20_WriteByte(0XCC,num);       
}

uint8_t DS18B20_check_connect(uint8_t num)
{
	uint8_t status_check=0x00;                              
	DS18B20_SkipRom(num);
	DS18B20_WriteByte(0XB4,num);	
	k_sleep(K_MSEC(100));
	status_check=DS18B20_ReadByte(num);
  DS18B20_IoDeInit(num);
	return status_check;
}

float DS18B20_GetTemp_SkipRom ( uint8_t num )
{
	 bool read_status=0;	
	 uint8_t k=0,j=0,flag_ftem=0;
   uint8_t rxdata[9];
	 uint8_t tpmsb, tplsb;
	 short s_tem;
	 float f_tem;

	 do
	 {
		 read_status=0;
		 if(DS18B20_Init(num)==0)
		 {	 
			DS18B20_delay(50); 	
		    DS18B20_SkipRom(num);
			DS18B20_WriteByte(0X44,num);		
			k_sleep(K_MSEC(800));
            DS18B20_SkipRom(num); 
			DS18B20_WriteByte(0XBE,num);                              
					
			  for(uint8_t i=0;i<9;i++)
			  {
					rxdata[i]=DS18B20_ReadByte(num);
				}
				
				if(crcCalc(rxdata,8)==rxdata[8])
				{
					//printk("crcCalc\n\r");	
					tplsb = rxdata[0];                 
					tpmsb = rxdata[1];         
					
					s_tem = tpmsb<<8;
					s_tem = s_tem | tplsb;
					
					if( s_tem < 0 )  
					{					
						f_tem = (~s_tem+1) * -0.0625;        
					}	
					else
					{
						f_tem = s_tem * 0.0625;
					}
				
					if(f_tem==85.0)
					{
						flag_ftem++;
						if(flag_ftem==2)
						{
							k=6;
							break;
						}
						read_status=1;
					}
					else
					{
						k=6;
						break;
					}					
				}
				else
				{
					//printk("crcCalc fail\n\r");
					read_status=1;
					k_sleep(K_MSEC(50));
				}
			}
			else
			{
				k++;
				read_status=1;				
			}	
			j++;	
		}while((j<6)&&(k<6));
		
		DS18B20_IoDeInit(num);
		
		if(read_status==1)
		{
			f_tem=3276.7;	
		}
		else
		{
			if(f_tem<-55 || f_tem>125)
			{
				f_tem=3276.7;
			}		
		}		
	printk("f_tem=%f\n\r",f_tem);
  return f_tem;			
}

uint8_t crcCalc(uint8_t *src, uint8_t size)
{
    uint8_t crc = 0;
    int i;

    while (size--) {
        crc ^= *src++;
        for (i = 8; i > 0; i--) {
            if (crc & 1)
                crc = (crc >> 1) ^ 0x8C;
            else
                crc >>= 1;
        }
    }
    return crc;
}