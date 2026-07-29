#include "flash_eraseprogram.h"
#include <zephyr/kernel.h>
#include <zephyr/drivers/flash.h>
#include <zephyr/storage/flash_map.h>
#include <stdio.h>
#include "timer.h"

#define USER_PARTITION	storage_partition
#define USER_PARTITION_OFFSET	FIXED_PARTITION_OFFSET(USER_PARTITION)
#define USER_PARTITION_DEVICE	FIXED_PARTITION_DEVICE(USER_PARTITION)
const struct device *flash_dev = USER_PARTITION_DEVICE;
extern char record_log[512];
__IO uint32_t data_on_add =0;
__IO uint32_t data32 = 0;
extern uint16_t ppm_group[25];
extern uint8_t ppm_lens;
char printf_buff[120]={"\0"};	

void init_flash_devices(void)
{
	if (!device_is_ready(flash_dev)) {
		printk("Internal storage device not ready\n");
		return 0;
	}
}

void  FLASH_program(uint32_t offset, uint8_t * data, uint16_t len)
{
	__disable_irq();	
	if(flash_write(flash_dev,offset,data,len)!= 0)
	{
		printk("Write failed!\r\n");
	}
	__enable_irq();
}

void  FLASH_erase_devices(uint32_t offset, uint32_t size)
{
	__disable_irq();	
	if(flash_erase(flash_dev,offset,size)!= 0)
	{
		printk("Erase failed!\r\n");
	}
	__enable_irq();
}

void  FLASH_erase_all_sensor_data_storage(uint32_t page_address)
{
  for(uint32_t addr=FLASH_SENSOR_DATA_START_ADDR;addr<FLASH_SENSOR_DATA_END_ADDR;)
	{
		__disable_irq();
		if(flash_erase(flash_dev,addr,FLASH_PAGE_SIZE)!= 0)
		{
			printk("erase all sensor data storage error\r\n");
		}
		__enable_irq();
		k_sleep(K_MSEC(100));
		addr=addr+0x1000;
	}
}


uint32_t find_addr_first_after_systemreset(uint32_t addr)
{
	uint32_t current_address,address_record=0;
	uint32_t data_comp;
	current_address=addr;
	
	if(current_address<FLASH_SENSOR_DATA_END_ADDR)
	{	
		data_on_add=(*((uint8_t *) (current_address)))<<24|(*((uint8_t *) (current_address+1)))<<16|(*((uint8_t *) (current_address+2)))<<8|(*((uint8_t *) (current_address+3)));
		
		while(data_on_add!=0xFFFFFFFF)
		{
			current_address = current_address+16;
			if(current_address>=FLASH_SENSOR_DATA_END_ADDR)
			{
				current_address=FLASH_SENSOR_DATA_START_ADDR;
				data_comp=data_on_add=(*((uint8_t *) (current_address)))<<24|(*((uint8_t *) (current_address+1)))<<16|(*((uint8_t *) (current_address+2)))<<8|(*((uint8_t *) (current_address+3)));

				while(current_address<FLASH_SENSOR_DATA_END_ADDR)
				{
					data_on_add=(*((uint8_t *) (current_address)))<<24|(*((uint8_t *) (current_address+1)))<<16|(*((uint8_t *) (current_address+2)))<<8|(*((uint8_t *) (current_address+3)));
					if(data_on_add>=data_comp)
					{
							address_record=current_address;
							data_comp=data_on_add;
					}
					current_address = current_address+16;	
				}
				current_address=((address_record-FLASH_BASE)/4096);
				current_address=current_address*4096+FLASH_BASE;
				current_address+=4096;//next page
				break;
			}
			data_on_add=(*((uint8_t *) (current_address)))<<24|(*((uint8_t *) (current_address+1)))<<16|(*((uint8_t *) (current_address+2)))<<8|(*((uint8_t *) (current_address+3)));
		}
  }
	
	if(current_address>=FLASH_SENSOR_DATA_END_ADDR)
	{
		__disable_irq();
		flash_erase(flash_dev,FLASH_SENSOR_DATA_START_ADDR,FLASH_PAGE_SIZE);
		__enable_irq();		
		k_sleep(K_MSEC(5));
		current_address=FLASH_SENSOR_DATA_START_ADDR;
	}
	
//	printk("find address= %0X\r\n",(unsigned int)current_address);
	return current_address;
}

uint32_t find_addr(uint32_t addr)
{
	uint32_t current_address;
	current_address=addr;
	
	data_on_add=(*((uint8_t *) (current_address)))<<24|(*((uint8_t *) (current_address+1)))<<16|(*((uint8_t *) (current_address+2)))<<8|(*((uint8_t *) (current_address+3)));
	
	if(current_address<FLASH_SENSOR_DATA_END_ADDR)
	{
		if(data_on_add!=0xFFFFFFFF)
		{				
			current_address=((current_address-FLASH_BASE)/4096);
			current_address=current_address*4096+FLASH_BASE;
      __disable_irq();			
		flash_erase(flash_dev,current_address,FLASH_PAGE_SIZE);	
      __enable_irq();			
			k_sleep(K_MSEC(5));
		}
  }
	
	if(current_address>=FLASH_SENSOR_DATA_END_ADDR)
	{
		__disable_irq();
		flash_erase(flash_dev,FLASH_SENSOR_DATA_START_ADDR,FLASH_PAGE_SIZE);
		__enable_irq();		
		k_sleep(K_MSEC(5));
		current_address=FLASH_SENSOR_DATA_START_ADDR;
	}
//	printk("find address= %0X\r\n",(unsigned int)current_address);
	return current_address;
}

uint32_t store_sensor_data(uint32_t add,uint8_t *sensor_data)
{
	__disable_irq();	
	flash_write(flash_dev,add,sensor_data,16);
	__enable_irq();	
	add=add+16;
	
	return add;
}

uint8_t read_data_on_flash_buff(uint16_t address_start,uint16_t address_end)
{
	uint8_t buff[16];
  uint32_t timestamp;
	uint16_t ba;
	
  uint16_t startpage=address_start;
  uint16_t endpage=address_end;
	
	__IO uint32_t add1=FLASH_SENSOR_DATA_START_ADDR+(128*(startpage-1));
	__IO uint32_t end_address=FLASH_SENSOR_DATA_START_ADDR+(128*(endpage));
	
	for (;add1 < end_address;)
  {
		printk("%0X ",(unsigned int)add1);
    
		for(int i=0;i<16;i++)
		{
          buff[i] = *(uint8_t *)add1;
          add1 = add1 + 1;
		}	

		timestamp=buff[0]<<24|buff[1]<<16|buff[2]<<8|buff[3];

		struct tm localtime;
		SysTimeLocalTime( timestamp, &localtime );
		
		ba=buff[4]<<8 | buff[5];

		float T_temp,H_temp,P_temp;
		short t1,t2,t3;
		uint16_t co2_temp;
		
		t1=(buff[6]<<8) | buff[7];
		if(t1<0)
		{
			T_temp=(~t1+1)/-10.0;
		}
		else
			T_temp=t1/10.0;
		
		t2=(buff[8]<<8) | buff[9];
		H_temp=t2/10.0;

		t3=(buff[10]<<8) | buff[11];
		P_temp=t3/10.0;
		
		co2_temp=(buff[12]<<8) | buff[13];			

		if(ba!=0xFFFF)
		{		
			snprintf(printf_buff,120,"%d/%d/%d %02d:%02d:%02d %d temp:%.1f hum:%.1f pres:%.1f co2:%d\r",localtime.tm_year+1900,localtime.tm_mon,localtime.tm_mday,localtime.tm_hour,localtime.tm_min,localtime.tm_sec,ba,T_temp,H_temp,P_temp,co2_temp);				

		  printk("%s",printf_buff);
		}

		printk("\n\r");
		
		for(uint8_t k=0;k<16;k++)
		{
		  buff[k]=0;
		}
  }
	
	return 1;
}

uint8_t read_data_on_flash_buff_last_sets_data(uint8_t status,uint32_t address_start,uint16_t last_sets_data)
{
	uint8_t buff[16];
  uint32_t timestamp;
	uint16_t ba;
	
	__IO uint32_t add1=address_start;

	for (uint16_t j=1;j <= last_sets_data;j++)
  {
		if(status!=1)
		printk("%04d ",j);

		for(int i=0;i<16;i++)
		{
            buff[i] = *(uint8_t *)add1;
            add1 = add1 + 1;
			if(add1>=FLASH_SENSOR_DATA_END_ADDR)
			{
				add1=FLASH_SENSOR_DATA_START_ADDR;
			}
		}	
		
		timestamp=buff[0]<<24|buff[1]<<16|buff[2]<<8|buff[3];

		struct tm localtime;
		SysTimeLocalTime( timestamp, &localtime );
		
		ba=buff[4]<<8 | buff[5];
		
		float T_temp,H_temp,P_temp;
		short t1,t2,t3;
		uint16_t co2_temp;
		
		t1=(buff[6]<<8) | buff[7];
		if(t1<0)
		{
			T_temp=(~t1+1)/-10.0;
		}
		else
			T_temp=t1/10.0;	
		
		t2=(buff[8]<<8) | buff[9];
		H_temp=t2/10.0;

		t3=(buff[10]<<8) | buff[11];
		P_temp=t3/10.0;
		
		co2_temp=(buff[12]<<8) | buff[13];
		if((ba!=0xFFFF)&&(status==1))
		{
			ppm_group[ppm_lens++]=co2_temp;
		}
		
		if((ba!=0xFFFF)&&(status!=1))
		{
		   snprintf(printf_buff,120,"%d/%d/%d %02d:%02d:%02d %d temp:%.1f hum:%.1f pres:%.1f co2:%d\r",localtime.tm_year+1900,localtime.tm_mon,localtime.tm_mday,localtime.tm_hour,localtime.tm_min,localtime.tm_sec,ba,T_temp,H_temp,P_temp,co2_temp);	
		  
		   printk("%s",printf_buff);
		}
		if(status!=1)
		printk("\n\r");
		
		for(uint8_t k=0;k<16;k++)
		{
		  buff[k]=0;
		}
  }
	
	return 1;
}

void  FLASH_erase_all_serial_log_storage(uint32_t page_address)
{
  for(uint32_t addr=FLASH_USER_START_DATALOG;addr<FLASH_USER_END_DATALOG;)
	{
		__disable_irq();
		if(flash_erase(flash_dev,addr,FLASH_PAGE_SIZE)!= 0)
		{
			printk("erase all serial log data storage error\r\n");
		}
		__enable_irq();
		k_sleep(K_MSEC(100));
		addr=addr+0x1000;
	}
}

uint32_t find_addr_first_after_serial_log(uint32_t addr)
{
	uint32_t current_address,address_record=0;
	uint32_t data_comp;
	current_address=addr;
	
	if(current_address<FLASH_USER_END_DATALOG)
	{	
		data_on_add=(*((uint8_t *) (current_address)))<<24|(*((uint8_t *) (current_address+1)))<<16|(*((uint8_t *) (current_address+2)))<<8|(*((uint8_t *) (current_address+3)));
		
		while(data_on_add!=0xFFFFFFFF)
		{
			current_address = current_address+512;
			if(current_address>=FLASH_USER_END_DATALOG)
			{
				current_address=FLASH_USER_START_DATALOG;
				data_comp=data_on_add=(*((uint8_t *) (current_address)))<<24|(*((uint8_t *) (current_address+1)))<<16|(*((uint8_t *) (current_address+2)))<<8|(*((uint8_t *) (current_address+3)));

				while(current_address<FLASH_USER_END_DATALOG)
				{
					data_on_add=(*((uint8_t *) (current_address)))<<24|(*((uint8_t *) (current_address+1)))<<16|(*((uint8_t *) (current_address+2)))<<8|(*((uint8_t *) (current_address+3)));
					if(data_on_add>=data_comp)
					{
							address_record=current_address;
							data_comp=data_on_add;
					}
					current_address = current_address+512;	
				}
				current_address=((address_record-FLASH_BASE)/4096);
				current_address=current_address*4096+FLASH_BASE;
				current_address+=4096;//next page
				break;
			}
			data_on_add=(*((uint8_t *) (current_address)))<<24|(*((uint8_t *) (current_address+1)))<<16|(*((uint8_t *) (current_address+2)))<<8|(*((uint8_t *) (current_address+3)));
		}
  }
	
	if(current_address>=FLASH_USER_END_DATALOG)
	{
		__disable_irq();
		flash_erase(flash_dev,FLASH_USER_START_DATALOG,FLASH_PAGE_SIZE);
		__enable_irq();		
		k_sleep(K_MSEC(5));
		current_address=FLASH_USER_START_DATALOG;
	}
	
//	printk("find address= %0X\r\n",(unsigned int)current_address);
	return current_address;
}

uint32_t find_serial_log_addr(uint32_t addr)
{
	uint32_t current_address;
	current_address=addr;
	
	data_on_add=(*((uint8_t *) (current_address)))<<24|(*((uint8_t *) (current_address+1)))<<16|(*((uint8_t *) (current_address+2)))<<8|(*((uint8_t *) (current_address+3)));
	
	if(current_address<FLASH_USER_END_DATALOG)
	{
		if(data_on_add!=0xFFFFFFFF)
		{				
			current_address=((current_address-FLASH_BASE)/4096);
			current_address=current_address*4096+FLASH_BASE;
      __disable_irq();			
		flash_erase(flash_dev,current_address,FLASH_PAGE_SIZE);	
      __enable_irq();			
			k_sleep(K_MSEC(5));
		}
  }
	
	if(current_address>=FLASH_USER_END_DATALOG)
	{
		__disable_irq();
		flash_erase(flash_dev,FLASH_USER_START_DATALOG,FLASH_PAGE_SIZE);
		__enable_irq();		
		k_sleep(K_MSEC(5));
		current_address=FLASH_USER_START_DATALOG;
	}
//	printk("find address= %0X\r\n",(unsigned int)current_address);
	return current_address;
}

uint32_t store_serial_log_data(uint32_t add,uint8_t *serial_log)
{
	__disable_irq();	
	flash_write(flash_dev,add,serial_log,512);
	__enable_irq();	
	add=add+512;
	
	return add;
}

void Serial_log_Print(void)
{
	__IO uint32_t add;
	uint32_t timestamp=0;
	uint8_t buff[4];
	for(uint8_t num=0;num<20;num++)
	{
		add= FLASH_USER_START_DATALOG+num*512;
		for(int i=0;i<4;i++)
		{
          buff[i] = *(uint8_t *)add;
          add = add + 1;
		}	
		timestamp=buff[0]<<24|buff[1]<<16|buff[2]<<8|buff[3];
		struct tm localtime;
		SysTimeLocalTime( timestamp, &localtime );
		rsp_send("%d/%d/%d %02d:%02d:%02d\r\n",localtime.tm_year+1900,localtime.tm_mon,localtime.tm_mday,localtime.tm_hour,localtime.tm_min,localtime.tm_sec);
		memset(record_log,0,sizeof(record_log));
		for(uint16_t i=0,j=0;i<128;i++,j=j+4)
		{
			uint32_t temp  = FLASH_read(add+i*4);
			record_log[j+3] 	 = (temp>>24) & 0x000000FF;
			record_log[j+2] 	 = (temp>>16) & 0x000000FF;
			record_log[j+1] 	 = (temp>>8)  & 0x000000FF;
			record_log[j] 		 = (temp)     & 0x000000FF;
		}
		rsp_send("%s",record_log);	
	}
}

uint32_t FLASH_read(uint32_t Address)
{
	data32 = *(__IO uint32_t *)Address;
	return data32;
}