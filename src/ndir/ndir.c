#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/i2c.h>
#include "ndir.h"
#include <zephyr/logging/log.h>
#include "bme280/bme280.h"
#include <zephyr/drivers/gpio.h>
#include <hal/nrf_gpio.h>
#include <zephyr/drivers/uart.h>
#include <hal/nrf_uarte.h>
#include <zephyr/pm/device.h>
uint8_t compen[28];
uint8_t issss[4];
uint8_t flags_command[4];
uint8_t rxdata[4][100];
uint8_t response[1]={0x00};
bool receive_return_flag;
uint8_t receivr_return_issss;
uint8_t receive_returndatas[100];
extern uint8_t abc_Calibration;
static uint8_t rx_buf[256];
#define UART_DEVICE_NODE DT_CHOSEN(zephyr_shell_uart)
static const struct device *const uart_dev = DEVICE_DT_GET(UART_DEVICE_NODE);
static const struct device *gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));
struct rx_event_t {
	uint8_t *buf;
	size_t len;
};

int uart_setting(void)
{	
	if (!device_is_ready(uart_dev)) {
		printk("UART device not found!");
		return 0;
	}

	if (!device_is_ready(gpio_dev)) {
		printk("GPIO controller not ready");
		return -ENODEV;
	}	

	int ret = uart_callback_set(uart_dev, uart1_cb, NULL);
	if (ret < 0) {
		if (ret == -ENOTSUP) {
			printk("Interrupt-driven UART API support not enabled\n");
		} else if (ret == -ENOSYS) {
			printk("UART device does not support interrupt-driven API\n");
		} else {
			printk("Error setting UART callback: %d\n", ret);
		}
	}
	uart_rx_enable(uart_dev, rx_buf, sizeof(rx_buf), 2000);	
	return 0;
}

void uart_IoInit(uint8_t status)
{
	if(status==1)
	{
		//nrf_uarte_txrx_pins_set(NRF_UARTE1, 29, 28);
		uart1_resume();
	}
	else
	{
        //nrf_uarte_txrx_pins_disconnect(NRF_UARTE1);  
		uart1_suspend();
	}		
}

void ndir_on(void)
{
   gpio_pin_configure(gpio_dev,CO2_TX_RX_CON_PIN, GPIO_OUTPUT_HIGH);
}

void ndir_off(void)
{
	gpio_pin_configure(gpio_dev,CO2_TX_RX_CON_PIN, GPIO_OUTPUT_LOW);	
}

void uart1_resume(void)
{
    int err;

    err = pm_device_action_run(uart_dev, PM_DEVICE_ACTION_RESUME);
    if (err) {
        printk("UART1 resume failed: %d\n", err);
        return;
    }

/*     err = uart_rx_enable(uart_dev, rx_buf, sizeof(rx_buf), 2000);
    if (err) {
        printk("UART1 rx_enable failed: %d\n", err);
    } */
}

void uart1_suspend(void)
{
    int err;

    uart_rx_disable(uart_dev);
    err = pm_device_action_run(uart_dev, PM_DEVICE_ACTION_SUSPEND);
    if (err) {
        printk("UART1 suspend failed: %d\n", err);
    }
}

void uart1_cb(const struct device *dev,struct uart_event *evt, void *user_data)
{
	struct rx_buf_t *buf;
	struct rx_event_t rx_event;

    ARG_UNUSED(dev);
    ARG_UNUSED(user_data);

    switch (evt->type) {
    case UART_TX_DONE:
        break;

    case UART_RX_RDY: {
        rx_event.buf = &evt->data.rx.buf[evt->data.rx.offset];
		rx_event.len = evt->data.rx.len;
/*         printk("RX %d bytes\n", rx_event.len);
        for (size_t i = 0; i < rx_event.len; i++) {
            printk("%02X ", rx_event.buf[i]);
        }
        printk("\n");	 */	
        receivr_return_issss=rx_event.len;
		if(receivr_return_issss>0 && receivr_return_issss<100)
	    {
		   if(receive_return_flag==1)
	      {
			memset(receive_returndatas, 0, sizeof(receive_returndatas));
			memcpy(receive_returndatas,rx_event.buf,rx_event.len);
	      }
	    }   
	     for(int l=0;l<4;l++)
	   {
 	     if(flags_command[l]==1)
	     {
		   memset(rxdata[l], 0, sizeof(rxdata[l]));
		   memcpy(rxdata[l],rx_event.buf,rx_event.len);	
		   break;				
	     }
	   }		
        break;
    }

    case UART_RX_DISABLED:
        uart_rx_enable(dev, rx_buf, sizeof(rx_buf), 2000);
        break;

    default:
        break;
    }	   	
}

void CRC16(uint8_t *ptr,uint16_t len,uint8_t crcdata[])
{
    uint8_t i;
    uint16_t crc = 0xFFFF;
    if (len == 0) {
        len = 1;
    }
    while (len--) {
        crc ^= *ptr;
        for (i = 0; i<8; i++)
        {
            if (crc & 1) {
                crc >>= 1;
                crc ^= 0xA001;
            } else {
                crc >>= 1;
            }
        }
        ptr++;
    }
		
		crcdata[0]= crc & 0xff;		
    crcdata[1]=(crc>>8) & 0xff;
}

uint8_t check_returndata(void)
{
	uint8_t crcdata[2]={0x00,0x00};
   
	if((receivr_return_issss!=0)&&(receivr_return_issss<=100))
	{
		CRC16(receive_returndatas,receivr_return_issss-2,crcdata);
		if((receive_returndatas[receivr_return_issss-2]==crcdata[0])&&(receive_returndatas[receivr_return_issss-1]==crcdata[1]))
		{
			return 1;
		}
		else
		{
			return 0;
		}
	}
	else 
	{		
		return 0;
	}
}

void send_command(uint8_t num,uint8_t commanddata[],uint8_t commandlen,uint8_t crc)
{
	uint8_t result=0;

	for(int i=0;i<100;i++)
	{
		rxdata[num][i]=0x00;
	}
		
	for(int i=0;i<3;i++)
  {
		result=send_command_temp(num,commanddata,commandlen,crc);
		if(result!=0)
		{
		  break;
		}	
		k_sleep(K_MSEC(300));
	}
}

uint8_t send_command_temp(uint8_t num,uint8_t commanddata[],uint8_t commandlen,uint8_t crc)
{
	uint8_t data_status;

    issss[num]=0;		
	send_uart_data(commanddata, commandlen);	
	
	flags_command[num]=1;
	receivr_return_issss=0;
	receive_return_flag=1;	
    k_sleep(K_MSEC(300));	

	flags_command[num]=0;
	receive_return_flag=0;	

	if(crc==1)
	{
		data_status=check_returndata();
	}
	else
	{
		data_status=3;
	}
	return data_status;	
}

void Init_measurement_mode(void)
{
	uint8_t get_mode[8]={0x68,0x03,0x00,0x0A,0x00,0x01,0xAD,0x31};	
	uint8_t set_mode[11]={0x68,0x10,0x00,0x0A,0x00,0x01,0x02,0x00,0x01,0xA5,0x68};
	
	send_command(3,get_mode,8,1);
	if(!((rxdata[3][0]==0x68)&&(rxdata[3][1]==0x03)&&(rxdata[3][2]==0x02)&&(rxdata[3][3]==0x00)&&(rxdata[3][4]==0x01)&&(rxdata[3][5]==0x25)&&(rxdata[3][6]==0x8d)))
	{
		k_sleep(K_MSEC(50));	
		send_command(3,set_mode,11,1);
	}		
}

void swtich_ABC_cal(void)
{
	uint8_t get_abc[8]={0x68,0x03,0x00,0x12,0x00,0x01,0x2D,0x36};
	uint8_t get_abc_period[8]={0x68,0x03,0x00,0x0D,0x00,0x01,0x1C,0xF0};
	uint8_t set_abc_on[8]={0x68,0x06,0x00,0x12,0x00,0xE0,0x21,0x7E};
	uint8_t set_abc_off[8]={0x68,0x06,0x00,0x12,0x00,0xE2,0xA0,0xBF};
  uint8_t set_period_on[8]={0x68,0x06,0x00,0x0D,0x00,0xB4,0x11,0x47};
  uint8_t set_period_off[8]={0x68,0x06,0x00,0x0D,0x00,0x00,0x11,0x30};			
	
	send_command(3,get_abc,8,1);
	k_sleep(K_MSEC(50));
	send_command(2,get_abc_period,8,1);
	if(abc_Calibration==1)
	{
		if(rxdata[3][4]!=0xE0)
		{
			k_sleep(K_MSEC(50));
			send_command(3,set_abc_on,8,1);
		}
		if(((rxdata[2][3])<<8|rxdata[2][4])!=180)
		{
			k_sleep(K_MSEC(50));
			send_command(3,set_period_on,8,1);
		}	
	}
  else
	{
		if(rxdata[3][4]!=0xE2)
		{
			k_sleep(K_MSEC(50));
			send_command(3,set_abc_off,8,1);
		}
		if(((rxdata[2][3])<<8|rxdata[2][4])!=0)
		{
			k_sleep(K_MSEC(50));
			send_command(3,set_period_off,8,1);			
		}			
	}			
}

void send_uart_data(uint8_t *txdata,uint8_t txdatalen)
{		
    int ret;

    if (!device_is_ready(uart_dev)) {
        return -ENODEV;
    }

	uart_tx(uart_dev, txdata,txdatalen,SYS_FOREVER_US);
}

uint16_t co2_sensor_send(uint16_t press_compen)
{
	uint16_t co2_value=0;
	uint8_t crcdata_mea[2];
	uint8_t meas_command[39]={0x68,0x10,0x00,0x21,0x00,0x0F,0x1E,0x00,0x01};
	uint8_t read_compen[8]={0x68,0x03,0x00,0x22,0x00,0x0E,0x6D,0x3D};
	uint8_t read_data[8]={0x68,0x04,0x00,0x00,0x00,0x04,0xF8,0xF0};	
	
	uart_IoInit(1);

    gpio_pin_configure(gpio_dev,CO2_TX_RX_CON_PIN, GPIO_OUTPUT_HIGH);
	k_sleep(K_MSEC(50));
	
    compen[24]=((press_compen*10)>>8)&0xff;
    compen[25]= (press_compen*10)&0xff;
	for(uint8_t i=0;i<28;i++)
	{
		meas_command[9+i]=compen[i];
	}
	
	if(abc_Calibration==1)
	{
		CRC16(meas_command,37,crcdata_mea);
		meas_command[37]=crcdata_mea[0];
		meas_command[38]=crcdata_mea[1];
        send_command(1,meas_command,39,1);		
	}
	else
	{
		meas_command[5]=0x0E;
		meas_command[6]=0x1C;
		CRC16(meas_command,35,crcdata_mea);
		meas_command[35]=crcdata_mea[0];
		meas_command[36]=crcdata_mea[1];
		send_command(1,meas_command,37,1);		
	}
	
	k_sleep(K_MSEC(2600));
	send_command(2,read_data,8,1);
	k_sleep(K_MSEC(50));
	send_command(0,read_compen,8,1);
	for(uint8_t k=0;k<28;k++)
	{
		compen[k]=rxdata[0][3+k];
	}
	gpio_pin_configure(gpio_dev,CO2_TX_RX_CON_PIN, GPIO_OUTPUT_LOW);	
	uart_IoInit(0);
	//printk("co2:%d,%d,%d,%d\r\n",rxdata[2][9],rxdata[2][10],rxdata[0][0],rxdata[2][1]);
	co2_value=(rxdata[2][9]<<8) | rxdata[2][10];
	if(co2_value>10000)
	{
		co2_value=10000;
	}
	else if(co2_value<400)
	{
		co2_value=400;
	}
	//printk("co2:%d\r\n",co2_value);
	return co2_value;
}

uint8_t calibration_mode(uint8_t yy,uint16_t zz)
{
	uint8_t readstatus[8]= {0x68,0x03,0x00,0x00,0x00,0x01,0x8D,0x33};	
  uint8_t clearstatus[8]={0x68,0x06,0x00,0x00,0x00,0x00,0x80,0xF3};		
	uint8_t reset[11]= {0x68,0x10,0x00,0x01,0x00,0x01,0x02,0x7C,0x02,0xC4,0xD2};	
	uint8_t abccal[11]={0x68,0x10,0x00,0x01,0x00,0x01,0x02,0x7C,0x03,0x05,0x12};
	uint8_t crcdata_targ[2];
	uint8_t target_init[11]={0x68,0x10,0x00,0x02,0x00,0x01,0x02};	
	uint8_t target[11]={0x68,0x10,0x00,0x01,0x00,0x01,0x02,0x7C,0x05,0x85,0x10};
	uint8_t back[11]=  {0x68,0x10,0x00,0x01,0x00,0x01,0x02,0x7C,0x06,0xC5,0x11};
	uint8_t zero[11]=  {0x68,0x10,0x00,0x01,0x00,0x01,0x02,0x7C,0x07,0x04,0xD1};
	uint8_t read_compen[8]={0x68,0x03,0x00,0x22,0x00,0x0E,0x6D,0x3D};
	uint8_t crcdata_mea[2];
	uint8_t meas_command[39]={0x68,0x10,0x00,0x21,0x00,0x0F,0x1E,0x00,0x01};
	uint8_t init_meas[11]={0x68,0x10,0x00,0x21,0x00,0x01,0x02,0x00,0x01,0xA3,0x73};
	uint8_t press_command[11]={0x68,0x10,0x00,0x2E,0x00,0x01,0x02};
	
	send_command(3,clearstatus,8,1);
  if(yy==0)
	{
		k_sleep(K_MSEC(50));
		send_command(3,reset,11,1);
	}	
	else if(yy==1)
	{
		if(abc_Calibration==1)
		{
			k_sleep(K_MSEC(50));
			send_command(3,abccal,11,1);
		}			
	}	
	else if(yy==2)
	{
		k_sleep(K_MSEC(50));
		target_init[7]= zz>>8&0xff;
		target_init[8]= zz&0xff;
		CRC16(target_init,9,crcdata_targ);
		target_init[9]=crcdata_targ[0];
		target_init[10]=crcdata_targ[1];		
		send_command(3,target_init,11,1);		
		k_sleep(K_MSEC(50));
		send_command(3,target,11,1);		
	}
  else if(yy==3)
	{
		k_sleep(K_MSEC(50));
		send_command(3,back,11,1);
	}	
	else if(yy==4)
	{
		k_sleep(K_MSEC(50));
		send_command(3,zero,11,1);			
	}

	bme280_reading_data data;
	BME280_readdate(&data,1,1,1);	
	if(yy==1)
	{
		compen[24]=(((uint16_t)data.pressure*10)>>8)&0xff;
		compen[25]= ((uint16_t)data.pressure*10)&0xff;
		for(uint8_t i=0;i<28;i++)
		{
			meas_command[9+i]=compen[i];
		}
		
		CRC16(meas_command,37,crcdata_mea);
		meas_command[37]=crcdata_mea[0];
		meas_command[38]=crcdata_mea[1];
		send_command(1,meas_command,39,1);		
	}
	else
	{
		press_command[7]=(((uint16_t)data.pressure*10)>>8)&0xff;
		press_command[8]= ((uint16_t)data.pressure*10)&0xff;	
    CRC16(press_command,9,crcdata_mea);
		press_command[9]=crcdata_mea[0];
		press_command[10]=crcdata_mea[1];
		send_command(1,press_command,11,1);			
		k_sleep(K_MSEC(50));
		send_command(3,init_meas,11,1);	
	}
	
	k_sleep(K_MSEC(2600));
	send_command(0,read_compen,8,1);
	for(uint8_t k=0;k<28;k++)
	{
		compen[k]=rxdata[0][3+k];
	}		
	
	k_sleep(K_MSEC(50));
	send_command(3,readstatus,8,1);
	k_sleep(K_MSEC(50));	
	
	return rxdata[3][4];	
}
