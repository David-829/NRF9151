#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <hal/nrf_gpio.h>
#include "weight.h"
#include "timer.h"

static const struct device *gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));
/* ---------------------------  WEIGHT HW definition -------------------------------*/
#define WEIGHT_SCK_PIN       			 31 
#define WEIGHT_DOUT_PIN     			 30  
#define HX711_SCK_0          			 gpio_pin_set(gpio_dev, WEIGHT_SCK_PIN, 0)
#define HX711_SCK_1          			 gpio_pin_set(gpio_dev, WEIGHT_SCK_PIN, 1)

uint32_t HX711_Buffer=0;
uint32_t Weight_Maopi=0;
float GapValue=400.0;

void WEIGHT_SCK_Init(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

  gpio_pin_configure(gpio_dev,WEIGHT_SCK_PIN, GPIO_OUTPUT_LOW  |GPIO_PUSH_PULL);   
	HX711_SCK_0; 
}

void WEIGHT_DOUT_Init(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

  gpio_pin_configure(gpio_dev,WEIGHT_DOUT_PIN, GPIO_INPUT  |GPIO_PULL_DOWN);     		
}

void WEIGHT_SCK_DeInit(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

  gpio_pin_configure(gpio_dev,WEIGHT_SCK_PIN, GPIO_DISCONNECTED );	  
}

void WEIGHT_DOUT_DeInit(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

  gpio_pin_configure(gpio_dev,WEIGHT_DOUT_PIN, GPIO_DISCONNECTED );	  		
}

uint32_t HX711_Read(void)	
{
	uint32_t count; 
	uint8_t i;   
  int64_t start=0;
	int64_t elapsed = 0; 
	HX711_SCK_0;  
  count=0; 
	
	start = k_uptime_get();	
  while(gpio_pin_get(gpio_dev,WEIGHT_DOUT_PIN)!=0)
	{
			if((elapsed = k_uptime_get() - start) >= 2000)
			{
				break;
			}				
	}
  for(i=0;i<24;i++)
	{ 
	  	HX711_SCK_1; 	
	  	count=count<<1; 
			HX711_SCK_0; 
	  	if(gpio_pin_get(gpio_dev,WEIGHT_DOUT_PIN)==1)
			count++;	
	} 
 	HX711_SCK_1; 
  count=count^0x800000;
	HX711_SCK_0; 
	return(count);
}

void Get_Maopi(void)
{
	Weight_Maopi = HX711_Read();	
} 

int32_t Get_Weight(void)
{
	int32_t Weight_Shiwu=0;
	
	HX711_Buffer = HX711_Read();
	if(HX711_Buffer != Weight_Maopi)			
	{
		Weight_Shiwu = HX711_Buffer;
		Weight_Shiwu = Weight_Shiwu - Weight_Maopi;				
	
		Weight_Shiwu = (int32_t)((float)Weight_Shiwu/GapValue); 	
	}
	else
	{
		Weight_Shiwu =0;
	}

	return Weight_Shiwu;
}
