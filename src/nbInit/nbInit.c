#include "nbInit.h"
#include "flash/flash_eraseprogram.h"
#include "at/at_command.h"
#include "slm_at_host.h"
#include <zephyr/net/mqtt.h>
#include <zephyr/net/socket.h>
#include <zephyr/drivers/i2c.h>
#include "I2C_A/I2C_A.h"
#include "sht4x/sht4x.h"
#include "ndir/ndir.h"
#include "spa06/spa06.h"
#include "payload.h"
#include <hal/nrf_gpio.h>
#include <nrfx_wdt.h>
static nrfx_wdt_t wdt = NRFX_WDT_INSTANCE(0);
static nrfx_wdt_channel_id wdt_channel_id;
static uint8_t display_number_freq=0;
uint8_t current_firmware_ver=0;
extern uint8_t product_id_read_in_flash;
extern uint8_t firmware_ver_read_in_flash;
extern uint8_t mcu_pwd[8]; 
extern uint8_t fota_url[200]; 
extern char record_log[512];
extern uint8_t compen[28];
unsigned char BW_Image[5808];
extern uint8_t abc_Calibration;
extern uint8_t fdrrun_flags;
extern uint8_t Alarm_TDC;
extern int8_t bme280tempMIN,bme280tempMAX;
extern uint16_t co2tempMIN,co2tempMAX;
extern bool bme280_templs,bme280_temphs,co2_templs,co2_temphs;
extern uint8_t alarm_flags1,alarm_flags2;
extern uint8_t alarm_count1,alarm_count2;
extern bool alarm_count_flag1,alarm_count_flag2;
uint8_t at_downlink_flag=0;
uint8_t downlink_check_event=0;
uint8_t received_dwonlink_flags=0;
uint8_t pro_no_confirm = 0;
uint16_t ppm_group[25];
uint8_t ppm_lens=0;
static struct mqtt_client client;
static struct pollfd fds;
uint32_t connect_attempt = 0;
extern uint8_t downlink_timeout_flag;
extern uint8_t check_retrieval_status;
extern uint8_t retrieval_end;
extern struct k_work_delayable downlink_timeout_work;
extern struct k_work_delayable find_timestamp1_on_flash_work;
extern uint32_t timestamp1,timestamp2;
extern __IO uint32_t find_timestamp_addr;
extern uint32_t find_timestamp_addr_record;
extern struct k_timer RetrievalTimer;
extern struct k_timer RetestnetworkTimer;
extern __IO uint32_t write_address;
extern void modem_entersleep(void);
LOG_MODULE_REGISTER(user_nbiot, CONFIG_SLM_LOG_LEVEL);
#define MAX_RETRIES 3
#define RETRY_DELAY_MS 5000
static int client_fd;
extern struct k_sem modem_shutdown_sem;
extern uint8_t mqtt_downlink_flag;
extern uint8_t modem_error_num; 
extern uint8_t check_timestamp_downlink_flag;
extern struct k_timer OnCheckBLE_timer;
extern struct k_work_delayable fota_upgrade_work;
extern struct k_work_delayable data_transmission_work;
extern struct k_work_delayable gps_work;
extern struct k_work_delayable ReleaseTimer;
extern struct k_work_delayable ble_sleep_work;
extern struct k_work_delayable Reset_work;
extern struct k_work_delayable sleepcal_work;
extern struct k_work_delayable alarm_detecite_work;
extern struct k_timer CalabcTimer;
extern struct k_timer alarm_exitTimer;
extern struct k_timer Ondebug_timer;
uint32_t first_record_timestamp,end_record_timestamp,record_timestamp_value,packet_record_timestamp=0;
bool retransmission_send=0;
K_SEM_DEFINE(mqtt_connect_sem, 0, 1);

uint8_t BSP_sensor_Init(void)
{
	ndir_off();	 
	uint8_t error_flag=0;
	uint32_t serial_number = 0;	
	TMP117_I2C_GPIO_MODE_Config();
	sht4x_init(SHT41_I2C_ADDR_44);
	sht4x_soft_reset();
    k_sleep(K_MSEC(200));
	spl07_003_init();
	return 0;
}

void watch_bme280_co2(uint8_t flag1,uint8_t flag2)
{
  if((bme280tempMIN!=bme280tempMAX)&&(flag1==0))
  {
		float bme_comp=0;
		sht4x_data_t get_sht4x_data;
		sht4x_get_data(&get_sht4x_data);				
		bme_comp=get_sht4x_data.temp_sht;
		
		if(sys.downlink_debug==1)
		{
			printk("\r\ntemperature: %.2f\r\n",bme_comp);
		}			
		
		if((bme280tempMIN!=100)&&(bme280tempMAX!=100))
		{
			if(bme_comp<=bme280tempMIN)
			{
				bme280_templs=1;
				alarm_flags1=1;	
			}
			else if(bme_comp>=bme280tempMAX)
			{
				bme280_temphs=1;
				alarm_flags1=1;	
			}
		}
		else if((bme280tempMIN!=100)&&(bme280tempMAX==100)&&(bme_comp<=bme280tempMIN))
		{
			bme280_templs=1;
		  alarm_flags1=1;
		}
		else if((bme280tempMAX!=100)&&(bme280tempMIN==100)&&(bme_comp>=bme280tempMAX))
		{
			bme280_temphs=1;
		  alarm_flags1=1;
		}			
	}		
	
  if((co2tempMIN!=co2tempMAX)&&(flag2==0))
  {
		uint16_t co2_comp=0;
		float press_temp=0.0;
		spl07_003_start_temperature();
		k_sleep(K_MSEC(70));
		spl07_003_get_raw_temp();
		spl07_003_start_pressure();
		k_sleep(K_MSEC(70));
		spl07_003_get_raw_pressure();
		spl07_003_get_temperature();
		press_temp=spl07_003_get_pressure();
		co2_comp=iic_co2_sensor_send(press_temp);

		if(sys.downlink_debug==1)
		{
			printk("\r\nco2:%d\r\n",co2_comp);
		}
		
		if((co2tempMIN!=0)&&(co2tempMAX!=0))
		{
			if(co2_comp<=co2tempMIN)
			{
				co2_templs=1;
				alarm_flags2=1;	
			}
			else if(co2_comp>=co2tempMAX)
			{
				co2_temphs=1;
				alarm_flags2=1;	
			}
		}
		else if((co2tempMIN!=0)&&(co2tempMAX==0)&&(co2_comp<=co2tempMIN))
		{
			co2_templs=1;
		  alarm_flags2=1;
		}
		else if((co2tempMAX!=0)&&(co2tempMIN==0)&&(co2_comp>=co2tempMAX))
		{
			co2_temphs=1;
		  alarm_flags2=1;
		}	
	}				
}

int socket_connect(void)
{
	int err;
	int retries = 0;
    if(sys.protocol == UDP_PRO)
	{
      while (retries < MAX_RETRIES) {
        err = slm_util_at_printf("AT#XUDPCLI=1,\"%s\",%d", 
                user.add, user.add_port);
        if (err == 0) {
			nb.socket_connect = success;
            printk("Successfully connected to UDP Socket server\n");
			sprintf(record_log+strlen(record_log), "Successfully connected to UDP Socket server\n");
            return 0;
           }	   
          printk("Connection attempt %d failed, retrying in %d seconds...\n", 
               retries + 1, RETRY_DELAY_MS / 1000);
		  sprintf(record_log+strlen(record_log), "Connection attempt %d failed, retrying in %d seconds...\n", 
               retries + 1, RETRY_DELAY_MS / 1000);
          k_sleep(K_MSEC(RETRY_DELAY_MS));
          retries++;
      }
	  nb.socket_connect = fail;
	  printk("Failed to open a Socket Service after %d attempts\n", MAX_RETRIES);	 
	  sprintf(record_log+strlen(record_log), "Failed to open a Socket Service after %d attempts\n", MAX_RETRIES);
	  return -1; 
	}
	else if(sys.protocol == TCP_PRO)
	{
      while (retries < MAX_RETRIES) {
        err = slm_util_at_printf("AT#XTCPCLI=1,\"%s\",%d", 
                user.add, user.add_port);
        if (err == 0) {
			nb.socket_connect = success;
            printk("Successfully connected to TCP Socket server\n");
			sprintf(record_log+strlen(record_log), "Successfully connected to TCP Socket server\n");
            return 0;
           }	   
          printk("Connection attempt %d failed, retrying in 20 seconds...\n", 
               retries + 1);
		  sprintf(record_log+strlen(record_log), "Connection attempt %d failed, retrying in 20 seconds...\n", 
               retries + 1);
          retries++;
      }
	  nb.socket_connect = fail;
	  printk("Failed to open a Socket Service after %d attempts\n", MAX_RETRIES);	
	  sprintf(record_log+strlen(record_log), "Failed to open a Socket Service after %d attempts\n", MAX_RETRIES);		  
	  return -1; 
    }	
	return 0;	
}

/* UDP   CODE */
int user_udp_event(void)
{	
	int err,peram2;
	int rai;	

	if(nb.socket_connect == fail)
	{
	  err = socket_connect();
	  if (err) {
		modem_error_num++; 
		if(check_retrieval_status==0 &&retransmission_send==0)
	    {
		  pro_no_confirm=1;
	    }
		return -1;
	  }
	  nb.socket_connect = success;
	}

	if(check_retrieval_status==0 &&retransmission_send==0)
	{
	  err = send(client_fd, "", 1, 0);
	  k_sleep(K_MSEC(500));
	  err = slm_util_at_scanf("AT+CESQ", "+CESQ: 99,99,255,255,%d,%d", &nb.singal,&peram2);
	  if (err <= 0) {
	      printk("Failed to get Signal\r\n");	
		  sprintf(record_log+strlen(record_log), "Failed to get Signal\r\n");	
	  }
	  printk("Signal Strength:%d,%d\r\n",nb.singal,peram2);
	  sprintf(record_log+strlen(record_log), "Signal Strength:%d,%d\r\n",nb.singal,peram2);
	  txPayLoadDeal(&sensor);	
	}

	printk("Transmitting UDP/IP payload of %d bytes to the ",
	       sensor.data_len);
	printk("IP address %s, port number %d\n",
	       user.add,
	       user.add_port);

	sprintf(record_log+strlen(record_log), "Transmitting UDP/IP payload of %d bytes to the ",
	       sensor.data_len);
	sprintf(record_log+strlen(record_log), "IP address %s, port number %d\n",
	       user.add,
	       user.add_port);
		
    if(sys.udpmode==1)
	{
	  rai = RAI_ONE_RESP;
	  err = setsockopt(client_fd, SOL_SOCKET, SO_RAI, &rai, sizeof(rai));
	
	  if (err) {
		  printk("Failed to set socket option, error: %d\n", errno);
		  modem_error_num++; 
	   }		  
	}
	else if(sys.udpmode==2)
	{
	  rai = RAI_LAST;	
	  err = setsockopt(client_fd, SOL_SOCKET, SO_RAI, &rai, sizeof(rai));
	
	  if (err) {
		  printk("Failed to set socket option, error: %d\n", errno);
		  modem_error_num++; 
	   }	  
	}		   
	err = send(client_fd, sensor.data, sensor.data_len, 0);
	if (err < 0) {
	  LOG_ERR("Failed to transmit UDP packet, error: %d\n", err);
	  nb.socket_connect = fail;
	  modem_error_num++; 
	  return err;
	}	

	 k_sleep(K_MSEC(2000+sys.rxdl));
     nb.succes_Status = success;	 

		if(check_timestamp_downlink_flag==0)
		{
	      if(received_dwonlink_flags==1)
	     {		
	       downilnk_ack_data(&sensor);	
           send(client_fd, sensor.data, sensor.data_len, 0);
		   received_dwonlink_flags=0;
	     }		  
		 if(downlink_check_event==1)
	     {		
	      downilnk_check_data(&sensor);	
	      err = send(client_fd, sensor.data, sensor.data_len, 0);
	      if (err < 0) {
		    modem_error_num++; 
		    printk("Failed to transmit UDP status packet, error: %d\n", errno);
	      return err;		
	      }	
		  downlink_check_event=0;
	     }
	   }

	if(nb.socket_connect == fail)
	{
     slm_at_tcp_proxy_uninit();	
	}	   

    modem_error_num=0;
	memset(slm_data_buf, 0, sizeof(slm_data_buf)); 	
	return 0;	
}

/* TCP   CODE */
int user_tcp_event(void)
{
	int err,peram2;;	
	if((retrieval_end==0 && check_retrieval_status==0 &&retransmission_send==0 )||(nb.socket_connect == fail))
	{
	  err = socket_connect();
	  if (err) {
		modem_error_num++; 
		if(check_retrieval_status==0 &&retransmission_send==0)
	    {
		  pro_no_confirm=1;
	    }
		return -1;
	  }	

	  err = slm_util_at_scanf("AT+CESQ", "+CESQ: 99,99,255,255,%d,%d", &nb.singal,&peram2);
	  if (err <= 0) {
	    printk("Failed to get Signal\r\n");
		sprintf(record_log+strlen(record_log), "Failed to get Signal\r\n");
	  }
	  printk("Signal Strength:%d,%d\r\n",nb.singal,peram2);	
	  sprintf(record_log+strlen(record_log), "Signal Strength:%d,%d\r\n",nb.singal,peram2);	

      txPayLoadDeal(&sensor);
	  printk("Transmitting TCP/IP payload of %d bytes to the ",
	        sensor.data_len);
	  printk("IP address %s, port number %d\n",
	        user.add,
	        user.add_port);

	  sprintf(record_log+strlen(record_log), "Transmitting TCP/IP payload of %d bytes to the ",
	        sensor.data_len);
	  sprintf(record_log+strlen(record_log), "IP address %s, port number %d\n",
	        user.add,
	        user.add_port);
	}

	err = send(client_fd, sensor.data, sensor.data_len, 0);
	if (err < 0) {
		if(check_retrieval_status==0 &&retransmission_send==0)
	    {
		  pro_no_confirm=1;
	    }
		modem_error_num++; 
		nb.socket_connect = fail;
		printk("Failed to transmit TCP packet, error: %d\n", errno);
		slm_at_tcp_proxy_uninit();	
	  return err;		
	}

	 k_sleep(K_MSEC(2000+sys.rxdl));
     nb.succes_Status = success;	 
     pro_no_confirm=0;

		if(check_timestamp_downlink_flag==0)
		{
	      if(received_dwonlink_flags==1)
	     {		
	       downilnk_ack_data(&sensor);	
           send(client_fd, sensor.data, sensor.data_len, 0);
		   received_dwonlink_flags=0;
	     }		  
		 if(downlink_check_event==1)
	     {		
	      downilnk_check_data(&sensor);	
	      err = send(client_fd, sensor.data, sensor.data_len, 0);
	      if (err < 0) {
		    modem_error_num++; 
		    printk("Failed to transmit TCP status packet, error: %d\n", errno);		
	      }	
		  downlink_check_event=0;
	     }
		 if(retransmission_send==1&&check_retrieval_status==0 && nb.ack_send_flag == no_status)
	     {
			timestamp1=first_record_timestamp;
			timestamp2=end_record_timestamp;
			if(timestamp1>timestamp2)
			{
				record_timestamp_value=timestamp1;
				timestamp2=timestamp1;
				timestamp1=record_timestamp_value;
			}
			nb.ack_send_flag = sending;
	        k_work_schedule(&find_timestamp1_on_flash_work, K_MSEC(1000));
	     }		
	   }

	if(check_retrieval_status==0 &&retransmission_send==0)
	{
     slm_at_tcp_proxy_uninit();	
	}
    modem_error_num=0;
	memset(slm_data_buf, 0, sizeof(slm_data_buf)); 		
	return 0;		
}

int user_mqtt_event(void)
{
	int err,peram2;
	bool mqtt_connet=true;	
	bool mqtt_open=true;	
	char buff[300]={0};

	if((retrieval_end==0 && check_retrieval_status==0 &&retransmission_send==0 )||(nb.socket_connect == fail))
	{
	  if(strstr((char*)user.client,"NULL") ==NULL)	
	  {
        err = slm_util_at_printf("AT#XMQTTCFG=\"%s\",10,1", 
                  user.client);
	  }
	  else
	  {
        err = slm_util_at_printf("AT#XMQTTCFG=\"\",10,1");
	  }

      if (err == 0) {
          printk("MQTT config successfully\n");
		  sprintf(record_log+strlen(record_log), "MQTT config successfully\n");
         }
	  else{
		  pro_no_confirm=1;
		  modem_error_num++; 
		  mqtt_connet=false;
          printk("MQTT configuration failed\n");	
		  sprintf(record_log+strlen(record_log), "MQTT configuration failed\n");	
	  }
	  
	  if(mqtt_connet==true) 
	 {
	   k_sleep(K_MSEC(500));
	   memset(buff,0,sizeof(buff));
	   strcat(buff,"\""); 
	   if(strstr((char*)user.uname,"NULL") ==NULL)
	   {
		strcat(buff,(char*)user.uname);		
	   }
	   strcat(buff,"\",\"");	   
	   if(strstr((char*)user.pwd,"NULL") ==NULL)
	   {
		  strcat(buff,(char*)user.pwd);
	   }
	   strcat(buff,"\""); 	   
       if(sys.tlsmod==1)
	  {		   
         err = slm_util_at_printf("AT#XMQTTCON=1,%s,\"%s\",%d,%d", 
                buff,user.add,user.add_port,sys.user_tag);

         if (err == 0) {
			 nb.socket_connect = success;
             printk("MQTTs Successfully connected to the server\n");
			 sprintf(record_log+strlen(record_log), "MQTTs Successfully connected to the server\n");
         }else{
			 nb.socket_connect = fail;
			 modem_error_num++; 
			 pro_no_confirm=1;
			 mqtt_connet=false;
			 mqtt_open=false;
             printk("Failed to connect to MQTTs server\n");
			 sprintf(record_log+strlen(record_log), "Failed to connect to MQTTs server\n");		
	     }
	  }
	   else
	  {
        err = slm_util_at_printf("AT#XMQTTCON=1,%s,\"%s\",%d", 
                buff,user.add,user.add_port);
        if (err == 0) {
			nb.socket_connect = success;
            printk("MQTT Successfully connected to the server\n");
			sprintf(record_log+strlen(record_log), "MQTT Successfully connected to the server\n");	
        }else{
			nb.socket_connect = fail;
			modem_error_num++; 
			pro_no_confirm=1;
			mqtt_connet=false;
			mqtt_open=false;
            printk("Failed to connect to server\n");
			sprintf(record_log+strlen(record_log), "Failed to connect to server\n");		
	    }
	  }
	 }

	  if(mqtt_connet==true) 
	 {
	   k_sem_take(&mqtt_connect_sem, K_SECONDS(15)); 
	   err = slm_util_at_scanf("AT+CESQ", "+CESQ: 99,99,255,255,%d,%d", &nb.singal,&peram2);
	   if (err <= 0) {
	       printk("Failed to get Signal\r\n");	
		   sprintf(record_log+strlen(record_log), "Failed to get Signal\r\n");	
	   }
      txPayLoadDeal(&sensor);		   
	  printk("Transmitting MQTT/MQTTs payload of %d bytes to the ",
	         sensor.data_len);
	  printk("IP address %s, port number %d\n",
	         user.add,
	         user.add_port);	   
	   printk("Signal Strength:%d,%d\r\n",nb.singal,peram2);	
	   
		sprintf(record_log+strlen(record_log), "Transmitting MQTT/MQTTs payload of %d bytes to the ",
	         sensor.data_len);   
		sprintf(record_log+strlen(record_log), "IP address %s, port number %d\n",
	         user.add,
	         user.add_port);
		sprintf(record_log+strlen(record_log), "Signal Strength:%d,%d\r\n",nb.singal,peram2);

       err = slm_util_at_printf("AT#XMQTTSUB=\"%s\",%d", 
                 user.subtopic,sys.mqtt_qos);
       if (err == 0) {
           printk("Subscribe to topic successfully\n");
		   sprintf(record_log+strlen(record_log), "Subscribe to topic successfully\n");
           }
	   else{
		  modem_error_num++; 
          printk("Failed to subscribe to topic\n");
		  sprintf(record_log+strlen(record_log), "Failed to subscribe to topic\n");	
	    }

	   k_sleep(K_MSEC(1000));
	 }
    }

	 if(mqtt_connet==true) 
	{	
       err = slm_util_at_printf("AT#XUSERPUB=1");
       if (err == 0) {
		  modem_error_num=0;
		  pro_no_confirm=0;
		  nb.succes_Status = success;
          printk("Upload data successfully\n");
		  sprintf(record_log+strlen(record_log), "Upload data successfully\n");
        }
	   else{
		  modem_error_num++; 
		  nb.socket_connect = fail;
		  pro_no_confirm=1;
		  mqtt_connet=false;
          printk("Failed to upload data\n");
		  sprintf(record_log+strlen(record_log), "Failed to upload data\n");	
	    }
    }

	if(mqtt_connet==true) 
	{	
	   k_sleep(K_MSEC(1000+sys.rxdl));
       if(mqtt_downlink_flag==1)
	  {
		if(check_timestamp_downlink_flag==0  && nb.ack_send_flag == no_status)
		{
		  rxPayLoadDeal(slm_data_buf);
	      if(received_dwonlink_flags==1)
	      {		
	       downilnk_ack_data(&sensor);	
           slm_util_at_printf("AT#XUSERPUB=1");	
		    received_dwonlink_flags=0;
	      }		  
		  if(downlink_check_event==1)
	     {		
	       downilnk_check_data(&sensor);	
           err = slm_util_at_printf("AT#XUSERPUB=1");
           if (err == 0) {
		      modem_error_num=0;
              printk("Upload status data successfully\n");
            }
	        else{
		      modem_error_num++; 
              printk("Failed to upload status data\n");		
	        }		
		   downlink_check_event=0;
	     }	
	    }
	    mqtt_downlink_flag=0;
	  }	
	}

	if(check_timestamp_downlink_flag==0  && nb.ack_send_flag == no_status && nb.succes_Status== success)
	{
		 if(retransmission_send==1&&check_retrieval_status==0)
	     {
			timestamp1=first_record_timestamp;
			timestamp2=end_record_timestamp;
			if(timestamp1>timestamp2)
			{
				record_timestamp_value=timestamp1;
				timestamp2=timestamp1;
				timestamp1=record_timestamp_value;
			}
			nb.ack_send_flag = sending;
	        k_work_schedule(&find_timestamp1_on_flash_work, K_MSEC(1000));
	     }
	}

	
    if(check_retrieval_status==0 && retransmission_send==0 &&mqtt_open==true)
	{
	  k_sleep(K_MSEC(2000));	
      err = slm_util_at_printf("AT#XMQTTCON=0");
      if (err == 0) {
          printk("Disconnected successfully\n");
		  sprintf(record_log+strlen(record_log), "Disconnected successfully\n");
         }
	  else{
		  modem_error_num++; 
          printk("Disconnecting failed\n");		
		  sprintf(record_log+strlen(record_log), "Disconnecting failed\n");	
	  }
    }
	  memset(slm_data_buf, 0, sizeof(slm_data_buf)); 
	  return err;		
}

uint16_t string_touint(void)
{
	char *p;	
	uint8_t chanum=0;	
	uint16_t versi;
	char version[8]="";
	p=AT_VERSION_STRING;
	
	while(*p++!='\0')
	{
		if(*p>='0'&&*p<='9')
		{
			version[chanum++]=*p;
		}		 
	}
	versi=atoi(version);
	return versi;
}

void new_firmware_update(void)
{
 	uint8_t status[1500]={0x12};   
	status[0]=(*((uint8_t *) FLASH_USER_START_ADDR_CONFIG ));
	current_firmware_ver=string_touint();
	if(status[0]!=0x00)
	{
		if((product_id!=product_id_read_in_flash) || (current_firmware_ver!=firmware_ver_read_in_flash))
		{
			memset(status, 0x00, 1500);
			status[0]=0x12;
			status[1]=product_id;			
			status[2]=string_touint();	
			if(product_id!=product_id_read_in_flash)
		   {
	        FLASH_erase_devices(FLASH_USER_START_ADDR_CONFIG,FLASH_PAGE_SIZE);
			FLASH_program(FLASH_USER_START_ADDR_CONFIG,status,1500);
     	    Flash_Read_Config();
		   }			
		}
  }
}

void User_Init(void)
{
  new_firmware_update();
  uint8_t status=(*((uint8_t *) FLASH_USER_START_ADDR_CONFIG ));  
  if(status==0x00 || status==0x12)
  {
	for(uint8_t iii=0;iii<28;iii++)
	{
		compen[iii]=0x00;
	}	
	abc_Calibration=1;	

	sys.mqtt_qos = 0; 

    sys.gps_tdc =24;
    sys.mod=1;
    sys.tdc = 1200;
    sys.protocol = UDP_PRO;
    sys.gnss_timer = 60;
	sys.catm1mode=1;
    sys.nbmode=1;
	sys.lte_prefer=0;
    sys.sfntime =300;	
    Alarm_TDC=20;
	
	if(password_default(sys.pwd)==0)  
	{
	  memcpy(sys.pwd,mcu_pwd,8);
      Flash_store_Pword();	
	  sys.pwd_flag = 0;	  	
	}
	else if(strlen((char*)sys.pwd)==1 && strchr((char*)sys.pwd,'0'))
	{
	  sys.pwd_flag = 2;
	}
	Flash_Store_Config();
	Flash_Read_Config();	
  }
}


void rxPayLoadDeal(char* payload)
{
	char *pch; 	
	char* start;
	char downlink_data[1024]={0};

	if(strstr((char*)payload,"AT#XFOTA=1,") != NULL)
	{
	  nb.uplink_flag = upgrading;	
	  memset(fota_url, 0, sizeof(fota_url));
	  memcpy(fota_url,payload,strlen(payload));
	  rsp_send("FOTA upgrade in 10 seconds\r\n");
	  k_timer_stop(&ReleaseTimer);
	  k_timer_stop(&RetrievalTimer);
	  k_timer_stop(&RetestnetworkTimer);	  
	  k_timer_stop(&OnCheckBLE_timer);	
	  k_timer_stop(&CalabcTimer);
	  k_timer_stop(&alarm_exitTimer);
	  k_timer_stop(&Ondebug_timer);		  	  
	  k_work_cancel_delayable(&ble_sleep_work);
	  k_work_cancel_delayable(&gps_work);
	  k_work_cancel_delayable(&data_transmission_work);
	  k_work_cancel_delayable(&find_timestamp1_on_flash_work);	
	  k_work_cancel_delayable(&Reset_work);	  
	  k_work_cancel_delayable(&sleepcal_work); 
	  k_work_cancel_delayable(&alarm_detecite_work);	  
	  k_work_schedule(&fota_upgrade_work,K_SECONDS(5));  
	  k_work_schedule(&Reset_work,K_SECONDS(600));	  
	}

	if(strstr((char*)payload,"{\"Config\":\"[") != NULL)
	{
	  at_downlink_flag=1;
	  pch = strchr((char*)payload,'{'); 	
	  start  = strrchr((char*)payload,'}'); 
	  memcpy(downlink_data,&payload[pch-((char*)payload)+11],(start-pch)-12);	
	  rsp_send("Received downlink data:%s\r\n",downlink_data);
	}		

	if(at_downlink_flag==1)
	{
		at_downlink_flag=0;
		char at_downlink_data[220]={0};
		uint8_t len=0;
		
			for(uint16_t i=1;i<strlen(downlink_data);i++)
			{		
				if((downlink_data[i]==';')||(i==(strlen(downlink_data)-1)&&(downlink_data[i]==']')))
				{	
					ATInsPro((char*)at_downlink_data);
					memset(at_downlink_data,0,220);
					len=0;						
				}
				else
				{
					at_downlink_data[len++]=downlink_data[i];				
				}
		    }	
     received_dwonlink_flags=1;		
	}
	else if(strstr((char*)payload,"Event:Status") != NULL)
	{
	  downlink_check_event=1;
	  rsp_send("Received downlink data:%s\r\n",payload);
	}
	else if(nb.uplink_flag != upgrading)
    {
	  uint8_t dataCom[20]={0};
	  rtrim((char*)payload);
	  StrToHex((char*)dataCom,payload,strlen(payload));
	  uint8_t dataCom_len = strlen(payload)/2;
	  //rsp_send("dataCom_len:%d",dataCom_len);
	  rsp_send("Received downlink data:%s\r\n",payload);	
	   switch(dataCom[0])
	  {
		case 0x01:
			if(dataCom_len == 4)
			{
				int tdc=( dataCom[1]<<16 | dataCom[2]<<8 | dataCom[3] );
				if(tdc >= 10 && tdc <= 0xFFFFFF)
				{
					sys.tdc = tdc;
				}
			}
			break;
		case 0x02:
			if(dataCom_len == 2)
			{
				sys.mod = dataCom[1];
			}	
			break;	
		case 0x03:
			if(dataCom_len == 4)
			{
				int tdc=( dataCom[1]<<16 | dataCom[2]<<8 | dataCom[3] );
				if(tdc >= 0 && tdc <= 0xFFFF)
				{
					sys.rxdl = tdc;
				}
			}
			break;			
		case 0x04:
			if(dataCom_len == 2 && dataCom[1] == 0xFF)
			{
			  if((abc_Calibration==1)&&(fdrrun_flags==0))
              {
	           Flash_Store_Config();
               k_sleep(K_MSEC(100));		
              }  
                k_sleep(K_MSEC(100));
				NVIC_SystemReset();
			}
			break;
		case 0x05:
			if(dataCom_len == 4)
			{
				int tdc=( dataCom[1]<<16 | dataCom[2]<<8 | dataCom[3] );
				if(tdc >= 0 && tdc <= 0xFFFF)
				{
					sys.power_time = tdc;
				}
			}
			break;			
		case 0x07:
			if(dataCom_len == 2)
			{
				sys.mqtt_qos = dataCom[1];
			}	
			break;

		case 0x09:
			if(dataCom_len == 3)
			{
			 uint8_t temp1,temp2;
			 temp1=dataCom[1];	
			 temp2=dataCom[2];	
				
			  sys.protocol=temp1;
              sys.platform=temp2;	
			}
			break;
		case 0x10:
			if(dataCom_len == 3)
			{
				int tdc=( dataCom[1]<<8 | dataCom[2] );
				if(tdc >= 10 && tdc <= 600)
				{
					sys.gnss_timer = tdc;
				}
			}
			break;
		case 0x11:
			if(dataCom_len == 2)
			{
			 uint8_t temp;
			 temp=dataCom[1];	
			 sys.gps_flag=temp;
			}	
			break;
		case 0x12:
			if(dataCom_len == 4)
			{
				int tdc=( dataCom[1]<<16 | dataCom[2]<<8 | dataCom[3] );
				if(tdc >= 1 && tdc <= 0xFFFF)
				{
					sys.gps_tdc = tdc;
				}
			}
			break;	
		case 0x15:
			if(dataCom_len == 2)
			{
			 uint8_t aa;
			 aa=dataCom[1];	
	         if(aa<2)
	         {
		      sys.retransmission_flag=aa;
			 }
			}
			break;	

	 	case 0x0C:
		{
			if(dataCom_len == 4)
			{
				if(dataCom[1]==0x01)
				{
					int8_t shtemp_min,shtemp_max;
					shtemp_min=(int8_t)(dataCom[2]);
					shtemp_max=(int8_t)(dataCom[3]);					
					if((shtemp_min>=-40)&&(shtemp_min<=100)&&(shtemp_max>=-40)&&(shtemp_max<=100))
					{
						bme280tempMIN=shtemp_min;
						bme280tempMAX=shtemp_max;
						k_timer_start(&alarm_exitTimer, K_SECONDS(60), K_SECONDS(60));									
					}
				}
			}	
			else if(dataCom_len == 6)
			{
				if(dataCom[1]==0x02)
				{
					uint16_t value1,value2;
					value1= dataCom[2]<<8 | dataCom[3];
					value2= dataCom[4]<<8 | dataCom[5];
					if((value1<=5000)&&(value2<=5000))
					{
						co2tempMIN=value1;
						co2tempMAX=value2;
						k_timer_start(&alarm_exitTimer, K_SECONDS(60), K_SECONDS(60));									
					}					
				}
			}				
			break;				
		}

		case 0x0D:
		{
			if((dataCom_len == 2)&&(dataCom[1])!=0)
			{
				Alarm_TDC= dataCom[1];
				alarm_count1=0;
				alarm_count2=0;
				alarm_count_flag1=0;
				alarm_count_flag2=0;				
			}
			break;				
		}
		case 0x0E:
			if(( dataCom_len == 2 )&&(dataCom[1]<=0x01))
			{		
				abc_Calibration=dataCom[1];
				ndir_on();
				k_sleep(K_MSEC(50));							
				iic_swtich_ABC_cal();
				ndir_off();  
                if(abc_Calibration==0)
				{
					k_timer_stop(&CalabcTimer);
				}											
			}			
			break;							

		case 0x0F:
			if((( dataCom_len == 2 )||(dataCom_len == 4))&&(dataCom[1]<=0x04))
			{	
				uint8_t status,value=0;
				uint16_t ppm_co2=400;
                status=dataCom[1]; 				
                if(dataCom_len == 4)
				{
					ppm_co2= dataCom[2]<<8 | dataCom[3];
				}					
				ndir_on();
				k_sleep(K_MSEC(50));								
				value=iic_calibration_mode(status,ppm_co2);
				ndir_off(); 
				if(((status==0)&&((value&0x04)==0x04))||
					 ((status==1)&&((value&0x08)==0x08))||
					 ((status==2)&&((value&0x10)==0x10))||
					 ((status==3)&&((value&0x20)==0x20))||
					 ((status==4)&&((value&0x40)==0x40)))
				{
					rsp_send("Calibration successful\r\n");
				}
				else
				{
				  	rsp_send("Calibration failed\r\n");
				}								
			}				
			break;				

		case 0x31:
					if( dataCom_len == 9 )
					{
							uint32_t value;
							timestamp1=( dataCom[1]<<24 | dataCom[2]<<16 | dataCom[3]<<8 | dataCom[4]);
							timestamp2=( dataCom[5]<<24 | dataCom[6]<<16 | dataCom[7]<<8 | dataCom[8]);
							
							if(timestamp1>timestamp2)
							{
								value=timestamp1;
								timestamp2=timestamp1;
								timestamp1=value;
							}
							check_timestamp_downlink_flag=1;
							check_retrieval_status=1;
					        k_work_schedule(&find_timestamp1_on_flash_work, K_MSEC(1000));		
					}
					break;	
		case 0x32:
					if( dataCom_len == 2 && (dataCom[1]==0) )
					{
	                  FLASH_erase_all_sensor_data_storage(FLASH_SENSOR_DATA_START_ADDR);
	                  write_address=FLASH_SENSOR_DATA_START_ADDR;
	                  rsp_send("Clear all stored sensor data...\r");					
					}
					break;	
		default:
			rsp_send("Downstream parameter error\n");
			break;
	  }
	  Flash_Store_Config();
   }	
 	memset(slm_data_buf, 0, sizeof(slm_data_buf));  
}

void StrToHex(char *pbDest, char *pszSrc, int nLen)
{
	char h1, h2;
	char s1, s2;
	for (int i = 0; i < nLen; i++)
	{
		h1 = pszSrc[2 * i];
		h2 = pszSrc[2 * i + 1];
 
		s1 = toupper(h1) - 0x30;
		if (s1 > 9)
			s1 -= 7;
 
		s2 = toupper(h2) - 0x30;
		if (s2 > 9)
			s2 -= 7;
 
		pbDest[i] = s1 * 16 + s2;
	}
}

uint16_t array_max(uint16_t arr[], uint8_t size) {
    uint16_t max_val = arr[0];
    for (uint8_t i = 1; i < size; i++) {
        if (arr[i] > max_val) {
            max_val = arr[i];
        }
    }
    return max_val;
}

void display_status(uint8_t status,uint16_t co2,int16_t tmp,uint16_t hum,uint16_t press,int16_t rssi,uint16_t bat,uint8_t nosleep)
{
	char screen_data[50];	
	if(status==0)
	{
		EPD_GPIO_Init();
		Paint_NewImage(BW_Image, EPD_WIDTH, EPD_HEIGHT, 90, WHITE); //Set screen size and display orientation					
		//HEIGHT:264  WIDTH:176  
		EPD_HW_Init_GUI();		
		Paint_SelectImage(BW_Image);//Set the virtual canvas data storage location
		Paint_Clear(WHITE);
		EPD_HW_Init_Fast();
		
		for(uint16_t y=0;y<5808;y++)
		{
			BW_Image[y]=gImage_3[y];
		}	
		memset(screen_data,0,sizeof(screen_data));
		Paint_DrawString_EN(5, 8, "Device:"firmware_title" "AT_VERSION_STRING,' ', &Font12, WHITE, BLACK);		
		if(sys.protocol == UDP_PRO)
			Paint_DrawString_EN(230, 8, "UDP",' ', &Font12, WHITE, BLACK);	
		else if(sys.protocol == MQTT_PRO)
			Paint_DrawString_EN(230, 8, "MQTT",' ', &Font12, WHITE, BLACK);	
		else if(sys.protocol == TCP_PRO)
			Paint_DrawString_EN(230, 8, "TCP",' ', &Font12, WHITE, BLACK);	

		sprintf(screen_data,"IMEI:%s",nb.imei);
		Paint_DrawString_EN(5, 28, (const char*)screen_data,' ', &Font12, WHITE, BLACK);	
		if(nb.lte_connect==invalid)
		{
			Paint_DrawString_EN(5, 28, "Failed to read IMSI number",' ', &Font12, WHITE, BLACK);
		}
		else
		{
			sprintf(screen_data,"IMSI:%s",nb.imsi);
			Paint_DrawString_EN(5, 48, (const char*)screen_data,' ', &Font12, WHITE, BLACK);	
		}			
		EPD_SetRAMValue_BaseMap(BW_Image); //Please do not delete the background color function, otherwise it will cause unstable display during partial refresh.
		
		if(nosleep==0)
		{
			EPD_DeepSleep();
			k_sleep(K_MSEC(2000));
		}
		nrfx_wdt_channel_feed(&wdt, wdt_channel_id);			
	}
	else if((status==2)||(status==3))
	{
		EPD_GPIO_Init();
		
		Paint_NewImage(BW_Image, EPD_WIDTH, EPD_HEIGHT, 90, WHITE); //Set screen size and display orientation					
		//HEIGHT:264  WIDTH:176  
		EPD_HW_Init_GUI();		
		Paint_SelectImage(BW_Image);//Set the virtual canvas data storage location
		Paint_Clear(WHITE);
		EPD_HW_Init_Fast();
		
		for(uint16_t y=0;y<5808;y++)
		{
			BW_Image[y]=gImage_1[y];
		}	

		if(status==3)
			Paint_DrawString_CN(214,4,  "2",&Font_status, WHITE, BLACK);		
		else if(status==2)
			Paint_DrawString_CN(214,4,  "1",&Font_status, WHITE, BLACK);
		
		EPD_WhiteScreen_ALL_Fast(BW_Image);
		
		EPD_DeepSleep();
		k_sleep(K_MSEC(2000));
		nrfx_wdt_channel_feed(&wdt, wdt_channel_id);	
	}
	else if(status==1)
	{		
		EPD_GPIO_Init();
		Paint_NewImage(BW_Image, EPD_WIDTH, EPD_HEIGHT, 90, WHITE); //Set screen size and display orientation
		
		//HEIGHT:264  WIDTH:176  
		EPD_HW_Init_GUI();
		Paint_SelectImage(BW_Image);//Set the virtual canvas data storage location
		Paint_Clear(WHITE);
		EPD_HW_Init_Fast();
		
		Paint_DrawString_EN(5, 8,"C",' ', &Font16, WHITE, BLACK); 
		Paint_DrawString_EN(18, 8,"O",' ', &Font16, WHITE, BLACK); 
		Paint_DrawString_EN(31, 8,"2",' ', &Font16, WHITE, BLACK); 
		
		if(rssi>=25 && rssi<99)
			Paint_DrawString_CN(190,0,  "4",&Font_signal, WHITE, BLACK);
		else if(rssi>20 && rssi<99)
			Paint_DrawString_CN(190,0,  "3",&Font_signal, WHITE, BLACK);
		else if(rssi>12 && rssi<99)	
			Paint_DrawString_CN(190,0,  "2",&Font_signal, WHITE, BLACK);
		else
			Paint_DrawString_CN(190,0,  "1",&Font_signal, WHITE, BLACK);
		
		if(bat>3300)
			Paint_DrawString_CN(224,0,  "4",&Font_bat, WHITE, BLACK);
		else if(bat>3100)	
			Paint_DrawString_CN(224,0,  "3",&Font_bat, WHITE, BLACK);		
		else if(bat>3000)
			Paint_DrawString_CN(224,0,  "2",&Font_bat, WHITE, BLACK);	
		else if(bat>2800)	
			Paint_DrawString_CN(224,0,  "1",&Font_bat, WHITE, BLACK);	
		else
			Paint_DrawString_CN(224,0,  "0",&Font_bat, WHITE, BLACK);			

    char str[10];
		char str_dec[5];

		if(co2>=10000)
		{
			co2=9999;
		}
		memset(str,0,sizeof(str));
		memset(str_dec,0,sizeof(str_dec));
		sprintf(str,"%d",co2);
		if(co2<1000)
		{
			Paint_DrawString_EN(44, 32, str,'0', &Font48, WHITE, BLACK); 
		}			
		else
		{
			Paint_DrawString_EN(44-32, 32, str,'0', &Font48, WHITE, BLACK); 
		}
		Paint_DrawString_EN(146, 64,"ppm",' ', &Font16, WHITE, BLACK);
		
		if(co2>=400 && co2<=600)
			Paint_DrawString_CN(190,30,"1",&Font_face, WHITE, BLACK);
		else if(co2>600 && co2<=1000)
			Paint_DrawString_CN(190,30,"2",&Font_face, WHITE, BLACK);
		else if(co2>1000 && co2<=1500)
			Paint_DrawString_CN(190,30,"3",&Font_face, WHITE, BLACK);
		else
			Paint_DrawString_CN(190,30,"4",&Font_face, WHITE, BLACK);
		
		if(tmp>=0.0)
		{
			if(tmp>=1000)
			{
				tmp=999;
			}
			memset(str,0,sizeof(str));
			memset(str_dec,0,sizeof(str_dec));
			sprintf(str,"%d",tmp/10);
			sprintf(str_dec,"%d",tmp%10);
			if(tmp<100)
			{
				Paint_DrawString_EN(164+16, 108, str,'0', &Font20, WHITE, BLACK); 
			}			
			else
			{
				Paint_DrawString_EN(164, 108, str,'0', &Font20, WHITE, BLACK); 
			}			
			Paint_DrawString_EN(194, 118,".",' ', &Font16, WHITE, BLACK);
			Paint_DrawString_EN(202, 119,str_dec,' ', &Font14, WHITE, BLACK); 
			Paint_DrawString_EN(196, 106,"!",' ', &Font16, WHITE, BLACK);
			Paint_DrawString_EN(202, 105,"c",' ', &Font14, WHITE, BLACK);
		}	

		if(hum>=1000)
		{
			hum=999;
		}
		memset(str,0,sizeof(str));
		sprintf(str,"%d",hum/10);
		sprintf(str_dec,"%d",hum%10);
		if(hum<100)
		{
			Paint_DrawString_EN(216+16, 108, str,'0', &Font20, WHITE, BLACK); 
		}			
		else
		{
			Paint_DrawString_EN(216, 108, str,'0', &Font20, WHITE, BLACK); 
		}		
		Paint_DrawString_EN(246, 118,".",' ', &Font16, WHITE, BLACK);
		Paint_DrawString_EN(254, 119,str_dec,' ', &Font14, WHITE, BLACK); 
		Paint_DrawString_EN(254, 106,"%",' ', &Font14, WHITE, BLACK);

		if(press>=10000)
		{
			press=9999;
		}
		memset(str,0,sizeof(str));
		memset(str_dec,0,sizeof(str_dec));
		sprintf(str,"%d",press);
		if(press<1000)
		{
			Paint_DrawString_EN(162+16, 148, str,'0', &Font20, WHITE, BLACK); 
		}			
		else
		{
			Paint_DrawString_EN(162, 148, str,'0', &Font20, WHITE, BLACK); 
		}			
		Paint_DrawString_EN(228, 158,"hp",' ', &Font16, WHITE, BLACK);
		Paint_DrawString_EN(248, 158,"a",' ', &Font16, WHITE, BLACK);
		
		uint8_t yy=0;
		
		uint32_t address=0;
		address=write_address;
	
		ppm_lens=0;
		
		for(uint16_t i=0;i<25;i++)
		{
			address-=16;
			if(address<=FLASH_SENSOR_DATA_START_ADDR)
			{
				address=FLASH_SENSOR_DATA_END_ADDR;
			}
			ppm_group[i]=400;
		}
		read_data_on_flash_buff_last_sets_data(1,address,25);
		
		uint16_t max_data=array_max(ppm_group,25);
		if(max_data<700)
		  max_data=700;
		else
		{
			if(((max_data%300)!=0)&&(max_data<9900))
			{
				max_data=((max_data/300)+1)*300;
			}
		}
		
		for(uint8_t x=0;x<25;x++)
		{
			yy=(ppm_group[x]-400)/((float)(max_data-400)/80.0);
			if(yy>80)
				yy=80;
			Paint_DrawRectangle(55+x*4, (169-yy), 57+x*4, 169, BLACK, DRAW_FILL_FULL, DOT_PIXEL_1X1);
		}	

		if(max_data>=10000)
		{
			Paint_DrawString_EN(5, 89, "9",' ', &Font14, WHITE, BLACK);
			Paint_DrawString_EN(15, 89,"9",' ', &Font14, WHITE, BLACK);
			Paint_DrawString_EN(25, 89,"9",' ', &Font14, WHITE, BLACK);
			Paint_DrawString_EN(35, 89,"9",' ', &Font14, WHITE, BLACK);
		}
		else
		{
			memset(str,0,sizeof(str));
			sprintf(str,"%d",max_data/1000);
			if((max_data/1000)!=0)
				Paint_DrawString_EN(5, 89, str,' ', &Font14, WHITE, BLACK);
			memset(str,0,sizeof(str));
			sprintf(str,"%d",max_data/100%10);
			Paint_DrawString_EN(15, 89,str,' ', &Font14, WHITE, BLACK);
			Paint_DrawString_EN(25, 89,"0",' ', &Font14, WHITE, BLACK);
			Paint_DrawString_EN(35, 89,"0",' ', &Font14, WHITE, BLACK);
		}

		memset(str,0,sizeof(str));
		sprintf(str,"%d",((max_data-400)/2+400)/1000);
		if((((max_data-400)/2+400)/1000)!=0)
			Paint_DrawString_EN(5, 122, str,' ', &Font14, WHITE, BLACK);
		memset(str,0,sizeof(str));
		sprintf(str,"%d",((max_data-400)/2+400)/100%10);
		Paint_DrawString_EN(15, 122,str,' ', &Font14, WHITE, BLACK);
		memset(str,0,sizeof(str));
		sprintf(str,"%d",((max_data-400)/2+400)/10%10);
		Paint_DrawString_EN(25, 122,str,' ', &Font14, WHITE, BLACK);
		Paint_DrawString_EN(35, 122,"0",' ', &Font14, WHITE, BLACK);
		
		Paint_DrawString_EN(15, 156,"4",' ', &Font14, WHITE, BLACK);
		Paint_DrawString_EN(25, 156,"0",' ', &Font14, WHITE, BLACK);
		Paint_DrawString_EN(35, 156,"0",' ', &Font14, WHITE, BLACK);
		Paint_DrawRectangle(50, 89, 53, 169, BLACK, DRAW_FILL_FULL, DOT_PIXEL_1X1);
		Paint_DrawRectangle(50, 169, 158, 172, BLACK, DRAW_FILL_FULL, DOT_PIXEL_1X1);
		Paint_DrawRectangle(155, 89, 158, 169, BLACK, DRAW_FILL_FULL, DOT_PIXEL_1X1);
		
		EPD_WhiteScreen_ALL_Fast(BW_Image);
		
		EPD_DeepSleep();
		k_sleep(K_MSEC(2000));
		nrfx_wdt_channel_feed(&wdt, wdt_channel_id);		
	}
}

void display_freq(char *str1,char *str2)
{
	char screen_data[50];	
	  if(nb.lte_connect!=success)
		{
			display_number_freq++;
			if(display_number_freq>9)
			{
				EPD_GPIO_Init();
				Paint_NewImage(BW_Image, EPD_WIDTH, EPD_HEIGHT, 90, WHITE); 
				EPD_HW_Init_GUI();
				Paint_SelectImage(BW_Image);
				Paint_Clear(WHITE);
				EPD_HW_Init_Fast();
				memcpy(BW_Image,gImage_3,5808);						
				memset(screen_data,0,sizeof(screen_data));
				Paint_DrawString_EN(5, 8, "Device:"firmware_title AT_VERSION_STRING,' ', &Font12, WHITE, BLACK);		
				if(sys.protocol == UDP_PRO)
					Paint_DrawString_EN(230, 8, "UDP",' ', &Font12, WHITE, BLACK);	
				else if(sys.protocol == MQTT_PRO)
					Paint_DrawString_EN(230, 8, "MQTT",' ', &Font12, WHITE, BLACK);	
				else if(sys.protocol == TCP_PRO)
					Paint_DrawString_EN(230, 8, "TCP",' ', &Font12, WHITE, BLACK);	

				sprintf(screen_data,"IMEI:%s",nb.imei);
				Paint_DrawString_EN(5, 28, (const char*)screen_data,' ', &Font12, WHITE, BLACK);	
				sprintf(screen_data,"IMSI:%s",nb.imsi);
				Paint_DrawString_EN(5, 48, (const char*)screen_data,' ', &Font12, WHITE, BLACK);			
				EPD_SetRAMValue_BaseMap(BW_Image);		
				EPD_DeepSleep();
				display_number_freq=1;
			}

			EPD_GPIO_Init();
			
			uint8_t xxx=0,yyy=0;
			memset(screen_data,0,sizeof(screen_data));
			sprintf(screen_data,"%d,%d",str1,str2);
			yyy=(display_number_freq-1)/3;
			xxx=(display_number_freq-1)%3;
			Paint_DrawString_EN(10+80*xxx, 66+22*yyy, screen_data,' ', &Font12, WHITE, BLACK);
	 
			EPD_Dis_Part_RAM(0,0,BW_Image,176,264);
			
			EPD_DeepSleep();
			k_sleep(K_MSEC(2000));	
			nrfx_wdt_channel_feed(&wdt, wdt_channel_id);
		}
}