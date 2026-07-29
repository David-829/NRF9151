#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "bme280.h"
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <hal/nrf_gpio.h>

bme280_calib_data calib;
bme280_data  data;       
bme280_uncomp_data uncomp;

static const struct device *gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));

#define BME280_SCLK_PIN		   20		
#define BME280_CS_PIN		     13
#define BME280_SDI_PIN		   12
#define BME280_SDO_PIN		   11

#define BME280_SCLK_H  gpio_pin_set(gpio_dev, BME280_SCLK_PIN, 1)		
#define BME280_SCLK_L  gpio_pin_set(gpio_dev, BME280_SCLK_PIN, 0)	
#define BME280_CS_H  gpio_pin_set(gpio_dev, BME280_CS_PIN, 1)		
#define BME280_CS_L  gpio_pin_set(gpio_dev, BME280_CS_PIN, 0)	
#define BME280_SDI_H  gpio_pin_set(gpio_dev, BME280_SDI_PIN, 1)		
#define BME280_SDI_L  gpio_pin_set(gpio_dev, BME280_SDI_PIN, 0)
#define BME280_SDO_READ()  gpio_pin_get(gpio_dev,BME280_SDO_PIN)	  
#define BME280_DRDY_READ()  gpio_pin_get(gpio_dev,BME280_SDO_PIN)


void BME280_GPIO_Init(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

  gpio_pin_configure(gpio_dev,BME280_CS_PIN, GPIO_OUTPUT_HIGH);
  gpio_pin_configure(gpio_dev,BME280_SCLK_PIN, GPIO_OUTPUT_HIGH);
  gpio_pin_configure(gpio_dev,BME280_SDI_PIN, GPIO_OUTPUT_HIGH);
  gpio_pin_configure(gpio_dev,BME280_SDO_PIN, GPIO_INPUT);
}

uint8_t BME280_Read(uint8_t addr)
{
  uint8_t read = 0;
	
  BME280_CS_L;k_sleep(K_USEC(50));
  for(uint8_t i = 0; i < 8; i++)
  {
    BME280_SCLK_L;
    if (addr & 0x80){BME280_SDI_H;}
    else {BME280_SDI_L;}
    k_sleep(K_USEC(50));
    BME280_SCLK_H;
    addr <<= 1;
    k_sleep(K_USEC(50));
  }
  
  k_sleep(K_USEC(50));
  for (uint8_t i = 0; i < 8; i++)
  {
    BME280_SCLK_L;
    read = read<<1;
    k_sleep(K_USEC(50));
    if(BME280_SDO_READ())
    {
      read++;
    }
    BME280_SCLK_H;
    k_sleep(K_USEC(50));
  }
  BME280_CS_H;
  return read;
}

void BME280_Write(uint8_t addr,uint8_t wdata)
{
  BME280_CS_L;k_sleep(K_USEC(50));
  for(uint8_t i = 0; i < 8; i++)
  {
    BME280_SCLK_L;
    if (addr & 0x80){BME280_SDI_H;}
    else {BME280_SDI_L;}
    k_sleep(K_USEC(50));
    BME280_SCLK_H;
    addr <<= 1;
    k_sleep(K_USEC(50));
  }
  
  for(uint8_t i = 0; i < 8; i++)
  {
    BME280_SCLK_L;
    if (wdata & 0x80){BME280_SDI_H;}
    else {BME280_SDI_L;}
    k_sleep(K_USEC(50));
    BME280_SCLK_H;
    wdata <<= 1;
    k_sleep(K_USEC(50));
  }
  BME280_CS_H;
}

void BME280_init(void)
{
	uint8_t chip_id = 0;
	BME280_GPIO_Init();
	for(uint8_t i=0;i<3;i++)
	{
		chip_id=BME280_Read(BME280_REGISTER_CHIPID);
		if(chip_id==0x60)
		{
			BME280_Write(BME280_REGISTER_SOFTRESET&0x7F,0xb6);
			k_sleep(K_MSEC(100));
			parse_temp_press_calib_data(&calib);
			parse_humidity_calib_data(&calib);
			BME280_Write(BME280_REGISTER_CONTROLHUMID&0x7F,0x01);
			BME280_Write(BME280_REGISTER_CONTROL&0x7F,(0x01<<5)|(0x01<<2));					
			break;
		}
	}
	SPI_Iodeinit();
}

void BME280_readdate(bme280_reading_data *bme280,uint8_t sw1,uint8_t sw2,uint8_t sw3)
{
	uint8_t aa=0,bb=0,cc=0;
	uint8_t mode=0;

	BME280_GPIO_Init();	
  mode=BME280_Read(BME280_REGISTER_CONTROL);
	mode= (mode&0xfc) | 0x01;
	BME280_Write(BME280_REGISTER_CONTROL&0x7F,mode);
	k_sleep(K_MSEC(200));
	
	if(sw1==1)
	{
		aa=BME280_Read(BME280_REGISTER_TEMPDATA);
		bb=BME280_Read(BME280_REGISTER_TEMPDATA+1);
		cc=BME280_Read(BME280_REGISTER_TEMPDATA+2);
		uncomp.temperature=(aa<<12)|(bb<<4)|(cc>>4&0x0F);	
		bme280->temperature=compensate_temperature(&uncomp,&calib);
	}

	if(sw2==1)
	{	
		aa=BME280_Read(BME280_REGISTER_HUMIDDATA);
		bb=BME280_Read(BME280_REGISTER_HUMIDDATA+1);
		uncomp.humidity=(aa<<8)| bb;	
		bme280->humidity=compensate_humidity(&uncomp,&calib);
	}
	
	if(sw3==1)
	{	
		aa=BME280_Read(BME280_REGISTER_PRESSUREDATA);
		bb=BME280_Read(BME280_REGISTER_PRESSUREDATA+1);
		cc=BME280_Read(BME280_REGISTER_PRESSUREDATA+2);
		uncomp.pressure=(aa<<12)|(bb<<4)|(cc>>4&0x0F);		
		bme280->pressure=compensate_pressure(&uncomp,&calib);
	}
	SPI_Iodeinit();
}

void parse_temp_press_calib_data(bme280_calib_data *calib_data)
{
  calib_data->dig_t1 = (BME280_Read(BME280_REGISTER_DIG_T1+1)<<8) | BME280_Read(BME280_REGISTER_DIG_T1);
  calib_data->dig_t2 = (BME280_Read(BME280_REGISTER_DIG_T2+1)<<8) | BME280_Read(BME280_REGISTER_DIG_T2);
  calib_data->dig_t3 = (BME280_Read(BME280_REGISTER_DIG_T3+1)<<8) | BME280_Read(BME280_REGISTER_DIG_T3);
  calib_data->dig_p1 = (BME280_Read(BME280_REGISTER_DIG_P1+1)<<8) | BME280_Read(BME280_REGISTER_DIG_P1);
  calib_data->dig_p2 = (BME280_Read(BME280_REGISTER_DIG_P2+1)<<8) | BME280_Read(BME280_REGISTER_DIG_P2);
  calib_data->dig_p3 = (BME280_Read(BME280_REGISTER_DIG_P3+1)<<8) | BME280_Read(BME280_REGISTER_DIG_P3);
  calib_data->dig_p4 = (BME280_Read(BME280_REGISTER_DIG_P4+1)<<8) | BME280_Read(BME280_REGISTER_DIG_P4);
  calib_data->dig_p5 = (BME280_Read(BME280_REGISTER_DIG_P5+1)<<8) | BME280_Read(BME280_REGISTER_DIG_P5);
  calib_data->dig_p6 = (BME280_Read(BME280_REGISTER_DIG_P6+1)<<8) | BME280_Read(BME280_REGISTER_DIG_P6);
  calib_data->dig_p7 = (BME280_Read(BME280_REGISTER_DIG_P7+1)<<8) | BME280_Read(BME280_REGISTER_DIG_P7);
  calib_data->dig_p8 = (BME280_Read(BME280_REGISTER_DIG_P8+1)<<8) | BME280_Read(BME280_REGISTER_DIG_P8);
  calib_data->dig_p9 = (BME280_Read(BME280_REGISTER_DIG_P9+1)<<8) | BME280_Read(BME280_REGISTER_DIG_P9);
  calib_data->dig_h1 =  BME280_Read(BME280_REGISTER_DIG_H1);
}

void parse_humidity_calib_data(bme280_calib_data *calib_data)
{
  calib_data->dig_h2 = (BME280_Read(BME280_REGISTER_DIG_H2+1)<<8) | BME280_Read(BME280_REGISTER_DIG_H2);
  calib_data->dig_h3 =  BME280_Read(BME280_REGISTER_DIG_H3);
  calib_data->dig_h4 = (BME280_Read(BME280_REGISTER_DIG_H4)<<4) | (BME280_Read(BME280_REGISTER_DIG_H5)&0x0f);
  calib_data->dig_h5 = (BME280_Read(BME280_REGISTER_DIG_H5+1)<<4) | (BME280_Read(BME280_REGISTER_DIG_H5)>>4&0x0f);
  calib_data->dig_h6 =  BME280_Read(BME280_REGISTER_DIG_H6);
}

float compensate_temperature(bme280_uncomp_data *uncomp_data,bme280_calib_data *calib_data)
{
	float tem=0.0;
  int32_t var1;
  int32_t var2;
  int32_t temperature;
  int32_t temperature_min = -4000;
  int32_t temperature_max = 8500;
	
  var1 = (int32_t)((uncomp_data->temperature / 8) - ((int32_t)calib_data->dig_t1 * 2));
  var1 = (var1 * ((int32_t)calib_data->dig_t2)) / 2048;
  var2 = (int32_t)((uncomp_data->temperature / 16) - ((int32_t)calib_data->dig_t1));
  var2 = (((var2 * var2) / 4096) * ((int32_t)calib_data->dig_t3)) / 16384;
  calib_data->t_fine = var1 + var2;
  temperature = (calib_data->t_fine * 5 + 128) / 256;

  if (temperature < temperature_min)
  {
    temperature = temperature_min;
  }
  else if (temperature > temperature_max)
  {
    temperature = temperature_max;
  }
		
	tem=temperature/100.0;
		
 // printk("temp:%.2f\r\n",tem);
  return tem;
}

float compensate_pressure(bme280_uncomp_data *uncomp_data,bme280_calib_data *calib_data)
{
	float pre=0.0;
  int32_t var1;
  int32_t var2;
  int32_t var3;
  int32_t var4;
  uint32_t var5;
  uint32_t pressure;
  uint32_t pressure_min = 30000;
  uint32_t pressure_max = 110000;

  var1 = (((int32_t)calib_data->t_fine) / 2) - (int32_t)64000;
  var2 = (((var1 / 4) * (var1 / 4)) / 2048) * ((int32_t)calib_data->dig_p6);
  var2 = var2 + ((var1 * ((int32_t)calib_data->dig_p5)) * 2);
  var2 = (var2 / 4) + (((int32_t)calib_data->dig_p4) * 65536);
  var3 = (calib_data->dig_p3 * (((var1 / 4) * (var1 / 4)) / 8192)) / 8;
  var4 = (((int32_t)calib_data->dig_p2) * var1) / 2;
  var1 = (var3 + var4) / 262144;
  var1 = (((32768 + var1)) * ((int32_t)calib_data->dig_p1)) / 32768;

  /* Avoid exception caused by division by zero */
  if (var1)
  {
    var5 = (uint32_t)((uint32_t)1048576) - uncomp_data->pressure;
    pressure = ((uint32_t)(var5 - (uint32_t)(var2 / 4096))) * 3125;

    if (pressure < 0x80000000)
    {
      pressure = (pressure << 1) / ((uint32_t)var1);
    }
    else
    {
      pressure = (pressure / (uint32_t)var1) * 2;
    }

     var1 = (((int32_t)calib_data->dig_p9) * ((int32_t)(((pressure / 8) * (pressure / 8)) / 8192))) / 4096;
     var2 = (((int32_t)(pressure / 4)) * ((int32_t)calib_data->dig_p8)) / 8192;
     pressure = (uint32_t)((int32_t)pressure + ((var1 + var2 + calib_data->dig_p7) / 16));

     if (pressure < pressure_min)
     {
        pressure = pressure_min;
     }
     else if (pressure > pressure_max)
     {
        pressure = pressure_max;
     }
   }
   else
   {
     pressure = pressure_min;
   }
    
	 pre=pressure/100.0;
		
   //printk("pressure:%.2f\r\n",pre);
   return pre;
}

float compensate_humidity(bme280_uncomp_data *uncomp_data,bme280_calib_data *calib_data)
{
	float hum=0.0;
  int32_t var1;
  int32_t var2;
  int32_t var3;
  int32_t var4;
  int32_t var5;
  uint32_t humidity;
  uint32_t humidity_max = 102400;

  var1 = calib_data->t_fine - ((int32_t)76800);
  var2 = (int32_t)(uncomp_data->humidity * 16384);
  var3 = (int32_t)(((int32_t)calib_data->dig_h4) * 1048576);
  var4 = ((int32_t)calib_data->dig_h5) * var1;
  var5 = (((var2 - var3) - var4) + (int32_t)16384) / 32768;
  var2 = (var1 * ((int32_t)calib_data->dig_h6)) / 1024;
  var3 = (var1 * ((int32_t)calib_data->dig_h3)) / 2048;
  var4 = ((var2 * (var3 + (int32_t)32768)) / 1024) + (int32_t)2097152;
  var2 = ((var4 * ((int32_t)calib_data->dig_h2)) + 8192) / 16384;
  var3 = var5 * var2;
  var4 = ((var3 / 32768) * (var3 / 32768)) / 128;
  var5 = var3 - ((var4 * ((int32_t)calib_data->dig_h1)) / 16);
  var5 = (var5 < 0 ? 0 : var5);
  var5 = (var5 > 419430400 ? 419430400 : var5);
  humidity = (uint32_t)(var5 / 4096);

  if (humidity > humidity_max)
  {
    humidity = humidity_max;
  }

	hum= humidity/1024.0;
		
//	printk("hum:%.2f\r\n",hum);
  return hum;
}

void SPI_Iodeinit(void)
{
  gpio_pin_configure(gpio_dev,BME280_CS_PIN, GPIO_DISCONNECTED);
  gpio_pin_configure(gpio_dev,BME280_SCLK_PIN, GPIO_DISCONNECTED);
  gpio_pin_configure(gpio_dev,BME280_SDI_PIN, GPIO_DISCONNECTED);
  gpio_pin_configure(gpio_dev,BME280_SDO_PIN, GPIO_DISCONNECTED);
  gpio_pin_configure(gpio_dev,BME280_CS_PIN, GPIO_DISCONNECTED);
}

