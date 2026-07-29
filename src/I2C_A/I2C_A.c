#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>
#include "I2C_A.h"
#include <zephyr/drivers/gpio.h>
#include <hal/nrf_gpio.h>

bool iic_noack=0;

static const struct device *gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));

#define I2C_SCL_PIN		 31		
#define I2C_SDA_PIN		 30

#define I2C_SCL_1  gpio_pin_set(gpio_dev, I2C_SCL_PIN, 1)			
#define I2C_SCL_0  gpio_pin_set(gpio_dev, I2C_SCL_PIN, 0)	
	
#define I2C_SDA_1  gpio_pin_set(gpio_dev, I2C_SDA_PIN, 1)		
#define I2C_SDA_0  gpio_pin_set(gpio_dev, I2C_SDA_PIN, 0)		
	
#define I2C_SDA_READ()  gpio_pin_get(gpio_dev,I2C_SDA_PIN)	

#define SDA_LOW()  gpio_pin_configure(gpio_dev,I2C_SDA_PIN, GPIO_OUTPUT_LOW  |GPIO_PUSH_PULL) // set SDA to low
#define SDA_OPEN() {gpio_pin_configure(gpio_dev,I2C_SDA_PIN, GPIO_OUTPUT_HIGH  |GPIO_PUSH_PULL);DelayMicroSeconds(5);gpio_pin_configure(gpio_dev,I2C_SDA_PIN, GPIO_OUTPUT_HIGH  |GPIO_OPEN_DRAIN ); } // set SDA to open-drain
#define SDA_READ   gpio_pin_get(gpio_dev,I2C_SDA_PIN)	     // read SDA

#define SCL_LOW()  gpio_pin_configure(gpio_dev,I2C_SCL_PIN, GPIO_OUTPUT_LOW  |GPIO_PUSH_PULL)  // set SCL to low
#define SCL_OPEN() {gpio_pin_configure(gpio_dev,I2C_SCL_PIN, GPIO_OUTPUT_HIGH  |GPIO_PUSH_PULL);DelayMicroSeconds(5);gpio_pin_configure(gpio_dev,I2C_SCL_PIN, GPIO_OUTPUT_HIGH  |GPIO_OPEN_DRAIN ); } // set SCL to open-drain
#define SCL_READ   gpio_pin_get(gpio_dev,I2C_SCL_PIN)	    // read SCL

void I2C_GPIO_MODE_Config(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

  gpio_pin_configure(gpio_dev,I2C_SCL_PIN, GPIO_OPEN_DRAIN | GPIO_OUTPUT_HIGH );	
  gpio_pin_configure(gpio_dev,I2C_SDA_PIN, GPIO_OPEN_DRAIN | GPIO_OUTPUT_HIGH );	  
}

void I2C_GPIO_MODE_ANALOG(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}
  gpio_pin_configure(gpio_dev,I2C_SCL_PIN, GPIO_DISCONNECTED );	
  gpio_pin_configure(gpio_dev,I2C_SDA_PIN, GPIO_DISCONNECTED );	
}

uint8_t I2C_Write_Byte(uint8_t addr,uint8_t data)
{
    I2C_Start();
    I2C_SendByte((addr<<1)|0); 
    if(I2C_WaitAck())          
    {
        I2C_Stop();
		iic_noack=1;		
        return 1;
    }

    I2C_SendByte(data);        
    if(I2C_WaitAck())         
    {
        I2C_Stop();
		iic_noack=1;		
        return 1;
    }
    I2C_Stop();
    return 0;
}

uint8_t I2C_Read_Byte(uint8_t addr)
{
    uint8_t res;

	  I2C_Start();                
    I2C_SendByte((addr<<1)|1); 
    I2C_WaitAck();             
    res=I2C_ReadByte(0);		
    I2C_Stop();                 
    return res;  
}

uint8_t I2C_Write_Len(uint8_t addr,uint8_t reg,uint8_t len,uint8_t *buf)
{
    uint8_t i;
    I2C_Start();
     I2C_SendByte((addr<<1)|0); 
    if(I2C_WaitAck())          
    {
        I2C_Stop();
        return 1;
    }
//     I2C_SendByte(reg);        
//    I2C_WaitAck();             
    for(i=0;i<len;i++)
    {
         I2C_SendByte(buf[i]); 
        if(I2C_WaitAck())      
        {
            I2C_Stop();
            return 1;
        }
    }
    I2C_Stop();
    return 0;
} 

uint8_t I2C_Write_reg_Len(uint8_t addr,uint8_t reg,uint8_t len,uint8_t *buf)
{
    uint8_t i;
    I2C_Start();
     I2C_SendByte((addr<<1)|0); 
    if(I2C_WaitAck())          
    {
        I2C_Stop();
        return 1;
    }
     I2C_SendByte(reg);        
    I2C_WaitAck();             
    for(i=0;i<len;i++)
    {
         I2C_SendByte(buf[i]); 
        if(I2C_WaitAck())      
        {
            I2C_Stop();
            return 1;
        }
    }
    I2C_Stop();
    return 0;
} 

uint8_t I2C_Read_Len(uint8_t addr,uint8_t reg,uint8_t len,uint8_t *buf)
{ 
//    I2C_Start();
//     I2C_SendByte((addr<<1)|0); 
//    if(I2C_WaitAck())          
//    {
//        I2C_Stop();
//        return 1;
//    }
//     I2C_SendByte(reg);         
//    I2C_WaitAck();            
	  I2C_Start();                
     I2C_SendByte((addr<<1)|1); 
        if(I2C_WaitAck())      
        {
            I2C_Stop();
            return 1;
        }             
    while(len)
    {
        if(len==1)*buf=I2C_ReadByte(0);
		else *buf=I2C_ReadByte(1);		
		len--;
		buf++;  
    }
    I2C_Stop();                 
    return 0;      
}

uint8_t I2C_Read_reg_Len(uint8_t addr,uint8_t reg,uint8_t len,uint8_t *buf)
{ 
    I2C_Start();
     I2C_SendByte((addr<<1)|0); 
    if(I2C_WaitAck())          
    {
        I2C_Stop();
        return 1;
    }
     I2C_SendByte(reg);         
    I2C_WaitAck();            
	  I2C_Start();                
     I2C_SendByte((addr<<1)|1); 
        if(I2C_WaitAck())      
        {
            I2C_Stop();
            return 1;
        }             
    while(len)
    {
        if(len==1)*buf=I2C_ReadByte(0);
		else *buf=I2C_ReadByte(1);		
		len--;
		buf++;  
    }
    I2C_Stop();                 
    return 0;      
}

void SDA_IN(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

  gpio_pin_configure(gpio_dev,I2C_SDA_PIN, GPIO_INPUT);
}

void SDA_OUT(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

  gpio_pin_configure(gpio_dev,I2C_SDA_PIN, GPIO_OPEN_DRAIN | GPIO_OUTPUT_HIGH);	
}

void I2C_Delay(void)
{
  volatile int i = 2;
    while (i)

    i--;
}

void I2C_Start(void)
{
	SDA_OUT();	
	I2C_SDA_1;
	I2C_SCL_1;
	I2C_Delay();
	I2C_SDA_0;
	I2C_Delay();
	I2C_SCL_0;
	I2C_Delay();
}	
void I2C_Stop(void)
{
	SDA_OUT();
	I2C_SCL_0;
	I2C_SDA_0;
	I2C_Delay();
	I2C_SCL_1;
	I2C_SDA_1;
	I2C_Delay();
}

uint8_t I2C_WaitAck(void)
{
	uint8_t ucErrTime=0;
  SDA_IN();
	I2C_SDA_1;	
	I2C_Delay();
	I2C_SCL_1;	
	I2C_Delay();
	while (I2C_SDA_READ())	
	{
			ucErrTime++;
		if(ucErrTime>250)
		{
			I2C_Stop();
			return 1;
		}
	}

	I2C_SCL_0;
	I2C_Delay();
	return 0;
}

void I2C_SendByte(uint8_t Byte)
{
	uint8_t i;
	SDA_OUT();
	I2C_SCL_0;
	for (i = 0; i < 8; i++)
	{		
		if (Byte & 0x80)
		{
			I2C_SDA_1;
		}
		else
		{
			I2C_SDA_0;
		}
		I2C_Delay();
		I2C_SCL_1;
		I2C_Delay();
    I2C_Delay();		
		I2C_SCL_0;
//		I2C_SDA_1; 
		Byte <<= 1;	
		I2C_Delay();
	}
}

uint8_t I2C_ReadByte(unsigned char ack)
{
	uint8_t i;
	uint8_t value;
  SDA_IN();
	value = 0;
	for (i = 0; i < 8; i++)
	{
		value <<= 1;
		I2C_SCL_0;
		I2C_Delay();
		I2C_Delay();
		I2C_SCL_1;
		
		if (I2C_SDA_READ())
		{
			value++;
		}
		I2C_Delay();
	}
	
	if (!ack)
	{
			I2C_NAck();
	}
	else
	{
			I2C_Ack(); 
	}
		
	return value;
}		

void I2C_Ack(void)
{
	I2C_SCL_0;
	SDA_OUT();
	I2C_SDA_0;
	I2C_Delay();
	I2C_SCL_1;
	I2C_Delay();
	I2C_SCL_0;
}

void I2C_NAck(void)
{
	I2C_SCL_0;
	SDA_OUT();
	I2C_SDA_1;
	I2C_Delay();
	I2C_SCL_1;
	I2C_Delay();
	I2C_SCL_0;	
}

//-- Static function prototypes -----------------------------------------------
static etError I2c_WaitWhileClockStreching(uint8_t timeout);

void SDA_INPUT(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

	gpio_pin_configure(gpio_dev,I2C_SDA_PIN, GPIO_INPUT);	
}

void SDA_OUTPUT(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

	gpio_pin_configure(gpio_dev,I2C_SDA_PIN, GPIO_OUTPUT_HIGH  |GPIO_PUSH_PULL);	
}
	
void SCL_INPUT(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}
	gpio_pin_configure(gpio_dev,I2C_SCL_PIN, GPIO_INPUT);
}

void SCL_OUTPUT(void)
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

	gpio_pin_configure(gpio_dev,I2C_SCL_PIN, GPIO_OUTPUT_HIGH  |GPIO_PUSH_PULL);
}

void DelayMicroSeconds(uint16_t delay)
{
  volatile int i = delay;
    while (i)

    i--;
}

//-----------------------------------------------------------------------------
void I2c_hal_Init(void)                      /* -- adapt the init for your uC -- */
{
	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}

  gpio_pin_configure(gpio_dev,I2C_SCL_PIN, GPIO_OPEN_DRAIN | GPIO_OUTPUT_HIGH );	
  gpio_pin_configure(gpio_dev,I2C_SDA_PIN, GPIO_OPEN_DRAIN | GPIO_OUTPUT_HIGH );	  	
}

//-----------------------------------------------------------------------------
void I2c_hal_StartCondition(void)
{
  SDA_OPEN();
  DelayMicroSeconds(1);
  SCL_OPEN();
  DelayMicroSeconds(1);
  SDA_LOW();
  DelayMicroSeconds(10);  // hold time start condition (t_HD;STA)
  SCL_LOW();
  DelayMicroSeconds(10);
}

//-----------------------------------------------------------------------------
void I2c_hal_StopCondition(void)
{
  SCL_LOW();
  DelayMicroSeconds(1);
  SDA_LOW();
  DelayMicroSeconds(1);
  SCL_OPEN();
  DelayMicroSeconds(10);  // set-up time stop condition (t_SU;STO)
  SDA_OPEN();
  DelayMicroSeconds(10);
}

//-----------------------------------------------------------------------------
etError I2c_hal_WriteByte(uint8_t txByte)
{
  etError error = NO_ERROR;
  uint8_t     mask;
  for(mask = 0x80; mask > 0; mask >>= 1)// shift bit for masking (8 times)
  {
    if((mask & txByte) == 0) SDA_LOW(); // masking txByte, write bit to SDA-Line
    else                     SDA_OPEN();
    DelayMicroSeconds(2);               // data set-up time (t_SU;DAT)
    SCL_OPEN();                         // generate clock pulse on SCL
    DelayMicroSeconds(13);               // SCL high time (t_HIGH)
    SCL_LOW();
    DelayMicroSeconds(2);               // data hold time(t_HD;DAT)
  }
  SDA_OPEN();                           // release SDA-line
  SCL_OPEN();                           // clk #9 for ack
  DelayMicroSeconds(2);                 // data set-up time (t_SU;DAT)
	SDA_INPUT();
  if(SDA_READ) error = ACK_ERROR;       // check ack from i2c slave
  SCL_LOW();
  DelayMicroSeconds(20);                // wait to see byte package on scope
  return error;                         // return error code
}

//-----------------------------------------------------------------------------
etError I2c_hal_ReadByte(uint8_t *rxByte, etI2cAck ack, uint8_t timeout)
{
  etError error = NO_ERROR;
  uint8_t mask;
  *rxByte = 0x00;
  SDA_OPEN();                            // release SDA-line
  for(mask = 0x80; mask > 0; mask >>= 1) // shift bit for masking (8 times)
  { 
    SCL_OPEN();                          // start clock on SCL-line
    DelayMicroSeconds(2);                // clock set-up time (t_SU;CLK)
    error = I2c_WaitWhileClockStreching(timeout);// wait while clock streching
    DelayMicroSeconds(3);                // SCL high time (t_HIGH)
		SDA_INPUT();
    if(SDA_READ) *rxByte |= mask;        // read bit
    SCL_LOW();
    DelayMicroSeconds(12);                // data hold time(t_HD;DAT)
  }
  if(ack == ACK) SDA_LOW();              // send acknowledge if necessary
  else           SDA_OPEN();
  DelayMicroSeconds(2);                  // data set-up time (t_SU;DAT)
  SCL_OPEN();                            // clk #9 for ack
  DelayMicroSeconds(13);                  // SCL high time (t_HIGH)
  SCL_LOW();
  SDA_OPEN();                            // release SDA-line
  DelayMicroSeconds(20);                 // wait to see byte package on scope
  
  return error;                          // return with no error
}

//-----------------------------------------------------------------------------
etError I2c_hal_GeneralCallReset(void)
{
  etError error;
  
  I2c_hal_StartCondition();
                        error = I2c_hal_WriteByte(0x00);
  if(error == NO_ERROR) error = I2c_hal_WriteByte(0x06);
  
  return error;
}

//-----------------------------------------------------------------------------
static etError I2c_WaitWhileClockStreching(uint8_t timeout)
{
  etError error = NO_ERROR;
  
	SCL_INPUT();
  while(SCL_READ == 0)
  {
    if(timeout-- == 0) return TIMEOUT_ERROR;
    DelayMicroSeconds(1000);
  }
  
  return error;
}
