/*
 * Copyright (c) 2019 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */
#include <zephyr/logging/log.h>
#include <zephyr/logging/log_ctrl.h>
#include <zephyr/kernel.h>
#include <assert.h>
#include <stdio.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/drivers/gpio.h>
#include <string.h>
#include <nrf_modem.h>
#include <hal/nrf_gpio.h>
#include <hal/nrf_power.h>
#include <hal/nrf_regulators.h>
#include <modem/nrf_modem_lib.h>
#include <zephyr/dfu/mcuboot.h>
#include <dfu/dfu_target.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/drivers/clock_control.h>
#include <zephyr/drivers/clock_control/nrf_clock_control.h>
#include <net/fota_download.h>
#include "slm_at_host.h"
#include "slm_at_fota.h"
#include "slm_settings.h"
#include "slm_util.h"
#include <zephyr/sys/printk.h>
#include <zephyr/net/socket.h>
#include <modem/lte_lc.h>
#include <nrf_modem_at.h>
#include "nbInit/nbInit.h"
#include "time.h"
#include "flash/flash_eraseprogram.h"
#include "payload.h"
#include <hal/nrf_uarte.h>
#include "timer.h"
#include <date_time.h>
#include <nrfx_wdt.h>
static uint8_t sys_pwd[10]={0};
SYSTEM sys    = {.pwd=sys_pwd};
USER user={0};
uint8_t shut_flag=0;
NB nb = {.recieve_flag=0,.imei={0},.imsi={0},.singal=0};
uint8_t mcu_pwd[8]={0}; 
uint8_t fota_url[200]={0}; 
uint8_t downlink_timeout_flag=0;
uint8_t check_timestamp_downlink_flag=0;
uint8_t check_retrieval_status=0;
uint8_t retrieval_end=0;
uint8_t modem_error_num=0;
uint8_t OnPressButtonTimeout_status=0;
uint8_t  sleep_status = 0;
uint8_t user_key_duration=0;
uint8_t Retestnetworknum=0;
int64_t record_ms=0;
static uint8_t display_number_freq=0;
SysTime_t sysTimerecord = { 0 };
char record_log[512]={0};
extern uint8_t pro_no_confirm;
extern uint32_t first_record_timestamp,end_record_timestamp,record_timestamp_value,packet_record_timestamp;
extern bool retransmission_send;
extern int8_t SHT31tempMIN,SHT31tempMAX;
extern uint8_t SHT31humMIN,SHT31humMAX;
__IO uint32_t write_address;
__IO uint32_t write_log_address;
extern uint8_t  getsensorvalue_flag;
extern uint8_t sensor_flags;
struct k_work_delayable data_transmission_work;
struct k_work_delayable pword_timeout_work;
struct k_work_delayable downlink_timeout_work;
struct k_work_delayable find_timestamp1_on_flash_work;
struct k_work_delayable is_time_to_send_retrieval_data_work;
struct k_work_delayable gps_work;
struct k_work_delayable gps_off_work;
struct k_work_delayable Reset_work;
struct k_work_delayable Ext_interrupt_work;
struct k_work_delayable user_key_work;
struct k_work_delayable fota_upgrade_work;
struct k_work_delayable ble_sleep_work;
struct k_work_delayable Querysignal_work;
struct k_work_delayable alarm_work;
K_SEM_DEFINE(lte_connected_sem, 0, 1);
K_SEM_DEFINE(modem_shutdown_sem, 0, 1);
K_SEM_DEFINE(modem_gps_get_sem, 0, 1);
LOG_MODULE_REGISTER(slm, CONFIG_SLM_LOG_LEVEL);
__IO bool ble_sleep_flags=0;
uint8_t  alarm_flags = 0;
uint8_t press_button_times=0;//Press the button times in a row fast
static uint8_t bsp_sensor_data[16];
uint32_t timestamp1,timestamp2;
__IO uint32_t find_timestamp_addr;
uint32_t find_timestamp_addr_record;
void read_sensor_data(uint32_t timestamp,int bat,float value1,float value2,uint8_t trrig);
void watch_SHT(SENSOR* Sensor);
static void Reply_to_retrieval_request(SENSOR* Sensor);
#define SLM_WQ_STACK_SIZE	KB(4)
#define SLM_WQ_PRIORITY		K_LOWEST_APPLICATION_THREAD_PRIO
static K_THREAD_STACK_DEFINE(slm_wq_stack_area, SLM_WQ_STACK_SIZE);

#if POWER_PIN_IS_ENABLED
static struct gpio_callback gpio_cb;
#else
BUILD_ASSERT(!IS_ENABLED(CONFIG_SLM_START_SLEEP),
	"CONFIG_SLM_START_SLEEP requires CONFIG_SLM_POWER_PIN to be defined.");
#endif
static struct gpio_callback gpio_ext;
static struct k_work_delayable indicate_work;
static void lte_handler(const struct lte_lc_evt *const evt);
struct k_work_q slm_work_q;
/* Forward declarations */
void display_freq(uint8_t str1,uint8_t str2);
static void indicate_wk(struct k_work *work);
static void retrieval_event(struct k_work *work);
static void gps_work_fn(struct k_work *work);
static void gps_off_work_fn(struct k_work *work);
static void Reset_work_fn(struct k_work *work);
static void Ext_interrupt_work_fn(struct k_work *work);
static void fota_upgrade_work_fn(struct k_work *work);
static void ble_sleep_work_fn(struct k_work *work);
static void Querysignal_fn(struct k_work *work);
static void alarm_work_fn(struct k_work *work);
void modem_entersleep(void);
static void user_pin_wakeup(void);
static void user_key_work_fn(struct k_work *work);
void StartCheckBLE(void);
uint8_t user_key_transmission(void);
void OnCheckBLE_fn(struct k_timer *timer);
static void OnRetrievalTimeoutEvent( void );
static void ReleaseTimeoutEvent( void );
static void OnPressButtonTimeoutEvent(void);
static void OnWDT_TimeoutEvent(void);
static void OnRetestnetwork_TimeoutEvent(void);
void Ondebug_TimeoutEvent(void);
void lte_connect_Event(void);
void StartRetrieval(void);
NRF_MODEM_LIB_ON_INIT(lwm2m_init_hook, on_modem_lib_init, NULL);
NRF_MODEM_LIB_ON_DFU_RES(main_dfu_hook, on_modem_dfu_res, NULL);
void EX_GPIO_Init(uint8_t state);
struct k_timer OnWDT_timer;
struct k_timer OnCheckBLE_timer;
struct k_timer RetrievalTimer;
struct k_timer ReleaseTimer;
struct k_timer PressButtonTimeoutTimer;
struct k_timer PressButtonTimesLedTimer;
struct k_timer RetestnetworkTimer;
struct k_timer Ondebug_timer;
static nrfx_wdt_t wdt = NRFX_WDT_INSTANCE(0);
static nrfx_wdt_channel_id wdt_channel_id;
static void wdt_event_handler(nrf_wdt_event_t event_type, uint32_t requests, void *p_context);
void wdt_init(void);
unsigned char BW_Image[5808];


void StartCheckBLE(void)
{
  k_timer_init(&OnCheckBLE_timer, OnCheckBLE_fn, NULL);
  k_timer_start(&OnCheckBLE_timer, K_SECONDS(60), K_SECONDS(60));	
}

void OnCheckBLE_fn(struct k_timer *timer)
{
	if(gpio_pin_get(gpio_dev,CONFIG_DX_BT24_LINK_PIN)==1)
	{
        k_timer_start(&OnCheckBLE_timer, K_SECONDS(60), K_SECONDS(60));	 
	}
	else
	{
	   k_work_schedule(&ble_sleep_work,K_NO_WAIT);	
	}	
}

static void ble_sleep_work_fn(struct k_work *work)
{
		int err;
        err = wake_user_serial();
        if (err) {
		    LOG_ERR("Failed to power on uart: %d", err);
        } 
		k_timer_stop(&OnCheckBLE_timer);	
		k_sleep(K_MSEC(500));				
		printk("AT+PWRM2\n");
		k_sleep(K_MSEC(100));									
		ble_sleep_flags=1;	
		if( nb.uplink_flag == no_status&&sys.downlink_debug==0)
		{
		 modem_entersleep();
		}
}

void display_freq(uint8_t str1,uint8_t str2)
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
				Paint_DrawString_EN(5, 8, "Device:"firmware_title AT_VERSION_STRING, &Font12, WHITE, BLACK);		
				if(sys.protocol == UDP_PRO)
					Paint_DrawString_EN(230, 8, "UDP", &Font12, WHITE, BLACK);	
				else if(sys.protocol == MQTT_PRO)
					Paint_DrawString_EN(230, 8, "MQTT", &Font12, WHITE, BLACK);	
				else if(sys.protocol == TCP_PRO)
					Paint_DrawString_EN(230, 8, "TCP", &Font12, WHITE, BLACK);	

				sprintf(screen_data,"IMEI:%s",nb.imei);
				Paint_DrawString_EN(5, 28, (const char*)screen_data, &Font12, WHITE, BLACK);	
				sprintf(screen_data,"IMSI:%s",nb.imsi);
				Paint_DrawString_EN(5, 48, (const char*)screen_data, &Font12, WHITE, BLACK);			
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
			Paint_DrawString_EN(10+80*xxx, 66+22*yyy, screen_data, &Font12, WHITE, BLACK);
	 
			EPD_Dis_Part_RAM(0,0,BW_Image,176,264);
			
			EPD_DeepSleep();
			k_sleep(K_MSEC(2000));	
			nrfx_wdt_channel_feed(&wdt, wdt_channel_id);
		}
}


static void Querysignal_fn(struct k_work *work)
{
	int err; 		
	uint8_t peram1,peram2=0;
	err = slm_util_at_scanf("AT+CESQ", "+CESQ: 99,99,255,255,%d,%d", &peram1,&peram2);
	if (err <= 0) {
		printk("Failed to get Signal\r\n");
	}
	else
		printk("Signal Strength:%d,%d ",peram1,peram2);	

	display_freq(peram1,peram2);		
	err = slm_util_at_scanf("AT+CGATT?", "+CGATT: %d", &peram1);
	if (err <= 0) {
		printk("Failed to query the attached network\r\n");
	}
	else
		printk("Connect status:%d\r\n",peram1);				
	k_work_schedule(&Querysignal_work, K_SECONDS(10));			
	
	if(peram1==1)
	{
		lte_connect_Event();
	}	
}

static void alarm_work_fn(struct k_work *work)
{		
	if(sys.atdc!=0)
	{
		watch_SHT(&sensor);
		k_work_schedule(&alarm_work, K_SECONDS(sys.atdc*60));
	}			
}

void StartRetrieval(void)
{
    /* send everytime timer elapses */
	k_timer_init(&RetrievalTimer, OnRetrievalTimeoutEvent, NULL);
	OnRetrievalTimeoutEvent();
}

void lte_connect_Event(void)
{
	k_sem_give(&lte_connected_sem);
	nb.lte_connect=success;
}

static void wdt_event_handler(nrf_wdt_event_t event_type, uint32_t requests, void *p_context)
{

}

void wdt_init(void)
{
    nrfx_err_t err;
    nrfx_wdt_config_t config = NRFX_WDT_DEFAULT_CONFIG;
    nrfx_wdt_uninit(&wdt);
    err = nrfx_wdt_init(&wdt, &config, wdt_event_handler, NULL);

    err = nrfx_wdt_channel_alloc(&wdt, &wdt_channel_id);
    if (err != NRFX_SUCCESS) {
        return;
    }
    nrfx_wdt_enable(&wdt);
}

void OnWDT_TimeoutEvent(void)
{
  nrfx_wdt_channel_feed(&wdt, wdt_channel_id);
}

static void OnRetrievalTimeoutEvent( void )
{
	k_timer_stop(&RetrievalTimer);		
    k_work_schedule(&is_time_to_send_retrieval_data_work,K_NO_WAIT);			
}

static void ReleaseTimeoutEvent( void )
{
	check_timestamp_downlink_flag=0;	
	k_timer_stop(&ReleaseTimer);	
}

void Ondebug_TimeoutEvent( void )
{
	if(nb.uplink_flag == no_status && sys.downlink_debug==1)
	{
	    printk("Exit debugging mode,Serial port function disabled\r");
		sys.downlink_debug = 0;
		k_timer_stop(&Ondebug_timer);			
		modem_entersleep();
	}	
}

static void OnRetestnetwork_TimeoutEvent( void )
{
	Retestnetworknum++;
    if(nb.lte_connect==success)
   {
	 Retestnetworknum=0;
	 write_log_address=find_serial_log_addr(write_log_address);
	 write_log_address=store_serial_log_data(write_log_address,record_log); 	
	 k_timer_stop(&RetestnetworkTimer);	
	 k_work_cancel_delayable(&data_transmission_work);
	 k_work_schedule(&data_transmission_work, K_NO_WAIT);
   }
   if(Retestnetworknum>=18)
   {
	k_timer_stop(&RetestnetworkTimer);	
	Retestnetworknum=0;
	rsp_send("Search network failed, waiting for next data transmission\r\n");
	sprintf(record_log+strlen(record_log), "Search network failed, waiting for next data transmission\r\n");
	write_log_address=find_serial_log_addr(write_log_address);
	write_log_address=store_serial_log_data(write_log_address,record_log); 	
	if(sys.downlink_debug==0)	
	{
	 modem_entersleep();	
	}
   }
}

static void OnPressButtonTimeoutEvent(void)
{
	k_timer_stop(&PressButtonTimeoutTimer);
	OnPressButtonTimeout_status=0;
	press_button_times=0;
}

static void OnPressButtonTimesLedEvent(void)
{
	k_timer_stop(&PressButtonTimesLedTimer);
	gpio_pin_set(gpio_dev, LED_RED_PIN, 0);
	gpio_pin_set(gpio_dev, LED_GREEN_PIN, 0);
	gpio_pin_set(gpio_dev, LED_BLUE_PIN, 0);
}


void HW_GetUniqueId( void)
{
	char id[20];
	hw_id_get(id,sizeof(id));
	for(int i=10,j=0;i<16;i++,j++)
	{
	  mcu_pwd[j]=id[i];
	}
	printk("%s\r\n",mcu_pwd);	
	
}

static int GPIO_BLE_STATUS_Ioinit(void)
{
   int err; 	
   err = gpio_pin_configure(gpio_dev, CONFIG_DX_BT24_LINK_PIN, GPIO_INPUT);
	if (err) {
		LOG_ERR("Failed to configure GPIO pin P0.%d. (%d)", CONFIG_DX_BT24_LINK_PIN, err);
		return err;
	}

	return 0;
}

static void rename_ble(void)
{
   int err; 	
   err = gpio_pin_configure(gpio_dev, CONFIG_DX_BT24_RST_PIN, GPIO_OUTPUT_LOW);
	if (err) {
		LOG_ERR("Failed to configure GPIO pin P0.%d. (%d)", CONFIG_DX_BT24_RST_PIN, err);
	}
	
    gpio_pin_set(gpio_dev, CONFIG_DX_BT24_RST_PIN, 0);
	k_sleep(K_MSEC(300));
    gpio_pin_set(gpio_dev, CONFIG_DX_BT24_RST_PIN, 1);
		 
	k_sleep(K_MSEC(200));	
	
	printk("AT+NAME%s\n",user.deui);

	k_sleep(K_MSEC(50));	
		
    gpio_pin_set(gpio_dev, CONFIG_DX_BT24_RST_PIN, 0);
	k_sleep(K_MSEC(200));
    gpio_pin_set(gpio_dev, CONFIG_DX_BT24_RST_PIN, 1);
}

static void on_modem_lib_init(int ret, void *ctx)
{
	ARG_UNUSED(ctx);

	/** ret: Zero on success, a positive value @em nrf_modem_dfu when executing
	 *  Modem firmware updates, and negative errno on other failures.
	 */
	LOG_INF("lib_modem init: %d", ret);
}

#if defined(CONFIG_NRF_MODEM_LIB_ON_FAULT_APPLICATION_SPECIFIC)
static void on_modem_failure_shutdown(struct k_work *item);
static void on_modem_failure_reinit(struct k_work *item);

K_WORK_DELAYABLE_DEFINE(modem_failure_shutdown_work, on_modem_failure_shutdown);
K_WORK_DELAYABLE_DEFINE(modem_failure_reinit_work, on_modem_failure_reinit);

void nrf_modem_fault_handler(struct nrf_modem_fault_info *fault_info)
{
	rsp_send("\r\n#XMODEM: FAULT,0x%x,0x%x\r\n", fault_info->reason,
		fault_info->program_counter);
	/* For now we wait 10 ms to give the trace handler time to process trace data. */
	k_work_reschedule(&modem_failure_shutdown_work, K_MSEC(10));
}

static void on_modem_failure_shutdown(struct k_work *work)
{
	int ret = nrf_modem_lib_shutdown();

	ARG_UNUSED(work);
	rsp_send("\r\n#XMODEM: SHUTDOWN,%d\r\n", ret);
	k_work_reschedule(&modem_failure_reinit_work, K_MSEC(10));
}

static void on_modem_failure_reinit(struct k_work *work)
{
	int ret = nrf_modem_lib_init();

	ARG_UNUSED(work);
	rsp_send("\r\n#XMODEM: INIT,%d\r\n", ret);
}
#endif /* CONFIG_NRF_MODEM_LIB_ON_FAULT_APPLICATION_SPECIFIC */

static int ext_xtal_control(bool xtal_on)
{
	int err = 0;
#if defined(CONFIG_SLM_EXTERNAL_XTAL)
	static struct onoff_manager *clk_mgr;

	if (xtal_on) {
		struct onoff_client cli = {};

		/* request external XTAL for UART */
		clk_mgr = z_nrf_clock_control_get_onoff(CLOCK_CONTROL_NRF_SUBSYS_HF);
		sys_notify_init_spinwait(&cli.notify);
		err = onoff_request(clk_mgr, &cli);
		if (err < 0) {
			LOG_ERR("Clock request failed: %d", err);
			return err;
		}
		while (sys_notify_fetch_result(&cli.notify, &err) < 0) {
			/*empty*/
		}
	} else {
		/* release external XTAL for UART */
		err = onoff_release(clk_mgr);
		if (err < 0) {
			LOG_ERR("Clock release failed: %d", err);
			return err;
		}
	}
#endif

	return err;
}

#if POWER_PIN_IS_ENABLED

static int configure_power_pin_interrupt(gpio_callback_handler_t handler, gpio_flags_t flags)
{
	int err;
	const gpio_pin_t pin = CONFIG_USERKEY_PIN;

	gpio_pin_interrupt_configure(gpio_dev, pin, GPIO_INT_DISABLE);

	err = gpio_pin_interrupt_configure(gpio_dev, pin, flags);
	if (err) {
		LOG_ERR("Failed to configure %s (0x%x) on power pin. (%d)",
			"interrupt", flags, err);
		return err;
	}

	gpio_init_callback(&gpio_cb, handler, BIT(pin));

	err = gpio_add_callback(gpio_dev, &gpio_cb);
	if (err) {
		LOG_ERR("Failed to configure %s (0x%x) on power pin. (%d)", "callback", flags, err);
		return err;
	}

	LOG_DBG("Configured interrupt (0x%x) on power pin (%u).", flags, pin);
	return 0;
}

static void power_pin_callback_poweroff(const struct device *, struct gpio_callback *, uint32_t)
{
	LOG_INF("Power off triggered.");
	slm_enter_sleep();
}

static void poweroff_interrupt_enabler(struct k_work *)
{
	configure_power_pin_interrupt(power_pin_callback_poweroff, GPIO_INT_EDGE_RISING);
}

#endif /* POWER_PIN_IS_ENABLED */

#if POWER_PIN_IS_ENABLED || INDICATE_PIN_IS_ENABLED

static int configure_gpio(gpio_pin_t pin, gpio_flags_t flags)
{
	const int err = gpio_pin_configure(gpio_dev, pin, flags);

	if (err) {
		LOG_ERR("Failed to configure GPIO pin P0.%d. (%d)", pin, err);
		return err;
	}

	return 0;
}
#endif

void watch_SHT(SENSOR* Sensor)
{
	sht31Data(&Sensor->temSHT,&Sensor->humSHT);  
	if(((SHT31humMIN!=SHT31humMAX)||(SHT31tempMIN!=SHT31tempMAX))&&(sensor_flags==1))
	{
		if((SHT31humMIN!=0)&&(SHT31humMAX!=0))
		{
			if(sensor.humSHT<=SHT31humMIN)
			{
				alarm_flags=1;	
			}
			else if(sensor.humSHT>=SHT31humMAX)
			{
				alarm_flags=1;	
			}
		}
		else if((SHT31humMIN!=0)&&(SHT31humMAX==0)&&(sensor.humSHT<=SHT31humMIN))
		{
			  alarm_flags=1;
		}
		else if((SHT31humMAX!=0)&&(SHT31humMIN==0)&&(sensor.humSHT>=SHT31humMAX))
		{
			  alarm_flags=1;
		}	

		if((SHT31tempMIN!=0)&&(SHT31tempMAX!=0))
		{
			if(sensor.temSHT <=SHT31tempMIN)
			{
				alarm_flags=1;	
			}
			else if(sensor.temSHT >=SHT31tempMAX)
			{
				alarm_flags=1;	
			}
		}
		else if((SHT31tempMIN!=0)&&(SHT31tempMAX==0)&&(sensor.temSHT <=SHT31tempMIN))
		{
			  alarm_flags=1;
		}
		else if((SHT31tempMAX!=0)&&(SHT31tempMIN==0)&&(sensor.temSHT >=SHT31tempMAX))
		{
			  alarm_flags=1;
		}			
	}
	
	if(alarm_flags==1 && nb.uplink_flag == no_status)
	{
		user_key_transmission();
	}		
}

static int init_gpios(void)
{
	if (!device_is_ready(gpio_dev)) {
		LOG_ERR("GPIO controller not ready");
		return -ENODEV;
	}

#if POWER_PIN_IS_ENABLED
	if (configure_gpio(CONFIG_USERKEY_PIN, GPIO_INPUT | GPIO_PULL_UP | GPIO_ACTIVE_LOW)) {
		return -1;
	}
#endif

#if INDICATE_PIN_IS_ENABLED
	if (configure_gpio(LED_GREEN_PIN, GPIO_OUTPUT_INACTIVE | GPIO_ACTIVE_HIGH)) {
		return -1;
	}

	if (configure_gpio(LED_RED_PIN, GPIO_OUTPUT_INACTIVE | GPIO_ACTIVE_HIGH)) {
		return -1;
	}

	if (configure_gpio(LED_BLUE_PIN, GPIO_OUTPUT_INACTIVE | GPIO_ACTIVE_HIGH)) {
		return -1;
	}
#endif

	if (configure_gpio(CONFIG_Power_5v_Pin, GPIO_OUTPUT_HIGH)) {
		return -1;
	}

	if (configure_gpio(buzzer_Pin, GPIO_OUTPUT_LOW)) {
		return -1;
	}	
	return 0;
}

int slm_indicate(void)
{
	int err = 0;

#if (INDICATE_PIN_IS_ENABLED)
/* 	if (k_work_delayable_is_pending(&indicate_work)) {
		return 0;
	} */
	LOG_DBG("Start indicating");
	if(sensor_flags==1)
	{
	 err = gpio_pin_set(gpio_dev, LED_BLUE_PIN, 1);
	}else{
	 err = gpio_pin_set(gpio_dev, LED_RED_PIN, 1);		
	}
/* 	if (err) {
		LOG_ERR("GPIO_0 set error: %d", err);
	} else {
		k_work_reschedule(&indicate_work, K_MSEC(CONFIG_SLM_INDICATE_TIME));
	} */
#endif
	return err;
}

static void indicate_stop(void)
{
#if (INDICATE_PIN_IS_ENABLED)
  if(sensor_flags==1)
  {
	  if (gpio_pin_set(gpio_dev, LED_BLUE_PIN, 0) != 0) {
		  LOG_WRN("GPIO_0 set error");
	}
	}else{
	  if (gpio_pin_set(gpio_dev, LED_RED_PIN, 0) != 0) {
		  LOG_WRN("GPIO_0 set error");
	}	
  }	
	LOG_DBG("Stop indicating");	
#endif
}

void modem_entersleep(void)
{
	int8_t err;
	nb.uplink_flag = no_status;	
	sleep_status=0;
	err = slm_util_at_printf("AT#XSLEEP=2");
	if (err) {
		LOG_ERR("The modem failed to enter sleep mode: %d", err);
		return err;
	}
}

static int EX_GPIO_interrupt_Init(gpio_callback_handler_t handler, gpio_flags_t flags)
{
	int err;
	const gpio_pin_t pin = CONFIG_Interrupt_Pin;

	gpio_pin_interrupt_configure(gpio_dev, pin, GPIO_INT_DISABLE);

	  err = gpio_pin_interrupt_configure(gpio_dev, pin, flags);
	  if (err) {
		LOG_ERR("Failed to configure %s (0x%x) on interrupt pin. (%d)",
			"interrupt", flags, err);
		return err;
	  }
	  gpio_init_callback(&gpio_ext, handler, BIT(pin));

	  err = gpio_add_callback(gpio_dev, &gpio_ext);
	  if (err) {
		 LOG_ERR("Failed to configure %s (0x%x) on interrupt pin. (%d)", "callback", flags, err);
		return err;
	  }
	  
	return 0;
}

void user_interrupt_event(const struct device *dev,struct gpio_callback *gpio_callback, uint32_t)
{
	int err;	
	 gpio_remove_callback(dev, gpio_callback);

		//if(sensor.count_mode==1)
		//	sensor.exit_count++;
		//else
		//{
			if(nb.lte_connect==success && nb.uplink_flag==no_status)
			{			
				sys.exit_flag=1;  
				err = wake_user_serial();
				if (err) {
					LOG_ERR("Failed to power on uart: %d", err);
				} 
				k_work_schedule(&Ext_interrupt_work,K_NO_WAIT);
			}
		//}
}

void EX_GPIO_Init(uint8_t state)
{
	if(state == 0)
	{
	 configure_gpio(CONFIG_Interrupt_Pin,  GPIO_DISCONNECTED );
	 EX_GPIO_interrupt_Init(user_interrupt_event,GPIO_INT_DISABLE);
	}
	else if(state == 1)
	{
	 configure_gpio(CONFIG_Interrupt_Pin,  GPIO_INPUT );
	 EX_GPIO_interrupt_Init(user_interrupt_event,GPIO_INT_EDGE_BOTH);
	}
	else if(state == 2)
	{
	 configure_gpio(CONFIG_Interrupt_Pin,  GPIO_INPUT );
	 EX_GPIO_interrupt_Init(user_interrupt_event,GPIO_INT_EDGE_FALLING);	
	}
	else if(state == 3)
    {
	 configure_gpio(CONFIG_Interrupt_Pin,  GPIO_INPUT );
	 EX_GPIO_interrupt_Init(user_interrupt_event,GPIO_INT_EDGE_RISING);	
	}
	
}

static void user_key_work_fn(struct k_work *work)
{
	    int err;
		int64_t start = k_uptime_get();		
		int64_t elapsed = 0;

		if(OnPressButtonTimeout_status==0)
		{
			OnPressButtonTimeout_status=1;
			k_timer_init(&PressButtonTimeoutTimer, OnPressButtonTimeoutEvent, NULL);
		    k_timer_start(&PressButtonTimeoutTimer, K_SECONDS(5), K_SECONDS(5));		
		}
				
        press_button_times++;

        gpio_pin_set(gpio_dev, LED_GREEN_PIN, 1);

		while(gpio_pin_get(gpio_dev,CONFIG_USERKEY_PIN)==1)
		{
			elapsed = k_uptime_get() - start;				
			if(elapsed >= 1000 && elapsed < 3000)//send
			{
			  if(nb.cert_status==0)
			 {
			  user_key_duration=1;	
			 }
			}			
			else if(elapsed>= 3000)//system reset,Activation Mode
			{ 
                 *((uint8_t *)(0x2003F000))=0x11;	
				 press_button_times=0;				
				 for(int i=0;i<10;i++)
				{
				   nrf_gpio_pin_toggle(LED_GREEN_PIN);
			       k_sleep(K_MSEC(100));
				} 
				user_key_duration=3;
				break;
			}			
        }
	    gpio_pin_set(gpio_dev, LED_GREEN_PIN, 0);	

		if(press_button_times==5)
		{
			press_button_times=0;
			if(nb.cert_status==0)
			{
			  user_key_duration=2;	
			}
		}	

		switch(user_key_duration)
		{
			case 1:
			{
			  press_button_times=0;	
			  user_key_duration=0;
              shut_flag=1;
              gpio_pin_set(gpio_dev, CONFIG_DX_BT24_RST_PIN, 0);
	          k_sleep(K_MSEC(200));
              gpio_pin_set(gpio_dev, CONFIG_DX_BT24_RST_PIN, 1);
              k_timer_start(&OnCheckBLE_timer, K_SECONDS(60), K_SECONDS(60));	 
			  ble_sleep_flags=0;
			  if(nb.lte_connect==success && nb.uplink_flag==no_status && sleep_status!=2)
	          {
				k_work_reschedule(&data_transmission_work,K_SECONDS(sys.tdc));	
				user_key_transmission();	
			  }
				break;
			}

			case 2://sleep
			{
              *((uint8_t *)(0x2003F000))=0xA8;				
			  sleep_status=2;
			  EX_GPIO_Init(0);	
			  nb.uplink_flag = no_status;
			  wake_user_serial();
			  k_timer_stop(&ReleaseTimer);
			  k_timer_stop(&RetrievalTimer);
			  k_timer_stop(&RetestnetworkTimer);
			  k_timer_stop(&OnCheckBLE_timer);	
			  k_timer_stop(&Ondebug_timer);	
			  k_work_cancel_delayable(&Querysignal_work);	
			  k_work_cancel_delayable(&fota_upgrade_work);
			  k_work_cancel_delayable(&Ext_interrupt_work);
			  k_work_cancel_delayable(&gps_work);
			  k_work_cancel_delayable(&data_transmission_work);
			  k_work_cancel_delayable(&find_timestamp1_on_flash_work);
			  k_work_cancel_delayable(&Reset_work);
              k_work_cancel_delayable(&ble_sleep_work);
		      k_work_cancel_delayable(&alarm_work);
		      EPD_GPIO_Init();
              Paint_NewImage(BW_Image, EPD_WIDTH, EPD_HEIGHT, 90, WHITE);
		      EPD_HW_Init_GUI();
		      Paint_SelectImage(BW_Image);
		      Paint_Clear(WHITE);
			  EPD_HW_Init_Fast();
              memcpy(BW_Image,dragino_Image_1,5808);
              Paint_DrawString_CN(214, 4, "1", &Font_status, WHITE, BLACK);
			  EPD_WhiteScreen_ALL_Fast(BW_Image);
		      EPD_DeepSleep();
              k_sleep(K_MSEC(2000));				  
	          ble_sleep_flags=1;			
	          printk("AT+PWRM2\n");
	          k_sleep(K_MSEC(100));

			  k_timer_init(&PressButtonTimesLedTimer, OnPressButtonTimesLedEvent, NULL);
			  gpio_pin_set(gpio_dev, LED_RED_PIN, 1);
			  k_timer_start(&PressButtonTimesLedTimer, K_SECONDS(5), K_SECONDS(5));	
			  printk("Enter the shutdown module\n");
			  err = slm_util_at_printf("AT#XSLEEP=2");
	          if (err!=0) {
		        printk("Failed to enter the shutdown module\n");
	          }				
								
				user_key_duration=0;					
				break;
			}
			
			case 3://system reset,Activation Mode
			{
				user_key_duration=0;
				if(nb.cert_status==1)
				{
				 nb.cert_status=0;	
				 rsp_send("Exit certificate input mode");
				 Flash_Store_Config();
				 k_sleep(K_MSEC(100));					 			
				}			
	            NVIC_SystemReset();	
				break;
			}
			
			default:
				break;
		}

		if(press_button_times>=1&&sleep_status!=2&&nb.uplink_flag==no_status&&nb.cert_status==0)
		{	
			sleep_status=!sleep_status;
			if(sleep_status==1)
			{
			 wake_user_serial();			 
			}
			else
			{
			 if(sys.downlink_debug==0)
			 {
			  modem_entersleep();
			 }
			 gpio_pin_set(gpio_dev, LED_RED_PIN, 1);
	         k_sleep(K_MSEC(100));
	         gpio_pin_set(gpio_dev, LED_RED_PIN, 0);
			}
		}			
}
#if POWER_PIN_IS_ENABLED

static void user_pin_wakeup(void)
{
	int err;
	LOG_INF("Resuming from idle.");
	if (k_work_delayable_is_pending(&indicate_work)) {
		k_work_cancel_delayable(&indicate_work);
		indicate_stop();
	}

	err = ext_xtal_control(true);
	if (err < 0) {
		LOG_WRN("Failed to enable ext XTAL: %d", err);
	}
	err = slm_at_host_power_on();
}

static void power_pin_callback_enable_poweroff(const struct device *dev,
					       struct gpio_callback *gpio_callback, uint32_t)
{
	 k_work_schedule(&user_key_work,K_NO_WAIT);
}

void slm_enter_idle(void)
{
	LOG_INF("Entering idle.");
	int err;

	err = ext_xtal_control(false);
	if (err < 0) {
		LOG_WRN("Failed to disable ext XTAL: %d", err);
	}
}

static void enter_sleep_no_uninit(void)
{
	LOG_INF("Entering sleep.");
	LOG_PANIC();
	nrf_gpio_cfg_sense_set(CONFIG_USERKEY_PIN, NRF_GPIO_PIN_SENSE_LOW);

	k_sleep(K_MSEC(100));

	nrf_regulators_system_off(NRF_REGULATORS_NS);
	assert(false);
}

void slm_enter_sleep(void)
{
	slm_at_host_uninit();

	/* Only power off the modem if it has not been put
	 * in flight mode to allow reducing NVM wear.
	 */
	if (!slm_is_modem_functional_mode(LTE_LC_FUNC_MODE_OFFLINE)) {
		slm_power_off_modem();
	}
	enter_sleep_no_uninit();
}

#endif /* POWER_PIN_IS_ENABLED */

void slm_enter_shutdown(void)
{
	LOG_INF("Entering shutdown.");

	/* De-configure GPIOs */
#if POWER_PIN_IS_ENABLED
	gpio_pin_interrupt_configure(gpio_dev, CONFIG_USERKEY_PIN, GPIO_INT_DISABLE);
	gpio_pin_configure(gpio_dev, CONFIG_USERKEY_PIN, GPIO_DISCONNECTED);
#endif
#if INDICATE_PIN_IS_ENABLED
	gpio_pin_configure(gpio_dev, LED_GREEN_PIN, GPIO_DISCONNECTED);
#endif

	k_sleep(K_MSEC(100));

	nrf_regulators_system_off(NRF_REGULATORS_NS);
	assert(false);
}

static void on_modem_dfu_res(int dfu_res, void *ctx)
{
	slm_fota_type = DFU_TARGET_IMAGE_TYPE_MODEM_DELTA;
	slm_fota_stage = FOTA_STAGE_COMPLETE;
	slm_fota_status = FOTA_STATUS_ERROR;
	slm_fota_info = dfu_res;

	switch (dfu_res) {
	case NRF_MODEM_DFU_RESULT_OK:
		LOG_INF("Modem update OK. Running new firmware.");
		slm_fota_status = FOTA_STATUS_OK;
		slm_fota_info = 0;
		break;
	case NRF_MODEM_DFU_RESULT_UUID_ERROR:
	case NRF_MODEM_DFU_RESULT_AUTH_ERROR:
		LOG_ERR("Modem update failed (0x%x). Running old firmware.", dfu_res);
		break;
	case NRF_MODEM_DFU_RESULT_HARDWARE_ERROR:
	case NRF_MODEM_DFU_RESULT_INTERNAL_ERROR:
		LOG_ERR("Fatal error (0x%x) encountered during modem update.", dfu_res);
		break;
	case NRF_MODEM_DFU_RESULT_VOLTAGE_LOW:
		LOG_ERR("Modem update postponed due to low voltage. "
			"Reset the modem once you have sufficient power.");
		slm_fota_stage = FOTA_STAGE_ACTIVATE;
		break;
	default:
		LOG_ERR("Unhandled nrf_modem DFU result code 0x%x.", dfu_res);
		break;
	}
}

static void check_app_fota_status(void)
{
	/** When a TEST image is swapped to primary partition and booted by MCUBOOT,
	 * the API mcuboot_swap_type() will return BOOT_SWAP_TYPE_REVERT. By this type
	 * MCUBOOT means that the TEST image is booted OK and, if it's not confirmed
	 * next, it'll be swapped back to secondary partition and original application
	 * image will be restored to the primary partition (so-called Revert).
	 */
	const int type = mcuboot_swap_type();

	switch (type) {
	/** Attempt to boot the contents of slot 0. */
	case BOOT_SWAP_TYPE_NONE:
		/* Normal reset, nothing happened, do nothing. */
		return;
	/** Swap to slot 1. Absent a confirm command, revert back on next boot. */
	case BOOT_SWAP_TYPE_TEST:
	/** Swap to slot 1, and permanently switch to booting its contents. */
	case BOOT_SWAP_TYPE_PERM:
	/** Swap failed because image to be run is not valid. */
	case BOOT_SWAP_TYPE_FAIL:
		slm_fota_status = FOTA_STATUS_ERROR;
		slm_fota_info = type;
		break;
	/** Swap back to alternate slot. A confirm changes this state to NONE. */
	case BOOT_SWAP_TYPE_REVERT:
		/* Happens on a successful application FOTA. */
		const int ret = boot_write_img_confirmed();

		slm_fota_info = ret;
		slm_fota_status = ret ? FOTA_STATUS_ERROR : FOTA_STATUS_OK;
		break;
	}
	slm_fota_type = DFU_TARGET_IMAGE_TYPE_MCUBOOT;
	slm_fota_stage = FOTA_STAGE_COMPLETE;
}

int lte_auto_connect(void)
{
	char screen_data[50];	
	int err = 0;
#if defined(CONFIG_SLM_AUTO_CONNECT)
	int ret;
	int n;
	int stat;

	struct network_config {
		/* Refer to AT command manual of %XSYSTEMMODE for system mode settings */
		int lte_m_support;     /* 0 ~ 1 */
		int nb_iot_support;    /* 0 ~ 1 */
		int gnss_support;      /* 0 ~ 1 */
		int lte_preference;    /* 0 ~ 4 */
		/* Refer to AT command manual of +CGDCONT and +CGAUTH for PDN configuration */
		bool pdp_config;       /* PDP context definition required or not */
		char *pdn_fam;         /* PDP type: "IP", "IPV6", "IPV4V6", "Non-IP" */
		char *pdn_apn;         /* Access point name */
		int pdn_auth;          /* PDN authentication protocol 0(None), 1(PAP), 2(CHAP) */
		char *pdn_username;    /* PDN connection authentication username */
		char *pdn_password;    /* PDN connection authentication password */
	};
	const struct network_config cfg = {
#include "slm_auto_connect.h"
	};
	LOG_INF("lte auto connect");
    
    printk("If you need a serial port configuration command, please run the AT+DEBUG=1 command to enable debug mode, which will be more convenient!\r");

	printk("The IMEI number is:%s\r\n",nb.imei);
	sprintf(record_log+strlen(record_log), "The IMEI number is:%s\r\n",nb.imei);
	ret = slm_util_at_scanf("AT+CEREG?", "+CEREG: %d,%d", &n, &stat);
	if (ret != 2 || (stat == 1 || stat == 5)) {
		return 0;
	}

	err = slm_util_at_printf("AT+COPS=0");
	if (err) {
		LOG_ERR("Failed to automatic operator selection: %d", err);
		return err;
	}
		
	err = slm_util_at_printf("AT%%XSYSTEMMODE=%d,%d,%d,%d", cfg.lte_m_support,
				  cfg.nb_iot_support, cfg.gnss_support, cfg.lte_preference);
	if (err) {
		LOG_ERR("Failed to configure system mode: %d", err);
		return err;
	}
	if (cfg.pdp_config) {
		err = slm_util_at_printf("AT+CGDCONT=0,%s,%s", cfg.pdn_fam, cfg.pdn_apn);
		if (err) {
			LOG_ERR("Failed to configure PDN: %d", err);
			return err;
		}
	}
	if (cfg.pdp_config && cfg.pdn_auth != 0) {
		err = slm_util_at_printf("AT+CGAUTH=0,%d,%s,%s", cfg.pdn_auth,
					  cfg.pdn_username, cfg.pdn_password);
		if (err) {
			LOG_ERR("Failed to configure AUTH: %d", err);
			return err;
		}
	}
	err = slm_util_at_printf("AT+CFUN=1");
	if (err) {
		LOG_ERR("Failed to turn on radio: %d", err);
		return err;
	}
	
    for(uint8_t i=0;i<5;i++)
	{
      k_sleep(K_MSEC(1000));

	  ret = slm_util_at_scanf("AT+CIMI", "%s", &nb.imsi);
	  if (ret <= 0) {
	      printk("Failed to read IMSI number\r\n");
		  sprintf(record_log+strlen(record_log), "Failed to read IMSI number\r\n");			  
		  nb.lte_connect=invalid;		
	  }
	  else{	
	   if(strstr((char*)nb.imsi,"ERROR") == NULL)
	  {
	   printk("The IMSI number is:%s\r\n",nb.imsi);
	   sprintf(record_log+strlen(record_log), "The IMSI number is:%s\r\n",nb.imsi);	
	   memset(user.ccid,0,sizeof(user.ccid));
	   memcpy(user.ccid,nb.imsi,15);
	   nb.lte_connect=0;	
	   break;
	  }
	  else
	  {
        nb.lte_connect=invalid;	
	    printk("Failed to read IMSI number\r\n");	
		sprintf(record_log+strlen(record_log), "Failed to read IMSI number\r\n");		
	  }		
	 } 		
	}	
	
	if(strstr((char*)user.operator_code,"NULL") == NULL)
	{
	  slm_util_at_printf("AT+COPS=1,2,\"%s\"", user.operator_code);
	}	
#endif /* CONFIG_SLM_AUTO_CONNECT */

	EPD_GPIO_Init();
    Paint_NewImage(BW_Image, EPD_WIDTH, EPD_HEIGHT, 90, WHITE); 
	EPD_HW_Init_GUI();
	Paint_SelectImage(BW_Image);
	Paint_Clear(WHITE);
	EPD_HW_Init_Fast();
    memcpy(BW_Image,gImage_3,5808);						
	memset(screen_data,0,sizeof(screen_data));
	Paint_DrawString_EN(5, 8, "Device:"firmware_title" "AT_VERSION_STRING, &Font12, WHITE, BLACK);		
	if(sys.protocol == UDP_PRO)
		Paint_DrawString_EN(230, 8, "UDP", &Font12, WHITE, BLACK);	
	else if(sys.protocol == MQTT_PRO)
		Paint_DrawString_EN(230, 8, "MQTT", &Font12, WHITE, BLACK);	
	else if(sys.protocol == TCP_PRO)
		Paint_DrawString_EN(230, 8, "TCP", &Font12, WHITE, BLACK);	

	sprintf(screen_data,"IMEI:%s",nb.imei);
	Paint_DrawString_EN(5, 28, (const char*)screen_data, &Font12, WHITE, BLACK);	
	if(nb.lte_connect==invalid)
	{
		Paint_DrawString_EN(5, 28, "Failed to read IMSI number", &Font12, WHITE, BLACK);
	}
	else
	{
		sprintf(screen_data,"IMSI:%s",nb.imsi);
		Paint_DrawString_EN(5, 48, (const char*)screen_data, &Font12, WHITE, BLACK);	
	}			
	EPD_SetRAMValue_BaseMap(BW_Image);		
	EPD_DeepSleep();
	k_sleep(K_MSEC(2000));

    nb.uplink_flag = search;
	return err;
}

int start_execute(void)
{
	int err;

	LOG_INF("Initializing modem library");
	const int ret = nrf_modem_lib_init();

	if (ret) {
		LOG_ERR("Modem library init failed, err: %d", ret);
		if (ret != -EAGAIN && ret != -EIO) {
			return ret;
		} else if (ret == -EIO) {
			LOG_ERR("Please program full modem firmware with the bootloader or "
				"external tools");
		}
	}

	LOG_INF("Serial LTE Modem");
	err = ext_xtal_control(true);
	if (err < 0) {
		LOG_ERR("Failed to enable ext XTAL: %d", err);
		return err;
	}
	err = slm_at_host_init();
	if (err) {
		LOG_ERR("Failed to init at_host: %d", err);
		return err;
	}

	err = configure_power_pin_interrupt(power_pin_callback_enable_poweroff,
					    GPIO_INT_EDGE_FALLING);
	if (err) {
		return err;
	}
	k_work_queue_start(&slm_work_q, slm_wq_stack_area,
			   K_THREAD_STACK_SIZEOF(slm_wq_stack_area),
			   SLM_WQ_PRIORITY, NULL);
   	   
    memset(record_log,0,sizeof(record_log));
	record_log[0] 	 = 0;
	record_log[1] 	 = 0;
	record_log[2] 	 = 0;
	record_log[3] 	 = 0;
	err = slm_util_at_scanf("AT+CGSN", "%s", &nb.imei);
	if (err <= 0) {
		printk("Failed to read IMEI number\r\n");
		sprintf(record_log+strlen(record_log), "Failed to read IMEI number\r\n");	
		return 0;
	}
	else{
		 		
	}			   

	return 0;
}

static void indicate_wk(struct k_work *work)
{
	ARG_UNUSED(work);

	indicate_stop();
}

static void retrieval_event(struct k_work *work)
{
	nb.uplink_flag = sending;
    Reply_to_retrieval_request(&sensor);
}

static void pword_timeout_work_fn(struct k_work *work)
{
	if(sys.pwd_flag==1)
	{
		sys.pwd_flag = 0;
	}
}

static void gps_work_fn(struct k_work *work)
{
  int err;	
  err = wake_user_serial();
  if (err) {
		LOG_ERR("Failed to power on uart: %d", err);
  }  

	date_time_now(&record_ms);
	sysTimerecord.Seconds=(uint32_t)(record_ms/1000);		   	   
    memset(record_log,0,sizeof(record_log));
	record_log[0] 	 = (sysTimerecord.Seconds>>24) & 0xFF;
	record_log[1] 	 = (sysTimerecord.Seconds>>16) & 0xFF;
	record_log[2] 	 = (sysTimerecord.Seconds>>8)  & 0xFF;
	record_log[3] 	 = (sysTimerecord.Seconds) & 0xFF;

  if(sys.gps_flag==1)
 {
   nb.uplink_flag = gps_locating;
   err = slm_util_at_printf("AT#XGPS=1,0,0,0");
   if (err) {
		printk("Failed to turn on GPS: %d\r\n", err);
		sprintf(record_log+strlen(record_log), "Failed to turn on GPS: %d\r\n", err);
	}else{
		printk("Successfully turn on GNSS,Fix Timeout:%ds\r\n",sys.gnss_timer);		
		sprintf(record_log+strlen(record_log), "Successfully turn on GNSS,Fix Timeout:%ds\r\n",sys.gnss_timer);	
		printk("Searching for location...\r\n");
		sprintf(record_log+strlen(record_log), "Searching for location...\r\n");
	}
   k_work_schedule(&gps_work,K_HOURS(sys.gps_tdc));		
   k_work_schedule(&gps_off_work,K_NO_WAIT);
 }
 else{
   k_work_cancel_delayable(&gps_work);
   k_work_cancel_delayable(&gps_off_work);  
	if(sys.downlink_debug==0)
	{
	modem_entersleep();
	}
   nb.uplink_flag = no_status;	    
 } 	  
}

static void gps_off_work_fn(struct k_work *work)
{
	
  int err;
  err =k_sem_take(&modem_gps_get_sem, K_SECONDS(sys.gnss_timer)); 
   if (err) {
        printk("Failed to obtain location information.\r\n");
		sprintf(record_log+strlen(record_log), "Failed to obtain location information.\r\n");
    } 

  err = slm_util_at_printf("AT#XGPS=0");
   if (err) {
		printk("Failed to turn off GPS: %d\r\n", err);
		sprintf(record_log+strlen(record_log), "Failed to turn off GPS: %d\r\n", err);
	}else{
		printk("Successfully turn off GNSS.\r\n");	
		sprintf(record_log+strlen(record_log), "Successfully turn off GNSS.\r\n");	
	  }
   write_log_address=find_serial_log_addr(write_log_address);
   write_log_address=store_serial_log_data(write_log_address,record_log); 		  	
   k_sleep(K_MSEC(100));
	if(sys.downlink_debug==0)
	{
	modem_entersleep();
	}
   nb.uplink_flag = no_status;			   
}

static void Reset_work_fn(struct k_work *work)
{
   NVIC_SystemReset();
}

static void Ext_interrupt_work_fn(struct k_work *work)
{
   user_key_transmission();
}

static void fota_upgrade_work_fn(struct k_work *work)
{
	  int err;

      err = wake_user_serial();
      if (err) {
		LOG_ERR("Failed to power on uart: %d", err);
      }	  
 
      err = nbiot_at_printf("%s",fota_url);
      if (err) {
		  LOG_ERR("Failed to fota upgrade: %d", err);
	  }
}

static void downlink_timeout_work_fn(struct k_work *work)
{
  downlink_timeout_flag=1;
}

static void find_timestamp1_on_flash_work_fn(struct k_work *work)
{
	find_timestamp_addr=FLASH_SENSOR_DATA_START_ADDR;
	StartRetrieval();
}

static uint8_t data_transmission_work_fn(struct k_work *work)
{
  shut_flag=1;
  slm_indicate();
  k_sleep(K_MSEC(100));
  indicate_stop();
  int err;
  uint8_t net=0;
  int64_t unix_ms;
  nb.uplink_flag = sending;
  nb.succes_Status = fail;
  nb.first_flag = success;
  k_work_schedule(&data_transmission_work,
			K_SECONDS(sys.tdc));	  
  SysTime_t sysTimeCurrent = { 0 };
  date_time_now(&unix_ms);
  sysTimeCurrent.Seconds=(uint32_t)(unix_ms/1000);  
  sensor.time_stamp=sysTimeCurrent.Seconds;
  if(sys.retransmission_flag==1 && retransmission_send==0)
  {
   pro_no_confirm=1;
  }
   err = wake_user_serial();
  if (err) {
		LOG_ERR("Failed to power on uart: %d", err);
  } 

  if(ble_sleep_flags==1)
 {	
    if(gpio_pin_get(gpio_dev,CONFIG_DX_BT24_LINK_PIN)==1)
   {
     k_sleep(K_MSEC(500));			
	 printk("AT+PWRM2\n");
   }  
 }
  collect_data(&sensor);
  read_sensor_data(sysTimeCurrent.Seconds,sensor.bat_mv,sensor.temSHT*10,sensor.humSHT*10,sys.exit_flag);	
  write_address=find_addr(write_address);
  write_address=store_sensor_data(write_address,bsp_sensor_data);  

  if(sensor.time_stamp!=0 && retransmission_send==1)
 {						 
    end_record_timestamp=sensor.time_stamp;		
 }  	
 	   	   
    memset(record_log,0,sizeof(record_log));
	record_log[0] 	 = (sysTimeCurrent.Seconds>>24) & 0xFF;
	record_log[1] 	 = (sysTimeCurrent.Seconds>>16) & 0xFF;
	record_log[2] 	 = (sysTimeCurrent.Seconds>>8)  & 0xFF;
	record_log[3] 	 = (sysTimeCurrent.Seconds) & 0xFF;

  err = slm_util_at_scanf("AT+CGATT?", "+CGATT: %d", &net);
	  if (err <= 0) {
	      printk("Failed to check network\r\n");	
		  sprintf(record_log+strlen(record_log), "Failed to check network\r\n");
	  }

  if(net!=1)
  {
   nb.lte_connect=fail;
   nb.socket_connect = fail;
   lte_lc_connect_async(lte_handler);
   printk("Note:Detected no network...\r\n");  
   sprintf(record_log+strlen(record_log), "Note:Detected no network...\r\n"); 
   printk("Please wait for the device to search the network again...\r\n");	
   sprintf(record_log+strlen(record_log), "Please wait for the device to search the network again...\r\n");	
   k_timer_start(&RetestnetworkTimer, K_SECONDS(10), K_SECONDS(10));			
	return 1;
  }

  sprintf(record_log+strlen(record_log), "*****Upload start:%d*****\r\n",sys.uplink_count);
  printk("*****Upload start:%d*****\r\n",sys.uplink_count++);	

  if(sys.protocol == UDP_PRO)
 {
    user_udp_event();
 }
  else if(sys.protocol == TCP_PRO)	
 {
    user_tcp_event();		
 }
 if(sys.protocol == MQTT_PRO)
 {
    user_mqtt_event();
 }	  
	if(sys.retransmission_flag==1 && first_record_timestamp==0 && sensor.time_stamp!=0&&pro_no_confirm==1)
	{							
        retransmission_send=1;			
       if(packet_record_timestamp!=0)					
         first_record_timestamp=packet_record_timestamp;	
       else			
         first_record_timestamp=sensor.time_stamp;								 
	}
    packet_record_timestamp=sensor.time_stamp;	
	write_log_address=find_serial_log_addr(write_log_address);
	write_log_address=store_serial_log_data(write_log_address,record_log); 		
	shut_flag=0; 
	if(sys.downlink_debug==0)
	{
	modem_entersleep();
	}
	nb.uplink_flag = no_status;		
	if(modem_error_num>15)
	{
      k_work_schedule(&Reset_work,K_NO_WAIT);
	}
	alarm_flags=0;	
	return 0;	
}

uint8_t user_key_transmission(void)
{
  if(getsensorvalue_flag==0)
  {
  slm_indicate();
  k_sleep(K_MSEC(100));
  indicate_stop();	
  }
  int err;
  uint8_t net=0; 
  int64_t unix_ms;
  nb.uplink_flag = sending;
  nb.succes_Status = fail; 
  nb.first_flag = success;
  SysTime_t sysTimeCurrent = { 0 };
  date_time_now(&unix_ms);
  sysTimeCurrent.Seconds=(uint32_t)(unix_ms/1000);
  sensor.time_stamp=sysTimeCurrent.Seconds; 
  if(getsensorvalue_flag==0)
  {
    err = wake_user_serial();
    if (err) {
		LOG_ERR("Failed to power on uart: %d", err);
    }
  }
  collect_data(&sensor);
 if(sys.exit_flag==1 ||alarm_flags==1)
 {
  read_sensor_data(sysTimeCurrent.Seconds,sensor.bat_mv,sensor.temSHT*10,sensor.humSHT*10,sys.exit_flag);	
  write_address=find_addr(write_address);
  write_address=store_sensor_data(write_address,bsp_sensor_data);   
 }
   if(getsensorvalue_flag==0)
  {
	if(sensor.time_stamp!=0 && retransmission_send==1)
	{						 
		end_record_timestamp=sensor.time_stamp;		
	} 
		   	   
    memset(record_log,0,sizeof(record_log));
	record_log[0] 	 = (sysTimeCurrent.Seconds>>24) & 0xFF;
	record_log[1] 	 = (sysTimeCurrent.Seconds>>16) & 0xFF;
	record_log[2] 	 = (sysTimeCurrent.Seconds>>8)  & 0xFF;
	record_log[3] 	 = (sysTimeCurrent.Seconds) & 0xFF;
  err = slm_util_at_scanf("AT+CGATT?", "+CGATT: %d", &net);
	  if (err <= 0) {
	      printk("Failed to check network\r\n");	
		  sprintf(record_log+strlen(record_log), "Failed to check network\r\n");
	  }

  if(net!=1)
  {
   nb.lte_connect=fail;
   nb.socket_connect = fail;
   lte_lc_connect_async(lte_handler);
   printk("Note:Detected no network...\r\n");  
   sprintf(record_log+strlen(record_log), "Note:Detected no network...\r\n"); 
   printk("Please wait for the device to search the network again...\r\n");	
   sprintf(record_log+strlen(record_log), "Please wait for the device to search the network again...\r\n");	
   k_timer_start(&RetestnetworkTimer, K_SECONDS(10), K_SECONDS(10));			
	return 1;
  }

	sprintf(record_log+strlen(record_log), "*****Upload start:%d*****\r\n",sys.uplink_count);
    printk("*****Upload start:%d*****\r\n",sys.uplink_count++);	 	
	
    if(sys.protocol == UDP_PRO)
   {
    user_udp_event();
   }
    else if(sys.protocol == TCP_PRO)	
   {
    user_tcp_event();		
   }
   if(sys.protocol == MQTT_PRO)
   {
    user_mqtt_event();
   }
  }
 	if(sys.retransmission_flag==1 && first_record_timestamp==0 && sensor.time_stamp!=0&&pro_no_confirm==1)
	{							
        retransmission_send=1;			
       if(packet_record_timestamp!=0)					
         first_record_timestamp=packet_record_timestamp;	
       else			
         first_record_timestamp=sensor.time_stamp;								 
	}
    packet_record_timestamp=sensor.time_stamp; 
	write_log_address=find_serial_log_addr(write_log_address);
	write_log_address=store_serial_log_data(write_log_address,record_log); 		
	shut_flag=0; 
	if(sys.downlink_debug==0)
	{
	modem_entersleep();
	}
	if(sys.exit_flag==1)
	{
	 EX_GPIO_Init(sys.inmod);
	 sys.exit_flag=0;
	}
	alarm_flags=0;
	return 0;
}

void read_sensor_data(uint32_t timestamp,int bat,float value1,float value2,uint8_t trrig)
{	
	bsp_sensor_data[0]=timestamp>>24&0xFF;
	bsp_sensor_data[1]=timestamp>>16&0xFF;
	bsp_sensor_data[2]=timestamp>>8&0xFF;
	bsp_sensor_data[3]=timestamp&0xFF;
	
	bsp_sensor_data[4]=bat>>8&0xFF;
	bsp_sensor_data[5]=bat&0xFF;
	
  bsp_sensor_data[6]=trrig;
	bsp_sensor_data[7]=((short)value1>>8)&0xff;
	bsp_sensor_data[8]=((short)value1)&0xff;

	bsp_sensor_data[9]=((short)value2>>8)&0xff;
	bsp_sensor_data[10]=((short)value2)&0xff;	
		
	bsp_sensor_data[11]=0x00;
	bsp_sensor_data[12]=0x00;
	bsp_sensor_data[13]=0x00;
	bsp_sensor_data[14]=0x00;
	bsp_sensor_data[15]=0x00;
}	

static void Reply_to_retrieval_request(SENSOR* Sensor)
{
		uint8_t buff[16];
		memset(Sensor->data,0,sizeof((char*)Sensor->data));		
		uint32_t timestamp_in_flash=0,nextdata=0;
		uint8_t find_status=1,j=0;
		uint8_t data_number=1;
		uint8_t err=0;
		uint16_t ba;
		uint16_t len;
		float T_sht31,H_sht31;
		short t1,h1;
		bool ex;	
		
        err = wake_user_serial();
        if (err) {
		LOG_ERR("Failed to power on uart: %d", err);
        }	
	    
		if(nb.uplink_flag == sending)
		{
			
          k_timer_start(&RetrievalTimer, K_SECONDS(5), K_SECONDS(5));
		
			for(int i=0;i<16;i++)
			{
				buff[i] = *(uint8_t *)find_timestamp_addr;
				find_timestamp_addr = find_timestamp_addr + 1;
			}
			
			timestamp_in_flash=buff[0]<<24|buff[1]<<16|buff[2]<<8|buff[3];
			
			while(timestamp_in_flash>timestamp2 || timestamp_in_flash<timestamp1 || timestamp_in_flash==0 || timestamp_in_flash==0xFFFFFFFF)
			{
				if(find_timestamp_addr>=FLASH_SENSOR_DATA_END_ADDR)
				{		
					find_status=0;
					break;
				}
				
                if(timestamp_in_flash>=timestamp1 && timestamp_in_flash<=timestamp2 )			
				{										
                    find_status=1;
					break;
				}
				
				for(int i=0;i<16;i++)
				{
					buff[i] = *(uint8_t *)find_timestamp_addr;
					find_timestamp_addr = find_timestamp_addr + 1;
				}
                
                timestamp_in_flash=buff[0]<<24|buff[1]<<16|buff[2]<<8|buff[3];
			}
			
			if(find_status==1)
			{
			 ba=buff[4]<<8 | buff[5];	
			 ex=buff[6]&0x01;
		     t1=(buff[7]<<8) | buff[8];
		     if(t1<0)
		     {
			   T_sht31=(~t1+1)/-10.0;
		     }
		     else
		      T_sht31=t1/10.0;
		
		     h1=buff[9]<<8 | buff[10];
		     H_sht31=h1/10.0;		
			 struct tm localtime;
		     SysTimeLocalTime( timestamp_in_flash, &localtime ); 		
			 sprintf(Sensor->data+strlen(Sensor->data), "{\"%d\":\"%.2f,%.1f,%.1f,%d-%d-%dT%02d:%02d:%02dZ\"",data_number,ba/1000.0,T_sht31,H_sht31,localtime.tm_year+1900,localtime.tm_mon,localtime.tm_mday,localtime.tm_hour,localtime.tm_min,localtime.tm_sec); 			
			 data_number++;		
             Sensor->data_len = strlen(Sensor->data);
					
			if(sys.protocol == UDP_PRO)
               len=CONFIG_DATA_UPLOAD_SIZE_BYTES;
	        else if(sys.protocol == MQTT_PRO)
               len=CONFIG_DATA_UPLOAD_SIZE_BYTES;
	        else if(sys.protocol == TCP_PRO)
               len=708-Sensor->data_len-1;

					while(strlen(Sensor->data)<len)
					{
						for(int i=0;i<16;i++)
						{
							buff[i] = *(uint8_t *)find_timestamp_addr;
							find_timestamp_addr = find_timestamp_addr + 1;
						}
						
						timestamp_in_flash=buff[0]<<24|buff[1]<<16|buff[2]<<8|buff[3];
						
						if(timestamp_in_flash>=timestamp1 && timestamp_in_flash<=timestamp2 )			
						{											
			              ba=buff[4]<<8 | buff[5];	
			              ex=buff[6]&0x01;
		                  t1=(buff[7]<<8) | buff[8];
		                  if(t1<0)
		                 {
			                T_sht31=(~t1+1)/-10.0;
		                 }
		                  else
		                    T_sht31=t1/10.0;
		
		                  h1=buff[9]<<8 | buff[10];
		                  H_sht31=h1/10.0;		
			              struct tm localtime;
		                  SysTimeLocalTime( timestamp_in_flash, &localtime ); 		
			              sprintf(Sensor->data+strlen(Sensor->data), ",\"%d\":\"%.2f,%.1f,%.1f,%d-%d-%dT%02d:%02d:%02dZ\"",data_number,ba/1000.0,T_sht31,H_sht31,localtime.tm_year+1900,localtime.tm_mon,localtime.tm_mday,localtime.tm_hour,localtime.tm_min,localtime.tm_sec); 			
			              data_number++;		
                          Sensor->data_len = strlen(Sensor->data);
						}												
						
						if(find_timestamp_addr>=FLASH_SENSOR_DATA_END_ADDR)
						{									
							break;
						}
					}
					strcat(Sensor->data,(char*)"}");	
					Sensor->data_len =Sensor->data_len+1;		
			}
			
			if(find_timestamp_addr>=FLASH_SENSOR_DATA_END_ADDR)
			{
				check_retrieval_status=0;
				retrieval_end=1;
				k_timer_stop(&RetrievalTimer);
				k_timer_start(&ReleaseTimer, K_SECONDS(5), K_SECONDS(5));	
                printk("send retrieve data completed\r");	
				if(nb.succes_Status==success && pro_no_confirm==0)
	           {	
			    retransmission_send=0;
	           } 								
			}
			
			find_timestamp_addr_record=find_timestamp_addr;
			while(find_timestamp_addr_record<FLASH_SENSOR_DATA_END_ADDR)
			{
                for(int i=0;i<16;i++)
				{
					buff[i] = *(uint8_t *)find_timestamp_addr_record;
					find_timestamp_addr_record = find_timestamp_addr_record + 1;
				}
                        
				nextdata=buff[0]<<24|buff[1]<<16|buff[2]<<8|buff[3];               
				
				if(nextdata>=timestamp1 && nextdata<=timestamp2)
				{
					break;
				}
				
				if(find_timestamp_addr_record>=FLASH_SENSOR_DATA_END_ADDR)
				{					
					check_retrieval_status=0;
					retrieval_end=1;
					k_timer_stop(&RetrievalTimer);
					k_timer_start(&ReleaseTimer, K_SECONDS(5), K_SECONDS(5));	
					printk("send retrieve data completed\r");
				    if(nb.succes_Status==success && pro_no_confirm==0)
	               {	
			         retransmission_send=0;
	               } 											
					break;
				}
			}

			if(find_status==0)
			{
				check_retrieval_status=0;
				retrieval_end=1;
				k_timer_stop(&RetrievalTimer);
				printk("No data retrieved\r");
				if(nb.succes_Status==success && pro_no_confirm==0)
	           {	
			    retransmission_send=0;
	           } 
				uint8_t i = 0;
			     sprintf(Sensor->data+strlen(Sensor->data), "{\"data\":\"NULL\"}"); 				
                 Sensor->data_len = strlen(Sensor->data);		

				if(sys.protocol == UDP_PRO)
				{
				   user_udp_event();			
				}
				else if(sys.protocol == MQTT_PRO)
				{
			       user_mqtt_event();
				}
				else if(sys.protocol == TCP_PRO)
				{
				   user_tcp_event();
				}	
				 k_timer_start(&ReleaseTimer, K_SECONDS(5), K_SECONDS(5));	
			}
			else if(find_status==1)
			{
				if(sys.protocol == UDP_PRO)
				{
				   if(user_udp_event()!= 0)
				   {
					find_timestamp_addr=FLASH_SENSOR_DATA_START_ADDR;
				   }			
				}
				else if(sys.protocol == MQTT_PRO)
				{
			       if(user_mqtt_event()!= 0)
				   {
					find_timestamp_addr=FLASH_SENSOR_DATA_START_ADDR;
				   }				   
				}
				else if(sys.protocol == TCP_PRO)
				{
				   if(user_tcp_event()!= 0)
				   {
					find_timestamp_addr=FLASH_SENSOR_DATA_START_ADDR;
				   }				   
				}
			}
		}
		
	if(check_retrieval_status==0 &&retransmission_send==0)
	{
	   retrieval_end=0;	  
	   nb.ack_send_flag = no_status;
	   first_record_timestamp=0;
	   end_record_timestamp=0;
		if(sys.downlink_debug==0)
		{
		modem_entersleep();
		}
	}
}

static void work_init(void)
{
	k_work_init_delayable(&indicate_work, indicate_wk);
    k_work_init_delayable(&pword_timeout_work, pword_timeout_work_fn); 
	k_work_init_delayable(&downlink_timeout_work, downlink_timeout_work_fn); 	
	k_work_init_delayable(&data_transmission_work, data_transmission_work_fn);		
	k_work_init_delayable(&find_timestamp1_on_flash_work, find_timestamp1_on_flash_work_fn); 
	k_work_init_delayable(&is_time_to_send_retrieval_data_work, retrieval_event); 
	k_work_init_delayable(&gps_work, gps_work_fn);	
	k_work_init_delayable(&gps_off_work, gps_off_work_fn);
	k_work_init_delayable(&Reset_work, Reset_work_fn);			
	k_work_init_delayable(&Ext_interrupt_work, Ext_interrupt_work_fn);	
	k_work_init_delayable(&user_key_work, user_key_work_fn);	
	k_work_init_delayable(&fota_upgrade_work, fota_upgrade_work_fn);		
	k_work_init_delayable(&ble_sleep_work, ble_sleep_work_fn);
	k_work_init_delayable(&Querysignal_work, Querysignal_fn);	
	k_work_init_delayable(&alarm_work, alarm_work_fn);		
    k_timer_init(&ReleaseTimer, ReleaseTimeoutEvent, NULL);
    k_timer_init(&RetestnetworkTimer, OnRetestnetwork_TimeoutEvent, NULL);
}

static void lte_handler(const struct lte_lc_evt *const evt)
{
	switch (evt->type) {
	case LTE_LC_EVT_NW_REG_STATUS:
		if ((evt->nw_reg_status != LTE_LC_NW_REG_REGISTERED_HOME) &&
		    (evt->nw_reg_status != LTE_LC_NW_REG_REGISTERED_ROAMING)) {
			break;
		}

		printk("Network registration status: %s\n",
		       evt->nw_reg_status == LTE_LC_NW_REG_REGISTERED_HOME ?
		       "Connected - home" : "Connected - roaming");
		sprintf(record_log+strlen(record_log), "Network registration status: %s\n",
		       evt->nw_reg_status == LTE_LC_NW_REG_REGISTERED_HOME ?
		       "Connected - home" : "Connected - roaming\r\n");				   
		k_sem_give(&lte_connected_sem);
		nb.lte_connect=success;
		break;
	case LTE_LC_EVT_PSM_UPDATE:
		printk("PSM parameter update: TAU: %d s, Active time: %d s\n",
		       evt->psm_cfg.tau, evt->psm_cfg.active_time);
		sprintf(record_log+strlen(record_log), "PSM parameter update: TAU: %d s, Active time: %d s\r\n",
		       evt->psm_cfg.tau, evt->psm_cfg.active_time);			   
		break;
	case LTE_LC_EVT_EDRX_UPDATE:
		printk("eDRX parameter update: eDRX: %.2f s, PTW: %.2f s\n",
		       (double)evt->edrx_cfg.edrx, (double)evt->edrx_cfg.ptw);
		break;
	case LTE_LC_EVT_RRC_UPDATE:
		printk("RRC mode: %s\n",
		       evt->rrc_mode == LTE_LC_RRC_MODE_CONNECTED ? "Connected" : "Idle\n");	   
		break;
	case LTE_LC_EVT_CELL_UPDATE:
		printk("LTE cell changed: Cell ID: %d, Tracking area: %d\n",
		       evt->cell.id, evt->cell.tac);
		sprintf(record_log+strlen(record_log), "LTE cell changed: Cell ID: %d, Tracking area: %d\r\n",
		       evt->cell.id, evt->cell.tac);		   
		if(evt->cell.id==-1||evt->cell.tac==-1)
		 nb.lte_connect=invalid;
		break;
	case LTE_LC_EVT_RAI_UPDATE:
		/* RAI notification is supported by modem firmware releases >= 2.0.2 */
		printk("RAI configuration update: "
		       "Cell ID: %d, MCC: %d, MNC: %d, AS-RAI: %d, CP-RAI: %d\n",
		       evt->rai_cfg.cell_id,
		       evt->rai_cfg.mcc,
		       evt->rai_cfg.mnc,
		       evt->rai_cfg.as_rai,
		       evt->rai_cfg.cp_rai);
		sprintf(record_log+strlen(record_log), "RAI configuration update: "
		       "Cell ID: %d, MCC: %d, MNC: %d, AS-RAI: %d, CP-RAI: %d\r\n",
		       evt->rai_cfg.cell_id,
		       evt->rai_cfg.mcc,
		       evt->rai_cfg.mnc,
		       evt->rai_cfg.as_rai,
		       evt->rai_cfg.cp_rai);				   
		break;
	default:
		break;
	}
}

void product_information_print(void)
{
	printk("DRAGINO S31-FE NB-IoT Temperature & Humidity SensorManual\r\n"
										"Image Version: "AT_VERSION_STRING "\r\n"
										"NB-IoT Stack : "nbiot_stack	 "\r\n"
	                  "Protocol in Used: ");

	if(sys.protocol == UDP_PRO)
		printk("UDP\r\n");
	else if(sys.protocol == MQTT_PRO)
		printk("MQTT\r\n");
	else if(sys.protocol == TCP_PRO)
		printk("TCP\r\n");			
}

void NBTASK(void)
{
	int ret;
	uint8_t	cesq_peram[30];
	nb.ack_send_flag = no_status;
	nb.socket_connect = fail;
	printk("\r\n");	
	ret = slm_util_at_scanf("AT+CESQ", "+CESQ: %s", &cesq_peram);
	if (ret <= 0) {
	    printk("Failed to get Signal\r\n");	
		sprintf(record_log+strlen(record_log), "Failed to get Signal\r\n");	
	}
	else{
	 printk("Extended signal quality: %s\r\n",cesq_peram);		
	 sprintf(record_log+strlen(record_log), "Extended signal quality: %s\r\n",cesq_peram);	
	}		

	k_sleep(K_MSEC(500));
	ret = slm_util_at_scanf("AT+CCLK?", "+CCLK: %s", &nb.date);
	if (ret <= 0) {
	    printk("Failed to get time\r\n");	
		sprintf(record_log+strlen(record_log), "Failed to get time\r\n");
	}
	else{
	 sensor.time_stamp=parse_cclk_time(nb.date);
	 printk("UTC Time:%s,Timestamp:%lld\r\n",nb.date,(long long)sensor.time_stamp);		
	 sprintf(record_log+strlen(record_log), "UTC Time:%s,Timestamp:%lld\r\n",nb.date,(long long)sensor.time_stamp);	
     write_log_address=find_serial_log_addr(write_log_address);
	 write_log_address=store_serial_log_data(write_log_address,record_log); 		 	
	}	
    if(sys.gps_flag==1)
	{
	  date_time_now(&record_ms);
	  sysTimerecord.Seconds=(uint32_t)(record_ms/1000);		   	   
	  memset(record_log,0,sizeof(record_log));
	  record_log[0] 	 = (sysTimerecord.Seconds>>24) & 0xFF;
	  record_log[1] 	 = (sysTimerecord.Seconds>>16) & 0xFF;
	  record_log[2] 	 = (sysTimerecord.Seconds>>8)  & 0xFF;
	  record_log[3] 	 = (sysTimerecord.Seconds) & 0xFF;		
	  nb.uplink_flag = gps_locating;		
      ret = slm_util_at_printf("AT#XGPS=1,0,0,0");
      if (ret) {
		  printk("Failed to turn on GPS: %d\r\n", ret);
		  sprintf(record_log+strlen(record_log), "Failed to turn on GPS: %d\r\n", ret);
	  }else{
        printk("Successfully turn on GNSS,Fix Timeout:%ds\r\n",sys.gnss_timer);	
		sprintf(record_log+strlen(record_log), "Successfully turn on GNSS,Fix Timeout:%ds\r\n",sys.gnss_timer);	
	    printk("Searching for location...\r\n");	
		sprintf(record_log+strlen(record_log), "Searching for location...\r\n");	
	  }
      k_work_schedule(&gps_work,K_HOURS(sys.gps_tdc));		
	}
}

int main(void)
{
	const uint32_t rr = nrf_power_resetreas_get(NRF_POWER_NS);
	nrf_power_resetreas_clear(NRF_POWER_NS, 0x70017);
	LOG_DBG("RR: 0x%08x", rr);	
	boot_write_img_confirmed();
	if (init_gpios() != 0) {
		LOG_WRN("Failed to init GPIO pins.");
	}
	/* Init and load settings */
	if (slm_settings_init() != 0) {
		LOG_WRN("Failed to init slm settings");
	}
	wdt_init();
    k_timer_init(&OnWDT_timer, OnWDT_TimeoutEvent, NULL);
    k_timer_start(&OnWDT_timer, K_SECONDS(18), K_SECONDS(18));
	EPD_GPIO_Init();
    Paint_NewImage(BW_Image, EPD_WIDTH, EPD_HEIGHT, 90, WHITE); 
	EPD_HW_Init_GUI();
	Paint_SelectImage(BW_Image);
	Paint_Clear(WHITE);
	EPD_HW_Init_Fast();
    memcpy(BW_Image,dragino_Image_1,5808);						
	EPD_WhiteScreen_ALL_Fast(BW_Image);
	EPD_DeepSleep();
	k_sleep(K_MSEC(2000));
	shut_flag=1;
	init_flash_devices();
	write_log_address=FLASH_USER_START_DATALOG;
	write_log_address=find_addr_first_after_serial_log(write_log_address);	
	start_execute();
	HW_GetUniqueId();	
	Flash_Read_Config();
 	rename_ble();
	GPIO_BLE_STATUS_Ioinit(); 
	User_Init();
	work_init();		
  if(nb.cert_status==0)
  {
    StartCheckBLE();
    EX_GPIO_Init(sys.inmod);
	write_address=FLASH_SENSOR_DATA_START_ADDR;
	write_address=find_addr_first_after_systemreset(write_address);	
	BSP_sensor_Init();
	product_information_print();
	
	int err;	
	(void)lte_auto_connect();
	shut_flag=0;
	err = lte_lc_connect_async(lte_handler);
	if (err) {
		printk("Failed to connect to LTE network, error: %d\n", err);
		sprintf(record_log+strlen(record_log), "Failed to connect to LTE network, error: %d\r\n", err);	
		return -1;
	}
	
    if(nb.lte_connect!=invalid)
	{
		k_work_schedule(&Querysignal_work, K_SECONDS(5));		
		printk("The NB module is searching for network signal, please wait...\r\n");	
		sprintf(record_log+strlen(record_log), "The NB module is searching for network signal, please wait...\r\n");	
		err =k_sem_take(&lte_connected_sem, K_SECONDS(sys.sfntime));		
	}

    if (err||nb.lte_connect==invalid) {
		k_work_cancel_delayable(&Querysignal_work);		
		lte_lc_power_off();
		nb.lte_connect=fail;
        printk("Network search failed, device enters sleep mode.\r\n");
		sprintf(record_log+strlen(record_log), "Network search failed, device enters sleep mode.\r\n");	
		write_log_address=find_serial_log_addr(write_log_address);
		write_log_address=store_serial_log_data(write_log_address,record_log); 	
		if(sys.downlink_debug==0)
		{
		 modem_entersleep();
		}
		k_work_schedule(&Reset_work,K_SECONDS(sys.tdc));			
    }
    
    if(nb.lte_connect==success&&sleep_status==0)
   {
		if(sys.atdc!=0)
		{
			k_work_schedule(&alarm_work, K_SECONDS(sys.atdc*60));
		}
	k_work_cancel_delayable(&Querysignal_work);		
	NBTASK();
	
	if(sys.gps_flag==1)
	{	
      err =k_sem_take(&modem_gps_get_sem, K_SECONDS(sys.gnss_timer)); 
      if (err) {
        printk("Failed to obtain location information.\r\n");
		sprintf(record_log+strlen(record_log), "Failed to obtain location information.\r\n");
      } 
      nb.uplink_flag = no_status;
	  err = slm_util_at_printf("AT#XGPS=0");
	  if (err) {
		printk("Failed to turn off GPS: %d\r\n", err);
		sprintf(record_log+strlen(record_log), "Failed to turn off GPS: %d\r\n", err);
	  }else{
		printk("Successfully turn off GNSS.\r\n");	
		sprintf(record_log+strlen(record_log), "Successfully turn off GNSS.\r\n");
	  }
	  write_log_address=find_serial_log_addr(write_log_address);
	  write_log_address=store_serial_log_data(write_log_address,record_log); 	
    }	
	k_work_schedule(&data_transmission_work, K_NO_WAIT);
   }
   
	 k_sem_take(&modem_shutdown_sem, K_FOREVER);
	 err = nrf_modem_lib_shutdown();
	 if (err) {
		return -1;
	}
  }
  else{	
	  slm_util_at_printf("AT+CFUN=4");
      printk("Enter certificate input mode.\r\n");	  
      printk("After completing the certificate, please run AT+CERTMOD to exit certificate mode.\r\n");
  }
	return 0;
}
