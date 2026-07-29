#include "nbInit.h"
#include "flash/flash_eraseprogram.h"
#include "at/at_command.h"
#include "slm_at_host.h"
#include <zephyr/net/mqtt.h>
#include <zephyr/net/socket.h>
#include <zephyr/drivers/i2c.h>
#include "sht31/sht31.h"
#include "DS18B20/DS18B20.h"
#include "payload.h"
#include <hal/nrf_gpio.h>
#include "I2C_A/I2C_A.h"
#include "ult/ult.h"
#include "TMP117_I2C/TMP117_I2C.h"
#include "weight/weight.h"
#include <zephyr/drivers/gpio.h>

uint8_t current_firmware_ver=0;
extern uint8_t product_id_read_in_flash;
extern uint8_t firmware_ver_read_in_flash;
extern uint8_t mcu_pwd[8]; 
extern uint8_t fota_url[200]; 
extern char record_log[512];
uint8_t sensor_flags=0;
uint8_t at_downlink_flag=0;
uint8_t downlink_check_event=0;
uint8_t received_dwonlink_flags=0;
uint8_t pro_no_confirm = 0;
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
extern void EX_GPIO_Init(uint8_t state);
extern void EX_GPIO_Init_pa4(uint8_t state);
extern void EX_GPIO_Init_pa8(uint8_t state);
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
extern struct k_work_delayable Ext_interrupt_work;
extern struct k_work_delayable gps_work;
extern struct k_work_delayable ReleaseTimer;
extern struct k_work_delayable ble_sleep_work;
extern struct k_work_delayable Reset_work;
extern struct k_timer Ondebug_timer;
uint32_t first_record_timestamp,end_record_timestamp,record_timestamp_value,packet_record_timestamp=0;
bool retransmission_send=0;
K_SEM_DEFINE(mqtt_connect_sem, 0, 1);
static const struct device *gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));
bool bh1750flags=0;
bool tmp117_connect_status;
uint8_t i2c_flags=0;
uint8_t mode2_flag=0;

uint8_t BSP_sensor_Init(void)
{
	if((sys.mod==1)||(sys.mod==3)||(sys.mod==8))
	{	
		SHT3X_Init(0x44); 
		if(check_sht31_connect() == 1)
		{
			sensor_flags=1;
			i2c_flags=1;
			printk("Detected SHT3x sensor\r\n");
		}
		if(i2c_flags==0)
		{
			uint16_t luxtemp;
			luxtemp=bh1750_read();
			if(luxtemp!=0)
			{
				sensor_flags=1;
				i2c_flags=2;				
				printk("\n\rUse Sensor is BH1750\r\n");	
				k_sleep(K_MSEC(20));				 
			}
		}	
		if(i2c_flags==0)
		{
			printf("No I2C device detected\r\n");
		}
		I2C_GPIO_MODE_ANALOG();	
	}
	else if(sys.mod==2)
	{
		gpio_pin_set(gpio_dev, CONFIG_Power_5v_Pin, 0);
		k_sleep(K_MSEC(500));
		I2C_GPIO_MODE_Config();
		if(waitbusy(2)<999)
		{	
			mode2_flag=1;	
			printk("Use Sensor is LIDAR_Lite_v3HP\r\n");
			k_sleep(K_MSEC(20));
		}			
		I2C_GPIO_MODE_ANALOG();
         
		if(mode2_flag==0)
		{
			if(check_ult_connect()==1)
			{
				mode2_flag=2;
			}	
				else
				{	
					printf("No distance measurement device detected\r\n");	
					k_sleep(K_MSEC(20));					
				}					
		}	
		gpio_pin_set(gpio_dev, CONFIG_Power_5v_Pin, 1);	
	}
	else if(sys.mod==5)
	{
		gpio_pin_set(gpio_dev, CONFIG_Power_5v_Pin, 0);
		WEIGHT_SCK_Init();
		WEIGHT_DOUT_Init();
		Get_Maopi();
		k_sleep(K_MSEC(500));
		Get_Maopi();	
		WEIGHT_SCK_DeInit();
		WEIGHT_DOUT_DeInit();	
		gpio_pin_set(gpio_dev, CONFIG_Power_5v_Pin, 1);							
		printk("\n\rUse Sensor is HX711\r\n");	
		k_sleep(K_MSEC(20)); 
	}
	else if(sys.mod==9)
	{
		TMP117_I2C_GPIO_MODE_Config();
		get_tmp117_temp();		 
		if(tmp117_connect_status==1)
		{
			printk("\n\rUse Sensor is TMP117\r\n");	
			k_sleep(K_MSEC(20));		
		}			
	}	
	return 0;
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
	sys.mqtt_qos = 0; 
    sys.gps_tdc =24;
    sys.mod=1;
    sys.tdc = 1200;
    sys.inmod = 0;
	sys.inmod_pa4 = 0;
	sys.inmod_pa8 = 0;
    sys.protocol = UDP_PRO;
    sys.gnss_timer = 60;
	sys.catm1mode=1;
    sys.nbmode=1;
	sys.lte_prefer=0;
    sys.sfntime =300;	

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
	  k_timer_stop(&Ondebug_timer);	
	  k_work_cancel_delayable(&ble_sleep_work);
	  k_work_cancel_delayable(&Ext_interrupt_work);
	  k_work_cancel_delayable(&gps_work);
	  k_work_cancel_delayable(&data_transmission_work);
	  k_work_cancel_delayable(&find_timestamp1_on_flash_work);	
	  k_work_cancel_delayable(&Reset_work);	  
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
				NVIC_SystemReset();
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
		case 0x06:
			if(dataCom_len == 4)
			{
				sys.inmod = dataCom[1];
				sys.inmod_pa4 = dataCom[2];
				sys.inmod_pa8 = dataCom[3];
				EX_GPIO_Init(sys.inmod);
				EX_GPIO_Init_pa4(sys.inmod_pa4);
				EX_GPIO_Init_pa8(sys.inmod_pa8);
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
/* 		case 0x15:
			if(dataCom_len == 2)
			{
			 uint8_t aa;
			 aa=dataCom[1];	
	         if(aa<2)
	         {
		      sys.retransmission_flag=aa;
			 }
			}
			break;	 */							
		case 0x0B:
			if(dataCom_len == 5)
			{
				sensor.exit_count=( dataCom[1]<<24 |dataCom[2]<<16 |dataCom[3]<<8 | dataCom[4] );
			}
			break;
		case 0x0C:
			if(dataCom_len == 5)
			{
				sensor.exit_count_pa4=( dataCom[1]<<24 |dataCom[2]<<16 |dataCom[3]<<8 | dataCom[4] );
			}
			break;	
		case 0x0D:
			if(dataCom_len == 5)
			{
				sensor.exit_count_pa8=( dataCom[1]<<24 |dataCom[2]<<16 |dataCom[3]<<8 | dataCom[4] );
			}
			break;	
		case 0x0F:
			if(dataCom_len == 2)
			{
				sensor.count_mode=dataCom[1];	
			}
			break;					
/* 		case 0x31:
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
					break; */	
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