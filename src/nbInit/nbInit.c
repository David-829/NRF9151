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
#include "bme280/bme280.h"
#include "payload.h"
#include <hal/nrf_gpio.h>

uint8_t current_firmware_ver=0;
extern uint8_t product_id_read_in_flash;
extern uint8_t firmware_ver_read_in_flash;
extern uint8_t mcu_pwd[8]; 
extern uint8_t fota_url[200]; 
extern char record_log[512];
extern uint8_t compen[28];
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
static struct mqtt_client client;
static struct pollfd fds;
uint32_t connect_attempt = 0;
bool is_sht41_sensor=0;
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
    BME280_init();	

	uint8_t error_flag=0;
	uint32_t serial_number = 0;	
	TMP117_I2C_GPIO_MODE_Config();
	sht4x_init(SHT41_I2C_ADDR_44);
	sht4x_soft_reset();
    k_sleep(K_MSEC(20));
    error_flag=sht4x_serial_number(&serial_number);
	 if((serial_number!=0)&&(error_flag==NO_ERROR))
	 {
		 is_sht41_sensor=1;
	 }
	 else
	 {
		 k_sleep(K_MSEC(20));
		 error_flag=sht4x_serial_number(&serial_number);
		 if((serial_number!=0)&&(error_flag==NO_ERROR))
		 {
			 is_sht41_sensor=1;
		 }		 
	 }

	ndir_off();
	uart_IoInit(0);		 
	return 0;
}

void watch_bme280_co2(uint8_t flag1,uint8_t flag2)
{
  if((bme280tempMIN!=bme280tempMAX)&&(flag1==0))
  {
		float bme_comp=0;
		if(is_sht41_sensor==1)
		{
			sht4x_data_t get_sht4x_data;
			sht4x_get_data(&get_sht4x_data);				
			bme_comp=get_sht4x_data.temp_sht;
			
			if(sys.downlink_debug==1)
			{
				printk("\r\ntemperature: %.2f\r\n",bme_comp);
			}			
		}
		else
		{
			bme280_reading_data data;
			BME280_readdate(&data,1,0,0);		
			bme_comp=data.temperature;
			
			if(sys.downlink_debug==1)
			{
				printk("\r\ntemperature: %.1f\r\n",bme_comp);
			}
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
		bme280_reading_data data;
		BME280_readdate(&data,1,0,1);
		co2_comp=co2_sensor_send(data.pressure);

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
				uart_IoInit(1);
				ndir_on();
				k_sleep(K_MSEC(50));							
				swtich_ABC_cal();
				ndir_off();  
				uart_IoInit(0);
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
				uart_IoInit(1);
				ndir_on();
				k_sleep(K_MSEC(50));								
				value=calibration_mode(status,ppm_co2);
				ndir_off(); 
				uart_IoInit(0);	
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