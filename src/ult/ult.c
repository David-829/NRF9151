#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>
#include "ult.h"
#include <hal/nrf_gpio.h>
#include "timer.h"
#include <zephyr/sys/time_units.h>
static const struct device *gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));
/* ---------------------------  ULT definition -------------------------------*/
#define ULT_TRIG_PIN              31
#define ULT_Echo_PIN              30

void GPIO_ULT_INPUT_Init(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

	gpio_pin_configure(gpio_dev,ULT_Echo_PIN, GPIO_INPUT | GPIO_PULL_UP);	
}

void GPIO_ULT_OUTPUT_Init(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

	gpio_pin_configure(gpio_dev,ULT_TRIG_PIN, GPIO_OUTPUT_LOW  |GPIO_PUSH_PULL);   
}

void GPIO_ULT_INPUT_DeInit(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

	gpio_pin_configure(gpio_dev,ULT_Echo_PIN, GPIO_DISCONNECTED);  		
}

void GPIO_ULT_OUTPUT_DeInit(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

	gpio_pin_configure(gpio_dev,ULT_TRIG_PIN, GPIO_DISCONNECTED);  		  
}

uint8_t check_ult_connect(void)
{
	uint8_t status=0;
		GPIO_ULT_INPUT_Init();
		GPIO_ULT_OUTPUT_Init();	
		k_sleep(K_MSEC(100));
		if(gpio_pin_get(gpio_dev,ULT_Echo_PIN)==0)
		{   
			printk("Use Sensor is ultrasonic distance measurement\r\n");
			k_sleep(K_MSEC(20));	
			status=1;
		}	
		GPIO_ULT_INPUT_DeInit();
		GPIO_ULT_OUTPUT_DeInit();	

		return status;
}

uint16_t ULT_test(void)
{
	uint16_t distance;
	uint8_t  ult_flags=0;
	
	if(gpio_pin_get(gpio_dev,ULT_Echo_PIN)==0)
	{
		 ult_flags=0;
	}
	else
	{
		 ult_flags=1;
	}
	
	if(ult_flags==0)
	{	
		distance=ult_test_temp();
	
		if((distance<240)||(distance>6000))
		{
				distance=0;
				return distance;
		}
		else
		{
				return distance;
		}
	}	
	else
	{
		distance=65535;
		return distance;
	}
}

uint16_t ult_test_temp(void)
{	
	uint16_t temp_1;
	uint16_t ultdata=0;
    int64_t start=0;
	int64_t elapsed = 0;
	int64_t ticks = 0;
	gpio_pin_configure(gpio_dev,ULT_TRIG_PIN, GPIO_OUTPUT_HIGH  |GPIO_PUSH_PULL);  
	k_busy_wait(20);	
	gpio_pin_configure(gpio_dev,ULT_TRIG_PIN, GPIO_OUTPUT_LOW  |GPIO_PUSH_PULL); 	
	start = k_uptime_get();		
	while(!gpio_pin_get(gpio_dev,ULT_Echo_PIN)) //wait the response signal  
	{
		if((elapsed = k_uptime_get() - start) >= 1000)
		{
			break;
		}			
	}      
	start = k_uptime_get();	
	ticks = k_ticks_to_us_floor64(k_uptime_ticks());	
	while(gpio_pin_get(gpio_dev,ULT_Echo_PIN))  //wait the response signal
	{
		if((elapsed = k_uptime_get() - start) >= 1000)
		{
			break;
		}					
	}		
	temp_1 = k_ticks_to_us_floor64(k_uptime_ticks()) - ticks;
	ultdata=((temp_1*0.0343)/2.0)*10.0; //(time(10us)*0.343/us)/2	
	return ultdata;
}
