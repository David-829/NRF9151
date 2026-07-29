#include <zephyr/sys/printk.h>
#include <zephyr/kernel.h>
#include <stdio.h>
#include <string.h>
#include <nrf_errno.h>
#include "at_command.h"
#include "slm_at_host.h"
#include "stdlib.h"
#include "nbInit/nbInit.h"
#include "flash/flash_eraseprogram.h"
#include "payload.h"
extern uint8_t current_firmware_ver;
extern uint8_t mcu_pwd[8]; 
extern uint8_t fota_url[200]; 
uint8_t firmware_ver_read_in_flash=0;
uint8_t product_id_read_in_flash=0;
uint8_t write_pword_in_flash_status=0;
uint8_t abc_Calibration=0;
uint8_t fdrrun_flags=0;
static uint8_t  keep = 0;
extern uint8_t  sleep_status;
extern uint8_t compen[28];
extern uint8_t alarm_count1,alarm_count2;
extern bool alarm_count_flag1,alarm_count_flag2;
extern __IO bool ble_sleep_flags;
uint8_t Alarm_TDC;
int8_t gtm_mode;
int8_t bme280tempMIN,bme280tempMAX;
uint16_t co2tempMIN,co2tempMAX;
uint8_t  getsensorvalue_flag = 0;
extern uint8_t user_key_transmission(void);
extern void Ondebug_TimeoutEvent(void);
extern __IO uint32_t write_address;
extern struct k_work_delayable data_transmission_work;
extern struct k_work_delayable fota_upgrade_work;
extern struct k_work_delayable gps_work;
extern struct k_work_delayable ReleaseTimer;
extern struct k_work_delayable ble_sleep_work;
extern struct k_work_delayable Reset_work;
extern struct k_work_delayable alarm_detecite_work;
extern struct k_work_delayable Querysignal_work;
extern struct k_timer RetrievalTimer;
extern struct k_timer CalabcTimer;
extern struct k_timer alarm_exitTimer;
extern struct k_work_delayable find_timestamp1_on_flash_work;
extern struct k_timer OnCheckBLE_timer;
extern struct k_timer RetestnetworkTimer;
extern struct k_timer Ondebug_timer;

ATEerror_t ATInsPro(char* atdata)
{
	uint8_t i = 0;
	rtrim(atdata);
	//space_fun(atdata);
	if(strcmp(atdata,AT) == 0)
		return AT_OK;
	else if(strcmp(atdata,AT"?") == 0)
	{
		return at_que(atdata);
	}
	
	while(strstr(atdata,ATCommand[i].string) == NULL)
	{
		i++;
		if(i>(sizeof(ATCommand) / sizeof(struct ATCommand_s))-1)
		{
			return AT_ERROR;
		}
	}

	if(strstr(atdata,"=?"))
	{	
		 return ATCommand[i].get(atdata);
	}
	else if(strstr(atdata,"="))
	{
		atdata = strchr(atdata,'=');
		atdata += 1;
		ATEerror_t AT_State = ATCommand[i].set(atdata);
		if(AT_State == AT_OK)
		{
		   if(write_pword_in_flash_status==1)
		   {
             Flash_store_Pword();
			 write_pword_in_flash_status=0;
		   }else{
             Flash_Store_Config();
		   }
		}
		else
			return AT_State;
	}
	else if(strstr(atdata,"?"))
	{
		rsp_send("%s",ATCommand[i].help_string);
	}
	else 
	{
		ATCommand[i].run(atdata);
	}
	return AT_OK;
}

void space_fun(char *str)
{
	char *str_c=str;
	int i,j=0;
	for(i=0;str[i]!='\0';i++)
	{
		if(str[i]!=' ')
			str_c[j++]=str[i];
	}
	str_c[j]='\0';
	str=str_c;	
}

/************** 			AT			 **************/
ATEerror_t at_return_error(const char *param)
{
  return AT_ERROR;
}

ATEerror_t at_que(const char *param)
{
	rsp_send("\r\nAT+<CMD>?        : Help on <CMD>\r\n"
              "AT+<CMD>         : Run <CMD>\r\n"
              "AT+<CMD>=<value> : Set the value\r\n"
              "AT+<CMD>=?       : Get the value\r\n");
	for (int i = 0; i < (sizeof(ATCommand) / sizeof(struct ATCommand_s)); i++)
	{
		rsp_send("%s\r\n",ATCommand[i].help_string);
	}	
	
  return AT_OK;
}

/************** 			AT+MODEL			 **************/
ATEerror_t at_model_get(const char *param)
{
	if(keep)
		rsp_send(AT MODEL"=");

	rsp_send("%s,%s\r\n",firmware_title,AT_VERSION_STRING);	
	return AT_OK;
}

/************** 			ATZ			 **************/
ATEerror_t at_reset_run(const char *param)
{
    *((uint8_t *)(0x2003F000))=0x11;
    if((abc_Calibration==1)&&(fdrrun_flags==0))
    {
	  Flash_Store_Config();
      k_sleep(K_MSEC(100));		
    }  
    k_sleep(K_MSEC(100));
	NVIC_SystemReset();

  return AT_OK;
}

/************** 			AT+CFGMOD			 **************/
ATEerror_t at_mod_set(const char *param)
{
	uint8_t mod = atoi(param);
	if(mod == 1)
	{
	   rsp_send("\r\nDefault mode\r\n");
	}
	else
	{
		return AT_PARAM_ERROR;
	}

	sys.mod = mod;

  return AT_OK;
}

ATEerror_t at_mod_get(const char *param)
{
	if(keep)
		rsp_send("AT+CFGMOD=");
	rsp_send("%d\r\n",sys.mod);
	
  return AT_OK;
}

/************** 			AT+DEUI		 **************/
ATEerror_t at_deui_get(const char *param)
{
	if(keep)
		rsp_send(AT DEUI"=");
	rsp_send("%s\r\n",user.deui);
  return AT_OK;
}

ATEerror_t at_deui_set(const char *param)
{
	if(strlen(param) !=15 || hexDetection((char*)param) == 0)
	{
		return AT_PARAM_ERROR;
	}
	
	memset(user.deui,0,sizeof(user.deui));
	memcpy(user.deui,param,strlen(param));	
	
  return AT_OK;
}

/************** 			AT+FDR		 **************/
ATEerror_t at_fdr_run(const char *param)
{
  uint8_t status[1500]={0};
  memset(status, 0x00, 1500); 
  FLASH_erase_devices(FLASH_USER_START_ADDR_CONFIG,FLASH_PAGE_SIZE);
  FLASH_program(FLASH_USER_START_ADDR_CONFIG,status,1500); 
  fdrrun_flags=1;
  if((abc_Calibration==1)&&(fdrrun_flags==0))
  {
	Flash_Store_Config();
    k_sleep(K_MSEC(100));		
  }  
  k_sleep(K_MSEC(100));
  NVIC_SystemReset();
  return AT_OK;
}

/************** 			AT+TDC		 **************/
ATEerror_t at_tdc_get(const char *param)
{
	if(keep)
		rsp_send("AT+TDC=");
	rsp_send("%d\r\n",sys.tdc);
  return AT_OK;
}

ATEerror_t at_tdc_set(const char *param)
{
	uint32_t tdc = atoi(param);
	if(tdc>=10)
	{
	 sys.tdc = tdc;
	}
	else
	{
	 return AT_PARAM_ERROR;		
	}
  return AT_OK;
}

/************** 			AT+PWORD			 **************/
ATEerror_t at_pword_set(const char *param)
{
	if(strlen(param)>8)
	{		
		return AT_PARAM_ERROR;
	}
	
	if((strlen(param)==1) && param[0]=='0')
	{
		sys.pwd_flag=2;
	}
	else
	{
		sys.pwd_flag=1;
	}
	
	memset(sys.pwd,0,8);
	memcpy(sys.pwd,&param[0],strlen(param));
    write_pword_in_flash_status=1;

  return AT_OK;
}

ATEerror_t at_pword_get(const char *param)
{	
	if(keep)
		rsp_send("AT+PWORD=");

	rsp_send("%s\r\n",(char*)sys.pwd);
	return AT_OK;
}

/************** 			AT+CFG		 **************/
ATEerror_t at_cfg_run(const char *param)
{
	keep = 1;
	for (int i = 0; i < (sizeof(ATCommand) / sizeof(struct ATCommand_s)); i++)
	{
		ATCommand[i].get(param);
	}	
	keep = 0;
	
  return AT_OK;
}

/************** 			AT+APN		**************/
ATEerror_t at_apn_set(const char *param)
{
	if(strlen(param) >40)
	{
		return AT_PARAM_ERROR;
	}
	memset(user.apn,0,sizeof(user.apn));
	memcpy(user.apn,param,strlen(param));	
	return AT_OK;
}
ATEerror_t at_apn_get(const char *param)
{
	if(keep)
		rsp_send(AT APN"=");
	rsp_send("%s\r\n",user.apn);
	return AT_OK;
}

/************** 			AT+AUNAME		**************/
ATEerror_t at_apnuname_set(const char *param)
{
	if(strlen(param) >20)
	{
		return AT_PARAM_ERROR;
	}
	memset(user.apnusername,0,sizeof(user.apnusername));
	memcpy(user.apnusername,param,strlen(param));	
	return AT_OK;
}
ATEerror_t at_apnuname_get(const char *param)
{
	if(keep)
		rsp_send(AT AUNAME"=");
	rsp_send("%s\r\n",user.apnusername);
	return AT_OK;
}

/************** 			AT+APWD		**************/
ATEerror_t at_apnpwd_set(const char *param)
{
	if(strlen(param) >20)
	{
		return AT_PARAM_ERROR;
	}
	memset(user.apnpassword,0,sizeof(user.apnpassword));
	memcpy(user.apnpassword,param,strlen(param));	
	return AT_OK;
}
ATEerror_t at_apnpwd_get(const char *param)
{
	if(keep)
		rsp_send(AT APWD"=");
	rsp_send("%s\r\n",user.apnpassword);
	return AT_OK;
}

/************** 			AT+SERVADDR		 **************/
ATEerror_t at_servaddr_get(const char *param)
{
	if(keep)
		rsp_send("AT+SERVADDR=");
	rsp_send("%s,%d\r\n",user.add,user.add_port);
	if(strlen((char*)user.add_ip)!=0 && strstr((char*)user.add_ip,"NULL") == NULL)
		rsp_send("(%s)",user.add_ip);

	rsp_send("\r\n");
  return AT_OK;
}

ATEerror_t at_servaddr_set(const char *param)
{
  char* pos = strchr(param,',');	
  char ser[70]={0};
  if(strchr(param,',')==NULL)
  {
	rsp_send("NOTE:SERVADDR FORMAT ERROR\r\n");
    return AT_PARAM_ERROR; 
  }	
  if(strlen(param)>69)
  {
		return AT_PARAM_ERROR;
  }
    strncpy(ser, param, pos - param); 
	user.add_port =  atoi(strchr(param,',')+1);
	memset(user.add,0,sizeof(user.add));
	memcpy(user.add,ser,strlen(ser));	
  return AT_OK;
}

/************** 			AT+CLIENT		 **************/
ATEerror_t at_client_get(const char *param)
{
	if(keep)
		rsp_send(AT CLIENT"=");

	rsp_send("%s\r\n",user.client);
  return AT_OK;
}

ATEerror_t at_client_set(const char *param)
{
	if(strlen(param) >128)
	{
		return AT_PARAM_ERROR;
	}
	
	memset(user.client,0,sizeof(user.client));
	memcpy(user.client,param,strlen(param));
	
  return AT_OK;
}
/************** 			AT+UNAME		 **************/
ATEerror_t at_uname_get(const char *param)
{
	if(keep)
		rsp_send(AT UNAME"=");

	rsp_send("%s\r\n",user.uname);
	
  return AT_OK;
}

ATEerror_t at_uname_set(const char *param)
{
	if(strlen(param) >128)
	{
		return AT_PARAM_ERROR;
	}
	
	memset(user.uname,0,sizeof(user.uname));
	memcpy(user.uname,param,strlen(param));
	
  return AT_OK;
}
/************** 			AT+PWD		 **************/
ATEerror_t at_pwd_get(const char *param)
{
	if(keep)
		rsp_send("AT+PWD=");

	rsp_send("%s\r\n",user.pwd);
  return AT_OK;
}

ATEerror_t at_pwd_set(const char *param)
{
	if(strlen(param) >200)
	{
		return AT_PARAM_ERROR;
	}
	
	memset(user.pwd,0,sizeof(user.pwd));
	memcpy(user.pwd,param,strlen(param));
  return AT_OK;
}
/************** 			AT+PUBTOPIC		 **************/
ATEerror_t at_pubtopic_get(const char *param)
{
	if(keep)
		rsp_send(AT PUBTOPIC"=");

	rsp_send("%s\r\n",user.pubtopic);
  return AT_OK;
}

ATEerror_t at_pubtopic_set(const char *param)
{
	if(strlen(param) >128)
	{
		return AT_PARAM_ERROR;
	}
	
	memset(user.pubtopic,0,sizeof(user.pubtopic));
	memcpy(user.pubtopic,param,strlen(param));
  return AT_OK;
}
/************** 			AT+SUBTOPIC		 **************/
ATEerror_t at_subtopic_get(const char *param)
{
	if(keep)
		rsp_send(AT SUBTOPIC"=");

	rsp_send("%s\r\n",user.subtopic);
  return AT_OK;
}

ATEerror_t at_subtopic_set(const char *param)
{
	if(strlen(param) >128)
	{
		return AT_PARAM_ERROR;
	}
	
	memset(user.subtopic,0,sizeof(user.subtopic));
	memcpy(user.subtopic,param,strlen(param));
  return AT_OK;
}

/************** 			AT+5VT		 **************/
ATEerror_t at_5vt_get(const char *param)
{
	if(keep)
		rsp_send("AT+5VT=");
	rsp_send("%d\r\n",sys.power_time);
  return AT_OK;
}

ATEerror_t at_5vt_set(const char *param)
{
	uint16_t power_time = atoi(param);
	if(power_time > 0xFFFF)
	{
		return AT_PARAM_ERROR;
	}
	sys.power_time = power_time;
  return AT_OK;
}

/************** 			AT+PRO		 **************/
ATEerror_t at_pro_get(const char *param)
{
	if(keep)
		rsp_send(AT PRO"=");
	  rsp_send("%d,%d\r\n",sys.protocol,sys.platform);	

  return AT_OK;
}

ATEerror_t at_pro_set(const char *param)
{
	uint8_t protocol,platform;
	char *param_temp;
	param_temp=param;
   	param_temp[strlen(param)]='\0';
	
	if((tiny_sscanf(param_temp, "%d,%d", &protocol,&platform) != 2))
	{
		return AT_PARAM_ERROR;
	}	

	if(protocol != UDP_PRO && protocol != MQTT_PRO && protocol != TCP_PRO && strchr(param,',')==NULL)
	{
		return AT_PARAM_ERROR;
	}
  
	sys.protocol = protocol;
	sys.platform = platform;

    rsp_send("Attention:Take effect after ATZ\r\n");		
	
  return AT_OK;
}


/************** 			AT+RXDL		 **************/
ATEerror_t at_rxdl_set(const char *param)
{
	uint16_t rxdl = atoi(param);
	if(rxdl > 0xFFFF)
	{
		return AT_PARAM_ERROR;
	}
	sys.rxdl = rxdl;
  return AT_OK;
}
ATEerror_t at_rxdl_get(const char *param)
{
	if(keep)
		rsp_send(AT RXDL"=");
	rsp_send("%d\r\n",sys.rxdl);
  return AT_OK;
}


/************** 			AT+GETSENSORVALUE		 **************/
ATEerror_t at_getsensorvalue_set(const char *param)
{
	uint8_t getsensorvalue = atoi(param);
 
	if(getsensorvalue == 0 )
	{	
		getsensorvalue_flag=1;
		user_key_transmission();
		getsensorvalue_flag=0;
	}
	else if(getsensorvalue == 1)
	{	
		user_key_transmission();
	}
	else
	{
	return AT_PARAM_ERROR;
	}	

  return AT_OK;
}

/************** 			AT+DNSCFG		**************/
ATEerror_t at_dnscfg_get(const char *param)
{
	if(keep)
		rsp_send(AT DNSCFG"=");
	rsp_send("%s\r\n",user.dns_add);
	return AT_OK;
}

ATEerror_t at_dnscfg_set(const char *param)
{
	if(strlen(param) >40)
	{
		return AT_PARAM_ERROR;
	}
	memset(user.dns_add,0,sizeof(user.dns_add));
	memcpy(user.dns_add,param,strlen(param));		
	return AT_OK;
}

/************** 			AT+TLSMOD		 **************/
ATEerror_t at_tlsmod_get(const char *param)
{
	if(keep)
		rsp_send(AT TLSMOD"=");
	rsp_send("%d,%d\r\n",sys.tlsmod,sys.user_tag);	

  return AT_OK;
}

ATEerror_t at_tlsmod_set(const char *param)
{
	uint32_t tlsmod,tag;
	char *param_temp;
	param_temp=param;
   	param_temp[strlen(param)]='\0';
	if((tiny_sscanf(param_temp, "%d,%d", &tlsmod,&tag) != 2))
	{
		return AT_PARAM_ERROR;
	}

	if(tlsmod > 0x02 && strchr(param,',')==NULL)
	{
		return AT_PARAM_ERROR;
	}	

    if(tlsmod<2)
	{
	 sys.tlsmod = tlsmod;
	 sys.user_tag =tag;
	}
	else{
		return AT_PARAM_ERROR;		
	}	
	
  return AT_OK;
}

/************** 			AT+SLEEP		 **************/
ATEerror_t at_sleep_run(const char *param)
{
	int err;	
    *((uint8_t *)(0x2003F000))=0xA8;				
	sleep_status=2;
	nb.uplink_flag = no_status;
	k_timer_stop(&ReleaseTimer);
	k_timer_stop(&RetrievalTimer);
	k_timer_stop(&RetestnetworkTimer);
	k_timer_stop(&OnCheckBLE_timer);	
	k_timer_stop(&CalabcTimer);
	k_timer_stop(&alarm_exitTimer);
	k_timer_stop(&Ondebug_timer);
	k_work_cancel_delayable(&Querysignal_work);		
	k_work_cancel_delayable(&fota_upgrade_work);
	k_work_cancel_delayable(&gps_work);
    k_work_cancel_delayable(&data_transmission_work);
	k_work_cancel_delayable(&find_timestamp1_on_flash_work);
	k_work_cancel_delayable(&Reset_work);
	k_work_cancel_delayable(&alarm_detecite_work);
    k_work_cancel_delayable(&ble_sleep_work);
	ndir_off();
	display_status(2,0,0,0,0,0,0,0);
	k_sleep(K_MSEC(100));
	EPD_GPIO_DeInit();
	ble_sleep_flags=1;
	k_sleep(K_MSEC(500));				
	printk("AT+PWRM2\n");
	k_sleep(K_MSEC(100));	


	printk("Enter the shutdown module\n");
	err = slm_util_at_printf("AT#XSLEEP=2");
	if (err!=0) {
		printk("Failed to enter the shutdown module\n");
	}	

  return AT_OK;
}
/************** 			AT+MQOS		**************/
ATEerror_t at_mqos_get(const char *param)
{
	if(keep)
		rsp_send(AT MQOS"=");
	rsp_send("%d\r\n",sys.mqtt_qos);	
	return AT_OK;
}

ATEerror_t at_mqos_set(const char *param)
{
	uint8_t qos = atoi(param);
	if(qos > 2)
	{
		return AT_PARAM_ERROR;
	}
	sys.mqtt_qos = qos;
	return AT_OK;
}

/************** 			AT+GTIME		 **************/
ATEerror_t at_gtime_get(const char *param)
{
	if(keep)
		rsp_send("AT+GTIME=");
	rsp_send("%d\r\n",sys.gnss_timer);
  return AT_OK;
}

ATEerror_t at_gtime_set(const char *param)
{
	uint16_t tdc = atoi(param);
	if(tdc > 600 || tdc<10)
	{
		return AT_PARAM_ERROR;
	}
	sys.gnss_timer = tdc;
  return AT_OK;
}

/************** 			AT+QGPS		 **************/
ATEerror_t at_gps_get(const char *param)
{
	if(keep)
		rsp_send("AT+QGPS=");
	rsp_send("%d\r\n",sys.gps_flag);
  return AT_OK;
}

ATEerror_t at_gps_set(const char *param)
{
	uint8_t flag = atoi(param);
	if(flag > 1)
	{
		return AT_PARAM_ERROR;
	}
	sys.gps_flag = flag;
  return AT_OK;
}

/************** 			AT+QGTDC		 **************/
ATEerror_t at_gtdc_get(const char *param)
{
	if(keep)
		rsp_send("AT+QGTDC=");
	rsp_send("%d\r\n",sys.gps_tdc);
  return AT_OK;
}

ATEerror_t at_gtdc_set(const char *param)
{
	uint16_t gtdc = atoi(param);
	if(gtdc > 0xFFFF || gtdc<1)
	{
		return AT_PARAM_ERROR;
	}
	sys.gps_tdc = gtdc;
  return AT_OK;
}

/************** 			AT+IOTMOD		 **************/
ATEerror_t at_iotmod_get(const char *param)
{
	if(keep)
		rsp_send("AT+IOTMOD=");
	rsp_send("%d,%d,%d\r\n",sys.catm1mode,sys.nbmode,sys.lte_prefer);
  return AT_OK;
}

ATEerror_t at_iotmod_set(const char *param)
{
  uint8_t catm1,nb,per;	
	char *param_temp;
	param_temp=param;
   	param_temp[strlen(param)]='\0';

	if((tiny_sscanf(param_temp, "%d,%d,%d", &catm1,&nb,&per) != 3))
	{
		return AT_PARAM_ERROR;
	}

    if(catm1<2 && nb<2&& per<5 )
	{
	 sys.catm1mode = catm1;
	 sys.nbmode = nb;
	 sys.lte_prefer= per;
	}
	else{
		return AT_PARAM_ERROR;		
	}

  return AT_OK;
}


ATEerror_t at_PDTA_set(const char *param)
{
    uint16_t start_page,end_page;	
	char *param_temp;
	uint8_t status=0;
	param_temp=param;
   	param_temp[strlen(param)]='\0';

	if((tiny_sscanf(param_temp, "%d,%d", &start_page,&end_page) != 2))
	{
		return AT_PARAM_ERROR;
	}
	
	if(start_page==0||end_page==0||start_page>417||end_page>417)
	{
		return AT_PARAM_ERROR;
	}
	
	if(start_page<=end_page)
	{
		if(sleep_status==1)
		{
			status=read_data_on_flash_buff(start_page,end_page);
		}
		else
		{
				if( nb.uplink_flag == sending )
				{
					return AT_BUSY_ERROR;
				}
				else
				{
					  rsp_send("Stop Tx events when read sensor data\r");
				}
			
			 //TimerStop(&CheckBLETimesTimer);
			if(nb.first_flag == success)
	        {
	         k_work_cancel_delayable(&data_transmission_work);	
			}
			status=read_data_on_flash_buff(start_page,end_page);
	  }
	}
	else
		return AT_PARAM_ERROR;
	
	if(status==1)
	{
		status=0;
		
		if(sleep_status==0 && nb.first_flag == success)
		{			
			rsp_send("Start Tx events\r");
			k_work_schedule(&data_transmission_work, K_SECONDS(sys.tdc));				    
	    }
	}
	return AT_OK;
}

ATEerror_t at_PLDTA_set(const char *param)
{
	uint32_t address=0;
	uint8_t status=0;
	uint16_t num = atoi(param);	
	if(num==0||num>3328)
	{
		return AT_PARAM_ERROR;
	}
	
	address=write_address;
	
	for(uint16_t i=0;i<num;i++)
	{
		address-=16;
		if(address<=FLASH_SENSOR_DATA_START_ADDR)
		{
			address=FLASH_SENSOR_DATA_END_ADDR;
		}
	}
	
		if(sleep_status==1)
		{
			status=read_data_on_flash_buff_last_sets_data(0,address,num);
		}
		else
		{
				if( nb.uplink_flag == sending )
				{
					return AT_BUSY_ERROR;
				}
				else
				{
					  rsp_send("Stop Tx events when read sensor data\r");
				}
			
			 //TimerStop(&CheckBLETimesTimer);
			if(nb.first_flag == success)
	        {
			 k_work_cancel_delayable(&data_transmission_work);		
			}
			status=read_data_on_flash_buff_last_sets_data(0,address,num);;
	    }
		
	if(status==1)
	{
		status=0;
		
		if(sleep_status==0 && nb.first_flag == success)
		{
				  rsp_send("Start Tx events\r");				    	
				  k_work_schedule(&data_transmission_work, K_SECONDS(sys.tdc));
	  }
	}
	return AT_OK;
}

ATEerror_t at_CLRDTA_run(const char *param)
{
	if(sleep_status==0)
	{
			if( nb.uplink_flag == sending )
			{
				return AT_BUSY_ERROR;
			}
			else
			{
				rsp_send("Stop Tx events,Please wait for the erase to complete\r");
			}
    }
	
	rsp_send("Clear all stored sensor data...\r");
	
	//TimerStop(&CheckBLETimesTimer);
	if(nb.first_flag == success)
   {
	k_work_cancel_delayable(&data_transmission_work);
   }
	
	FLASH_erase_all_sensor_data_storage(FLASH_SENSOR_DATA_START_ADDR);
	write_address=FLASH_SENSOR_DATA_START_ADDR;
	k_sleep(K_MSEC(1000));
	
		if(sleep_status==0 && nb.first_flag == success)
		{
		  rsp_send("Start Tx events\r");	
		  k_work_schedule(&data_transmission_work, K_SECONDS(sys.tdc));	
	  }
	
	return AT_OK;
}

/************** 			AT+UDPMOD		 **************/
ATEerror_t at_udpmod_get(const char *param)
{
	if(keep)
		rsp_send("AT+UDPMOD=");
	rsp_send("%d\r\n",sys.udpmode);
  return AT_OK;
}

ATEerror_t at_udpmod_set(const char *param)
{
	uint8_t mode = atoi(param);
	if(mode > 2)
	{
		return AT_PARAM_ERROR;
	}
	sys.udpmode = mode;

  return AT_OK;
}

/************** 			AT+SFNT		 **************/
ATEerror_t at_sfnt_get(const char *param)
{
	if(keep)
		rsp_send("AT+SFNT=");
	rsp_send("%d\r\n",sys.sfntime);
  return AT_OK;
}

ATEerror_t at_sfnt_set(const char *param)
{
	uint16_t time = atoi(param);
	if(time < 1)
	{
		return AT_PARAM_ERROR;
	}
	sys.sfntime = time;

  return AT_OK;
}

/************** 			AT+REDPT		 **************/
ATEerror_t at_redpt_get(const char *param)
{
	if(keep)
		rsp_send("AT+REDPT=");
	rsp_send("%d\r\n",sys.retransmission_flag);
  return AT_OK;
}

ATEerror_t at_redpt_set(const char *param)
{
	uint8_t tem = atoi(param);
	if(tem >1)
	{
		return AT_PARAM_ERROR;
	}
	sys.retransmission_flag = tem;
  return AT_OK;
}

/************** 			AT+DEBUG		 **************/
ATEerror_t at_debug_get(const char *param)
{
	if(keep)
		rsp_send("AT+DEBUG=");
	rsp_send("%d\r\n",sys.downlink_debug);
  return AT_OK;
}

ATEerror_t at_debug_set(const char *param)
{
	uint8_t tem = atoi(param);
	if(tem >1)
	{
		return AT_PARAM_ERROR;
	}

	if(nb.uplink_flag == no_status && tem==0)
	{
		sys.downlink_debug = 0;
		k_timer_stop(&Ondebug_timer);
	    rsp_send("Exit debugging mode,Serial port function disabled\r");			
		modem_entersleep();
	}
	else if(tem==1)
	{
		sys.downlink_debug = 1;
		rsp_send("Enter debugging mode\r");	
		k_timer_stop(&Ondebug_timer);
		k_timer_init(&Ondebug_timer, Ondebug_TimeoutEvent, NULL);
        k_timer_start(&Ondebug_timer, K_SECONDS(300), K_SECONDS(60));		
	}
	else
	{
		rsp_send("The device is busy...\r");	
	}

  return AT_OK;
}

/************** 			AT+QCOPS		 **************/
ATEerror_t at_cops_get(const char *param)
{
	if(keep)
		rsp_send("AT+QCOPS=");
	rsp_send("%s\r\n",user.operator_code);
	
  return AT_OK;
}

ATEerror_t at_cops_set(const char *param)
{
	if(strlen(param)>63)
	{
		return AT_PARAM_ERROR;
	}
	
	memset(user.operator_code,0,sizeof(user.operator_code));
	memcpy(user.operator_code,param,strlen(param));	
	
  return AT_OK;
}

/************** 			AT+CALMOD		 **************/
ATEerror_t at_calmode_get(const char *param)
{
	if(keep)
		rsp_send("AT+CALMOD=");
	rsp_send("%d\r\n",abc_Calibration);
  return AT_OK;
}

ATEerror_t at_calmode_set(const char *param)
{
	uint8_t tem = atoi(param);
	if(tem >1)
	{
		return AT_PARAM_ERROR;
	}
	abc_Calibration = tem;
	ndir_on();
	k_sleep(K_MSEC(50));							
	iic_swtich_ABC_cal();
	ndir_off(); 														
	if(abc_Calibration==0)
	{
	  k_timer_stop(&CalabcTimer);
	}	

  return AT_OK;
}

/************** 			AT+CALCMD		 **************/
ATEerror_t at_calcommand_set(const char *param)
{
    uint8_t status,value=0;
	uint16_t ppm_co2=400;
    uint8_t ptwo=0;	
	char *param_temp;
	param_temp=param;
   	param_temp[strlen(param)]='\0';

    if(strchr(param,',')!=NULL)
    {
      ptwo=1;
    }	
    if(ptwo==0)
	{
	   if((tiny_sscanf(param_temp, "%d", &status) != 1))
	  {
		return AT_PARAM_ERROR;
	  }
	}
	else
	{
	  if((tiny_sscanf(param_temp, "%d,%d", &status,&ppm_co2) != 2))
	  {
		return AT_PARAM_ERROR;
	  }
	}

	if(status<5)
	{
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

  return AT_OK;
}

/************** 			AT+TEMPALARM		 **************/
ATEerror_t at_tempalarm_set(const char *param)
{
    int8_t value1,value2;	
	char *param_temp;
	param_temp=param;
   	param_temp[strlen(param)]='\0';

	if((tiny_sscanf(param_temp, "%d,%d", &value1,&value2) != 2))
	{
		return AT_PARAM_ERROR;
	}

	if((value1<-40)||(value1>100)||(value2<-40)||(value2>100))
    {
		rsp_send("Alarm of temp must be -40 to 100\r\n");
		return AT_PARAM_ERROR;
    }
    else
    {
		bme280tempMIN=value1;
		bme280tempMAX=value2;					
		rsp_send("Attention:Take effect after ATZ\r\n");           
    }

  return AT_OK;	
}

ATEerror_t at_tempalarm_get(const char *param)
{
	if(keep)
		rsp_send("AT+TEMPALARM=");
	rsp_send("%d,%d\r\n",bme280tempMIN,bme280tempMAX);
  return AT_OK;			
}

/************** 			AT+CO2ALARM		 **************/
ATEerror_t at_co2alarm_set(const char *param)
{
    uint16_t value1=0,value2=0;	
	char *param_temp;
	param_temp=param;
   	param_temp[strlen(param)]='\0';

	if((tiny_sscanf(param_temp, "%d,%d", &value1,&value2) != 2))
	{
		return AT_PARAM_ERROR;
	}

	if((value1<=5000)&&(value2<=5000))
    {
		co2tempMIN=value1;
		co2tempMAX=value2;
		rsp_send("Attention:Take effect after ATZ\r\n");
    }
    else
    {				
		rsp_send("Alarm of co2 must be 0 to 5000after ATZ\r\n");  
		return AT_PARAM_ERROR;		         
    }

  return AT_OK;	
}

ATEerror_t at_co2alarm_get(const char *param)
{
	if(keep)
		rsp_send("AT+CO2ALARM=");
	rsp_send("%d,%d\r\n",co2tempMIN,co2tempMAX);
  return AT_OK;			
}

/************** 			AT+ATDC		 **************/
ATEerror_t at_atdc_get(const char *param)
{
	if(keep)
		rsp_send("AT+ATDC=");
	rsp_send("%d\r\n",Alarm_TDC);
  return AT_OK;
}

ATEerror_t at_atdc_set(const char *param)
{
	uint8_t tem = atoi(param);
	if(tem <1)
	{
		rsp_send("ATDC setting must be more than 1min\n\r");		
		return AT_PARAM_ERROR;
	}
	Alarm_TDC = tem;
	alarm_count1=0;
	alarm_count2=0;
    alarm_count_flag1=0;	
    alarm_count_flag2=0;	

  return AT_OK;
}

/************** 			AT+GETLOG		**************/
ATEerror_t at_getlog_run(const char *param)
{
	if(nb.uplink_flag == no_status)
	{
		k_work_cancel_delayable(&data_transmission_work);	
		rsp_send("Stop Tx events when read serial log\r");
		Serial_log_Print();
		k_work_schedule(&data_transmission_work, K_SECONDS(sys.tdc));
		rsp_send("Start Tx events\r");	
	}
	else
	{
		rsp_send("NB module is using RF function, unable to use this function...\r");		
	}
	return AT_OK;
}

ATEerror_t at_getlog_set(const char *param)
{
	uint8_t cdp = atoi(param);
	if(cdp == 0)
	{
		if(nb.uplink_flag == no_status)
		{
			k_work_cancel_delayable(&data_transmission_work);
			rsp_send("Stop Tx events,Please wait for the erase to complete\r");
			FLASH_erase_all_serial_log_storage(FLASH_USER_START_DATALOG);
			write_address=FLASH_USER_START_DATALOG;	
			k_work_schedule(&data_transmission_work, K_SECONDS(sys.tdc));
			rsp_send("Start Tx events\r");	
		}	
		else
		{
			rsp_send("NB module is using RF function, unable to use this function...\r");	
			return AT_BUSY_ERROR;		
		}		
	}
    else if(cdp == 1) 
	{
	 //Datalog_uplink=1;
	}		
	else
	{
		return AT_PARAM_ERROR;	
	}
	return AT_OK;
}


/************** 			AT+LDATA		**************/
ATEerror_t at_ldata_get(const char *param)
{
	if(keep)
		rsp_send("AT+LDATA=");
	rsp_send("%s\r\n",(strlen(sensor.data)==0)?"NULL":sensor.data);
	return AT_OK;
}

ATEerror_t at_upgrade_set(const char *param)
{
	  uint8_t STR[20]="AT#XFOTA=1,"; 
	  if(nb.lte_connect==success)
	  {
		nb.uplink_flag = upgrading;	
		memset(fota_url, 0, sizeof(fota_url));
		memcpy(fota_url,STR,strlen(STR));
		sprintf(fota_url+strlen(fota_url), "\"%s\"",param);
		rsp_send("FOTA upgrade in 10 seconds\r\n");
		k_timer_stop(&ReleaseTimer);
		k_timer_stop(&RetrievalTimer);
		k_timer_stop(&RetestnetworkTimer);	  
		k_timer_stop(&OnCheckBLE_timer);	
		k_timer_stop(&Ondebug_timer);	
		k_work_cancel_delayable(&ble_sleep_work);
		k_work_cancel_delayable(&gps_work);
		k_work_cancel_delayable(&data_transmission_work);
		k_work_cancel_delayable(&find_timestamp1_on_flash_work);	
		k_work_cancel_delayable(&Reset_work);	  
		k_work_schedule(&fota_upgrade_work,K_SECONDS(5));
		k_work_schedule(&Reset_work,K_SECONDS(600));	
	  }
	  else{
		rsp_send("Not connected to the network\r\n");		
	  }

  return AT_OK;
}
/************** 		Other		 **************/
char *rtrim(char* str)
{
	for(int i=0;i<strlen(str);i++)
	{
		if(str[i]=='\r' || str[i]=='\n')
			str[i] = 0;
	} 
	return str;
}

uint8_t hexDetection(char* str)
{
	for(int i=0;i<strlen(str);i++)
	{
		if(isxdigit(str[i]) == 0)
			return 0;
	}
	return 1;
}

void Flash_Store_Config(void)
{
	uint8_t store_config_in_flash[1500];
	memset(store_config_in_flash, 0x00, 1500);

	store_config_in_flash[0]=0x11;//FDR_status
	store_config_in_flash[1]=product_id;
	store_config_in_flash[2]=current_firmware_ver;
	store_config_in_flash[3]=sys.tdc>>16 & 0xFF;
	store_config_in_flash[4]=sys.tdc>>8 & 0xFF;
	store_config_in_flash[5]=sys.tdc & 0xFF;
	//store_config_in_flash[6]=sys.inmod;
	store_config_in_flash[7]=sys.protocol;
	store_config_in_flash[8]=sys.mod;
	store_config_in_flash[9]=sys.power_time>>8 & 0xFF;
	store_config_in_flash[10]=sys.power_time& 0xFF;
	store_config_in_flash[11]=sys.rxdl>>8 & 0xFF;
	store_config_in_flash[12]=sys.rxdl& 0xFF;
	store_config_in_flash[13]=sys.gps_tdc>>8 & 0xFF;
	store_config_in_flash[14]=sys.gps_tdc& 0xFF;
	store_config_in_flash[15]=sys.tlsmod;
	store_config_in_flash[16]=sys.retransmission_flag;
	store_config_in_flash[17]=sys.mqtt_qos;
	store_config_in_flash[18]=sys.platform;
	store_config_in_flash[19]=sys.gps_flag;
	store_config_in_flash[20]=sys.gnss_timer>>8 & 0xFF;
	store_config_in_flash[21]=sys.gnss_timer& 0xFF;
	//store_config_in_flash[22]=sys.clock_switch;
	//store_config_in_flash[23]=sys.strat_time>>8 & 0xFF;
	//store_config_in_flash[24]=sys.strat_time& 0xFF;
	//store_config_in_flash[25]=sys.tr_time;
	//store_config_in_flash[26]=sys.clock_noud;
	store_config_in_flash[27]=sys.catm1mode;
	store_config_in_flash[28]=sys.nbmode;	
	store_config_in_flash[29]=user.add_port>>8 & 0xFF;
	store_config_in_flash[30]=user.add_port;
	store_config_in_flash[31]=sys.udpmode;	
	store_config_in_flash[32]=sys.user_tag>>24 & 0xFF;	
	store_config_in_flash[33]=sys.user_tag>>16 & 0xFF;
	store_config_in_flash[34]=sys.user_tag>>8 & 0xFF;
	store_config_in_flash[35]=sys.user_tag & 0xFF;
	store_config_in_flash[36]=sys.sfntime>>8 & 0xFF;
	store_config_in_flash[37]=sys.sfntime& 0xFF;
 	store_config_in_flash[38]=abc_Calibration;
	store_config_in_flash[39]=compen[0];
	store_config_in_flash[40]=compen[1];
	store_config_in_flash[41]=compen[2];
	store_config_in_flash[42]=compen[3];
	store_config_in_flash[43]=compen[4];
	store_config_in_flash[44]=compen[5];
	store_config_in_flash[45]=compen[6];
	store_config_in_flash[46]=compen[7];
	store_config_in_flash[47]=compen[8];
	store_config_in_flash[48]=compen[9];
	store_config_in_flash[49]=compen[10];
	store_config_in_flash[50]=compen[11];
	store_config_in_flash[51]=compen[12];
	store_config_in_flash[52]=compen[13];
	store_config_in_flash[53]=compen[14];
	store_config_in_flash[54]=compen[15];
	store_config_in_flash[55]=compen[16];
	store_config_in_flash[56]=compen[17];
	store_config_in_flash[57]=compen[18];
	store_config_in_flash[58]=compen[19];
	store_config_in_flash[59]=compen[20];
	store_config_in_flash[60]=compen[21];
	store_config_in_flash[61]=compen[22];
	store_config_in_flash[62]=compen[23];
	store_config_in_flash[63]=compen[26];
	store_config_in_flash[64]=compen[27];
    store_config_in_flash[65]=bme280tempMIN;
	store_config_in_flash[66]=bme280tempMAX;
    store_config_in_flash[67]=co2tempMIN>>8 & 0xFF;
	store_config_in_flash[68]=co2tempMIN & 0xFF;
	store_config_in_flash[69]=co2tempMAX>>8 & 0xFF;
	store_config_in_flash[70]=co2tempMAX & 0xFF;
	store_config_in_flash[71]=Alarm_TDC;
	store_config_in_flash[72]=sys.lte_prefer;
 	store_config_in_flash[73]=nb.cert_status;
	
	for(uint8_t i=0;i<strlen((char*)user.deui);i++)
		store_config_in_flash[80+i]=user.deui[i];

	for(uint8_t i=0;i<strlen((char*)user.apn);i++)
		store_config_in_flash[95+i]=user.apn[i];
		
	for(uint8_t i=0;i<strlen((char*)user.add);i++)
		store_config_in_flash[135+i]=user.add[i];

	for(uint8_t i=0;i<strlen((char*)user.uname);i++)
		store_config_in_flash[205+i]=user.uname[i];

	for(uint8_t i=0;i<strlen((char*)user.pwd);i++)
		store_config_in_flash[335+i]=user.pwd[i];

	for(uint8_t i=0;i<strlen((char*)user.client);i++)
		store_config_in_flash[535+i]=user.client[i];

	for(uint8_t i=0;i<strlen((char*)user.pubtopic);i++)
		store_config_in_flash[665+i]=user.pubtopic[i];

	for(uint8_t i=0;i<strlen((char*)user.subtopic);i++)
		store_config_in_flash[795+i]=user.subtopic[i];

	for(uint8_t i=0;i<strlen((char*)user.dns_add);i++)
		store_config_in_flash[925+i]=user.dns_add[i];

	for(uint8_t i=0;i<strlen((char*)user.add_ip);i++)
		store_config_in_flash[965+i]=user.add_ip[i];

	for(uint8_t i=0;i<strlen((char*)user.operator_code);i++)
		store_config_in_flash[1015+i]=user.operator_code[i];

	for(uint8_t i=0;i<strlen((char*)user.apnusername);i++)
		store_config_in_flash[1080+i]=user.apnusername[i];

	for(uint8_t i=0;i<strlen((char*)user.apnpassword);i++)
		store_config_in_flash[1100+i]=user.apnpassword[i];

	FLASH_erase_devices(FLASH_USER_START_ADDR_CONFIG,FLASH_PAGE_SIZE);
	FLASH_program(FLASH_USER_START_ADDR_CONFIG,store_config_in_flash,1500);
}

void Flash_Read_Config(void)
{
	uint8_t read_config_in_flash[1500];

	for(int i=0;i<1500;i++)
	{
	  read_config_in_flash[i]=(*((uint8_t *) (FLASH_USER_START_ADDR_CONFIG + i)));
	}

	product_id_read_in_flash=read_config_in_flash[1];
	firmware_ver_read_in_flash=read_config_in_flash[2];
	sys.tdc=read_config_in_flash[3]<<16 |read_config_in_flash[4]<<8 | read_config_in_flash[5];
	//sys.inmod=read_config_in_flash[6];
	sys.protocol=read_config_in_flash[7];
	sys.mod=read_config_in_flash[8];
	sys.power_time=read_config_in_flash[9]<<8 | read_config_in_flash[10];	
	sys.rxdl=read_config_in_flash[11]<<8 | read_config_in_flash[12];	
	sys.gps_tdc=read_config_in_flash[13]<<8 | read_config_in_flash[14];			
	sys.tlsmod=read_config_in_flash[15];
	sys.retransmission_flag=read_config_in_flash[16];
	sys.mqtt_qos=read_config_in_flash[17];
	sys.platform=read_config_in_flash[18];
	sys.gps_flag=read_config_in_flash[19];
	sys.gnss_timer=read_config_in_flash[20]<<8 | read_config_in_flash[21];	
	//sys.clock_switch=read_config_in_flash[22];
	//sys.strat_time=read_config_in_flash[23]<<8 | read_config_in_flash[24];	
	//sys.tr_time=read_config_in_flash[25];
	//sys.clock_noud=read_config_in_flash[26];
	sys.catm1mode=read_config_in_flash[27];
	sys.nbmode=read_config_in_flash[28];
	user.add_port=read_config_in_flash[29]<<8 | read_config_in_flash[30];
	sys.udpmode=read_config_in_flash[31];
    sys.user_tag=read_config_in_flash[32]<<24 |read_config_in_flash[33]<<16 |read_config_in_flash[34]<<8 | read_config_in_flash[35];
    sys.sfntime=read_config_in_flash[36]<<8 | read_config_in_flash[37];	
	abc_Calibration=read_config_in_flash[38];

	compen[0]=read_config_in_flash[39];
	compen[1]=read_config_in_flash[40];
	compen[2]=read_config_in_flash[41];
	compen[3]=read_config_in_flash[42];
	compen[4]=read_config_in_flash[43];
	compen[5]=read_config_in_flash[44];
	compen[6]=read_config_in_flash[45];
	compen[7]=read_config_in_flash[46];
	compen[8]=read_config_in_flash[47];
	compen[9]=read_config_in_flash[48];
	compen[10]=read_config_in_flash[49];
	compen[11]=read_config_in_flash[50];
	compen[12]=read_config_in_flash[51];
	compen[13]=read_config_in_flash[52];
	compen[14]=read_config_in_flash[53];
	compen[15]=read_config_in_flash[54];
	compen[16]=read_config_in_flash[55];
	compen[17]=read_config_in_flash[56];
	compen[18]=read_config_in_flash[57];
	compen[19]=read_config_in_flash[58];
	compen[20]=read_config_in_flash[59];
	compen[21]=read_config_in_flash[60];
	compen[22]=read_config_in_flash[61];
	compen[23]=read_config_in_flash[62];
	compen[26]=read_config_in_flash[63];
	compen[27]=read_config_in_flash[64];
    bme280tempMIN=read_config_in_flash[65];
	bme280tempMAX=read_config_in_flash[66];
    co2tempMIN=read_config_in_flash[67]<<8 | read_config_in_flash[68];
	co2tempMAX=read_config_in_flash[69]<<8 | read_config_in_flash[70];
	Alarm_TDC=read_config_in_flash[71];
	sys.lte_prefer=read_config_in_flash[72];
    nb.cert_status=read_config_in_flash[73];
	
	for(uint8_t i=0;i<15;i++)
	{
		user.deui[i] = read_config_in_flash[80+i];
	}	
	if(strlen((char*)user.deui) == 0)
	{
		sprintf((char*)user.deui, "%s", nb.imei);
	}	

	for(uint8_t i=0;i<40;i++)
	{
		user.apn[i] = read_config_in_flash[95+i];

	}
	if(strlen((char*)user.apn) == 0)
	{
		sprintf((char*)user.apn, "%s", "NULL");
	}	
	
	for(uint8_t i=0;i<69;i++)
	{
		user.add[i] = read_config_in_flash[135+i];
	}
	if(strlen((char*)user.add) == 0)
	{
		sprintf((char*)user.add, "%s", "NULL");
	}

	for(uint8_t i=0;i<128;i++)
	{
		user.uname[i] = read_config_in_flash[205+i];
	}
	if(strlen((char*)user.uname) == 0)
	{
		sprintf((char*)user.uname, "%s", "NULL");
	}

	for(uint8_t i=0;i<200;i++)
	{
		user.pwd[i] = read_config_in_flash[335+i];
	}
	if(strlen((char*)user.pwd) == 0)
	{
		sprintf((char*)user.pwd, "%s", "NULL");
	}

	for(uint8_t i=0;i<128;i++)
	{
		user.client[i] = read_config_in_flash[535+i];
	}
	if(strlen((char*)user.client) == 0)
	{
		sprintf((char*)user.client, "%s", "NULL");
	}

	for(uint8_t i=0;i<128;i++)
	{
		user.pubtopic[i] = read_config_in_flash[665+i];
	}
	if(strlen((char*)user.pubtopic) == 0)
	{
		sprintf((char*)user.pubtopic, "%s", "NULL");
	}

	for(uint8_t i=0;i<128;i++)
	{
		user.subtopic[i] = read_config_in_flash[795+i];
	}
	if(strlen((char*)user.subtopic) == 0)
	{
		sprintf((char*)user.subtopic, "%s", "NULL");
	}

	for(uint8_t i=0;i<40;i++)
	{
		user.dns_add[i] = read_config_in_flash[925+i];
	}
	if(strlen((char*)user.dns_add) == 0)
	{
		sprintf((char*)user.dns_add, "%s", "\"8.8.8.8\",\"8.8.4.4\"");
	}

	for(uint8_t i=0;i<50;i++)
	{
		user.add_ip[i] = read_config_in_flash[965+i];
	}

	for(uint8_t i=0;i<63;i++)
	{
		user.operator_code[i] = read_config_in_flash[1015+i];
	}
	if(strlen((char*)user.operator_code) == 0)
	{
		sprintf((char*)user.operator_code, "%s", "NULL");
	}	

	for(uint8_t i=0;i<20;i++)
	{
		user.apnusername[i] = read_config_in_flash[1080+i];
	}
	if(strlen((char*)user.apnusername) == 0)
	{
		sprintf((char*)user.apnusername, "%s", "NULL");
	}		

	for(uint8_t i=0;i<20;i++)
	{
		user.apnpassword[i] = read_config_in_flash[1100+i];
	}
	if(strlen((char*)user.apnpassword) == 0)
	{
		sprintf((char*)user.apnpassword, "%s", "NULL");
	}	

	Flash_read_Pword();
}

void Flash_store_Pword(void)
{
	uint8_t store_pword_in_flash[128];
	memset(store_pword_in_flash, 0x00, 128);

	store_pword_in_flash[0]=sys.pwd[0];
	store_pword_in_flash[1]=sys.pwd[1];
	store_pword_in_flash[2]=sys.pwd[2];
	store_pword_in_flash[3]=sys.pwd[3];
	store_pword_in_flash[4]=sys.pwd[4];
	store_pword_in_flash[5]=sys.pwd[5];
	store_pword_in_flash[6]=sys.pwd[6];
	store_pword_in_flash[7]=sys.pwd[7];

	FLASH_erase_devices(FLASH_USER_Pword_CONFIG,FLASH_PAGE_SIZE);
	FLASH_program(FLASH_USER_Pword_CONFIG,store_pword_in_flash,128);     		
}

void Flash_read_Pword(void)
{
	uint8_t read_pword_in_flash[128];

	for(int i=0;i<128;i++)
	{
	  read_pword_in_flash[i]=(*((uint8_t *) (FLASH_USER_Pword_CONFIG + i)));
	}	

	sys.pwd[0]=read_pword_in_flash[0];
	sys.pwd[1]=read_pword_in_flash[1];
	sys.pwd[2]=read_pword_in_flash[2];
	sys.pwd[3]=read_pword_in_flash[3];
	sys.pwd[4]=read_pword_in_flash[4];
	sys.pwd[5]=read_pword_in_flash[5];
	sys.pwd[6]=read_pword_in_flash[6];
	sys.pwd[7]=read_pword_in_flash[7];	
}

uint8_t password_default(uint8_t* pawo)
{
	uint8_t retemp=1;
	uint8_t read_pword_in_flash[8];

	for(int i=0;i<8;i++)
	{
	  read_pword_in_flash[i]=(*((uint8_t *) (FLASH_USER_Pword_CONFIG + i)));
	}

	if( (read_pword_in_flash[0]==0xff)&&(read_pword_in_flash[1]==0xff)
		&&(read_pword_in_flash[2]==0xff)&&(read_pword_in_flash[3]==0xff)
	    &&(read_pword_in_flash[4]==0xff)&&(read_pword_in_flash[5]==0xff)
	    &&(read_pword_in_flash[6]==0xff)&&(read_pword_in_flash[7]==0xff))
	{
		retemp=0;
	}
	else
	{
		for(uint8_t i=0;i<8;i++)
		{
			pawo[i]=read_pword_in_flash[i];
		}
	}
	
	return retemp;
}