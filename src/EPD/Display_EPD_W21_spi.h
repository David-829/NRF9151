#ifndef _DISPLAY_EPD_W21_SPI_
#define _DISPLAY_EPD_W21_SPI_
#include <zephyr/drivers/gpio.h>
#include <hal/nrf_gpio.h>
#include <zephyr/drivers/gpio.h>
#include <hal/nrf_gpio.h>
static const struct device *gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));

#define EPD_W21_SCLK_PIN	   13
#define EPD_W21_SDI_PIN		   11
#define EPD_W21_SDO_PIN		   12
#define EPD_W21_CS_PIN		   20
#define EPD_W21_RESET_PIN	   2
#define EPD_W21_BUSY_PIN	   3


#define EPD_W21_MOSI_0	gpio_pin_set(gpio_dev, EPD_W21_SDI_PIN, 0)
#define EPD_W21_MOSI_1	gpio_pin_set(gpio_dev, EPD_W21_SDI_PIN, 1)

#define EPD_W21_CLK_0	  gpio_pin_set(gpio_dev, EPD_W21_SCLK_PIN, 0)
#define EPD_W21_CLK_1	  gpio_pin_set(gpio_dev, EPD_W21_SCLK_PIN, 1)

#define EPD_W21_CS_0	  gpio_pin_set(gpio_dev, EPD_W21_CS_PIN, 0)
#define EPD_W21_CS_1	  gpio_pin_set(gpio_dev, EPD_W21_CS_PIN, 1)

#define EPD_W21_DC_0	  gpio_pin_set(gpio_dev, EPD_W21_SDO_PIN, 0)
#define EPD_W21_DC_1	  gpio_pin_set(gpio_dev, EPD_W21_SDO_PIN, 1)

#define EPD_W21_RST_0  	 gpio_pin_set(gpio_dev, EPD_W21_RESET_PIN, 0)
#define EPD_W21_RST_1	 gpio_pin_set(gpio_dev, EPD_W21_RESET_PIN, 1)

#define isEPD_W21_BUSY gpio_pin_get(gpio_dev,EPD_W21_BUSY_PIN)// for solomen solutions


void SPI_Write(unsigned char value);
void EPD_W21_WriteDATA(unsigned char datas);
void EPD_W21_WriteCMD(unsigned char command);
void EPD_GPIO_Init(void);
void EPD_GPIO_DeInit(void);
#endif  //#ifndef _MCU_SPI_H_


