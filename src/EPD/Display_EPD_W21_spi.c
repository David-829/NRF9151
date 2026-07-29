#include "Display_EPD_W21_spi.h"
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>
//E-paper GPIO initialization


void EPD_GPIO_Init(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

  gpio_pin_configure(gpio_dev,14, GPIO_OUTPUT_LOW);
  gpio_pin_set(gpio_dev, 14, 0);  
  k_sleep(K_MSEC(100));

  gpio_pin_configure(gpio_dev,EPD_W21_SCLK_PIN, GPIO_OUTPUT_LOW);
  gpio_pin_configure(gpio_dev,EPD_W21_SDI_PIN, GPIO_OUTPUT_LOW);  
  gpio_pin_configure(gpio_dev,EPD_W21_SDO_PIN, GPIO_OUTPUT_LOW);  
  gpio_pin_configure(gpio_dev,EPD_W21_CS_PIN, GPIO_OUTPUT_LOW);  
  gpio_pin_configure(gpio_dev,EPD_W21_RESET_PIN, GPIO_OUTPUT_LOW);  
  gpio_pin_configure(gpio_dev,EPD_W21_BUSY_PIN, GPIO_INPUT);
	
  gpio_pin_set(gpio_dev, EPD_W21_CS_PIN, 0);
  gpio_pin_set(gpio_dev, EPD_W21_SCLK_PIN, 0);
  gpio_pin_set(gpio_dev, EPD_W21_SDI_PIN, 0);
  gpio_pin_set(gpio_dev, EPD_W21_SDO_PIN, 0);
  gpio_pin_set(gpio_dev, EPD_W21_RESET_PIN, 0);
}

void EPD_GPIO_DeInit(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

  gpio_pin_configure(gpio_dev,14, GPIO_OUTPUT_LOW);
  gpio_pin_set(gpio_dev, 14, 1);  
  k_sleep(K_MSEC(100));
	
  gpio_pin_configure(gpio_dev,EPD_W21_SCLK_PIN, GPIO_INPUT);
  gpio_pin_configure(gpio_dev,EPD_W21_SDI_PIN, GPIO_INPUT);  
  gpio_pin_configure(gpio_dev,EPD_W21_SDO_PIN, GPIO_INPUT);  
  gpio_pin_configure(gpio_dev,EPD_W21_CS_PIN, GPIO_INPUT);  
  gpio_pin_configure(gpio_dev,EPD_W21_RESET_PIN, GPIO_INPUT);  
  gpio_pin_configure(gpio_dev,EPD_W21_BUSY_PIN, GPIO_INPUT);
}


//SPI write byte
void SPI_Write(unsigned char value)
{				   			 
	unsigned char i;
  EPD_W21_CLK_0;  
	for(i=0;i<8;i++)
	{ 
		if(value&0x80)
		  EPD_W21_MOSI_1 ;
		else
		  EPD_W21_MOSI_0 ;
		EPD_W21_CLK_1;  
	  EPD_W21_CLK_0;  
		value=value<<1;
  }
}

//SPI write command
void EPD_W21_WriteCMD(unsigned char command)
{
	EPD_W21_CS_0;
	EPD_W21_DC_0;  // D/C#   0:command  1:data
	SPI_Write(command);
	EPD_W21_CS_1;
}
//SPI write data
void EPD_W21_WriteDATA(unsigned char datas)
{
	EPD_W21_CS_0;
	EPD_W21_DC_1;  // D/C#   0:command  1:data
	SPI_Write(datas);
	EPD_W21_CS_1;
}






