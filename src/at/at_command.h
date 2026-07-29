#ifndef AT_COMMADN_H
#define AT_COMMADN_H

#include <zephyr/types.h>
#include <ctype.h>
#include <nrf_modem_at.h>
#include <modem/at_monitor.h>
#include <modem/at_cmd_custom.h>
#include <modem/at_parser.h>
#include "slm_defines.h"

#define AT      	 "AT"
#define MODEL			 "+MODEL"
#define RESET      "Z"
#define CFGMOD     "+CFGMOD"
#define DEUI     	 "+DEUI"
#define FDR        "+FDR"
#define TDC        "+TDC"
#define PWORD      "+PWORD"
#define CFG        "+CFG"
#define APN        "+APN"
#define AUNAME      "+AUNAME"
#define APWD        "+APWD"
#define SERVADDR   "+SERVADDR"
#define CLIENT	 	 "+CLIENT"
#define UNAME			 "+UNAME"
#define PWD				 "+PWD"
#define PUBTOPIC	 "+PUBTOPIC"
#define SUBTOPIC	 "+SUBTOPIC"
#define _5VT    	 "+5VT"
#define PRO     	 "+PRO"
#define RXDL     	 "+RXDL"
#define LDATA      "+LDATA"
#define GETSENSORVALUE      "+GETSENSORVALUE"
#define DNSCFG     "+DNSCFG"	
#define TLSMOD     "+TLSMOD"
#define SLEEP     "+SLEEP"
#define MQOS      "+MQOS"
#define GTIME       "+GTIME"
#define QGPS        "+QGPS"
#define QGTDC       "+QGTDC"
#define IOTMOD    "+IOTMOD"
#define PDTA       "+PDTA"
#define PLDTA      "+PLDTA"
#define CLRDTA     "+CLRDTA"
#define CLOCKLOG  "+CLOCKLOG"
#define UDPMOD    "+UDPMOD"
#define SFNT      "+SFNT"
#define REDPT        "+REDPT"
#define DEBUG        "+DEBUG"
#define QCOPS    "+QCOPS"
#define CALMOD     "+CALMOD"
#define CALCMD   	"+CALCMD"
#define TEMPALARM   	"+TEMPALARM"
#define CO2ALARM   	"+CO2ALARM"
#define ATDC   	     "+ATDC"
#define GETLOG      "+GETLOG"
#define UPGRADE     "+UPGRADE"

typedef enum
{
	AT_OK = 0,
    AT_ERROR,
	AT_PARAM_ERROR,
	AT_BUSY_ERROR,
	AT_TEST_PARAM_OVERFLOW,
	AT_RX_ERROR
}ATEerror_t;

static const char *const ATError_description[] =
{
  "\r\nOK\r\n",
	"\r\nERROR\r\n",
	"\r\nAT_PARAM_ERROR\r\n",
	"\r\nAT_BUSY_ERROR\r\n",
	"\r\nAT_TEST_PARAM_OVERFLOW\r\n",
	"\r\nAT_RX_ERROR\r\n"
};

ATEerror_t at_que(const char *param);
ATEerror_t at_return_error(const char *param);
ATEerror_t at_model_get(const char *param);
ATEerror_t at_reset_run(const char *param);
ATEerror_t at_mod_set(const char *param);
ATEerror_t at_mod_get(const char *param);
ATEerror_t at_deui_set(const char *param);
ATEerror_t at_deui_get(const char *param);
ATEerror_t at_fdr_run(const char *param);
ATEerror_t at_tdc_get(const char *param);
ATEerror_t at_tdc_set(const char *param);
ATEerror_t at_pword_get(const char *param);
ATEerror_t at_pword_set(const char *param);
ATEerror_t at_cfg_run(const char *param);
ATEerror_t at_inmod_set(const char *param);
ATEerror_t at_inmod_get(const char *param);
ATEerror_t at_apn_set(const char *param);
ATEerror_t at_apn_get(const char *param);
ATEerror_t at_apnuname_set(const char *param);
ATEerror_t at_apnuname_get(const char *param);
ATEerror_t at_apnpwd_set(const char *param);
ATEerror_t at_apnpwd_get(const char *param);
ATEerror_t at_servaddr_get(const char *param);
ATEerror_t at_servaddr_set(const char *param);
ATEerror_t at_client_get(const char *param);
ATEerror_t at_client_set(const char *param);
ATEerror_t at_uname_get(const char *param);
ATEerror_t at_uname_set(const char *param);
ATEerror_t at_pwd_get(const char *param);
ATEerror_t at_pwd_set(const char *param);
ATEerror_t at_pubtopic_get(const char *param);
ATEerror_t at_pubtopic_set(const char *param);
ATEerror_t at_subtopic_get(const char *param);
ATEerror_t at_subtopic_set(const char *param);
ATEerror_t at_ldata_get(const char *param);
ATEerror_t at_5vt_set(const char *param);
ATEerror_t at_5vt_get(const char *param);
ATEerror_t at_pro_set(const char *param);
ATEerror_t at_pro_get(const char *param);
ATEerror_t at_rxdl_set(const char *param);
ATEerror_t at_rxdl_get(const char *param);
ATEerror_t at_getsensorvalue_set(const char *param);
ATEerror_t at_dnscfg_get(const char *param);
ATEerror_t at_dnscfg_set(const char *param);
ATEerror_t at_tlsmod_set(const char *param);
ATEerror_t at_tlsmod_get(const char *param);
ATEerror_t at_sleep_run(const char *param);
ATEerror_t at_mqos_set(const char *param);
ATEerror_t at_mqos_get(const char *param);
ATEerror_t at_gtime_set(const char *param);
ATEerror_t at_gtime_get(const char *param);
ATEerror_t at_gps_set(const char *param);
ATEerror_t at_gps_get(const char *param);
ATEerror_t at_gtdc_set(const char *param);
ATEerror_t at_gtdc_get(const char *param);
ATEerror_t at_iotmod_set(const char *param);
ATEerror_t at_iotmod_get(const char *param);
ATEerror_t at_PDTA_set(const char *param);
ATEerror_t at_PLDTA_set(const char *param);
ATEerror_t at_CLRDTA_run(const char *param);
ATEerror_t at_udpmod_set(const char *param);
ATEerror_t at_udpmod_get(const char *param);
ATEerror_t at_sfnt_set(const char *param);
ATEerror_t at_sfnt_get(const char *param);
ATEerror_t at_redpt_set(const char *param);
ATEerror_t at_redpt_get(const char *param);
ATEerror_t at_debug_set(const char *param);
ATEerror_t at_debug_get(const char *param);
ATEerror_t at_cops_set(const char *param);
ATEerror_t at_cops_get(const char *param);
ATEerror_t at_calmode_set(const char *param);
ATEerror_t at_calmode_get(const char *param);
ATEerror_t at_calcommand_set(const char *param);
ATEerror_t at_calcommand_get(const char *param);
ATEerror_t at_tempalarm_set(const char *param);
ATEerror_t at_tempalarm_get(const char *param);
ATEerror_t at_co2alarm_set(const char *param);
ATEerror_t at_co2alarm_get(const char *param);
ATEerror_t at_atdc_set(const char *param);
ATEerror_t at_atdc_get(const char *param);
ATEerror_t at_getlog_run(const char *param);
ATEerror_t at_getlog_set(const char *param);
ATEerror_t at_upgrade_set(const char *param);

char *rtrim(char *str);
uint8_t hexDetection(char* str);
void Flash_Store_Config(void);
void Flash_Read_Config(void);
void Flash_store_Pword(void);
void Flash_read_Pword(void);
uint8_t password_default(uint8_t* pawo);

struct ATCommand_s 
{
  const char *string;                       /*< command string, after the "AT" */
  const int size_string;                    /*< size of the command string, not including the final \0 */
  ATEerror_t (*get)(const char *param);     /*< =? after the string to get the current value*/
  ATEerror_t (*set)(const char *param);     /*< = (but not =?\0) after the string to set a value */
  ATEerror_t (*run)(const char *param);     /*< \0 after the string - run the command */
#if !defined(NO_HELP)
  const char *help_string;                  /*< to be printed when ? after the string */
#endif
};

static const struct ATCommand_s ATCommand[] =
{
	/** AT+MODEL **/	
  {		
    .string = AT MODEL,
		.size_string = sizeof(MODEL) - 1,
#ifndef NO_HELP
    .help_string = AT MODEL "   : Get module information",
#endif
    .get = at_model_get,
    .set = at_return_error,
    .run = at_return_error,
  },
	/** ATZ **/	
  {
    .string = AT RESET,
		.size_string = sizeof(RESET) - 1,
#ifndef NO_HELP
    .help_string = AT RESET "        : Trig a reset of the MCU",
#endif
    .get = at_return_error,
    .set = at_return_error,
    .run = at_reset_run,
  },
	/** AT+CFGMOD **/	
  {
    .string = AT CFGMOD,
		.size_string = sizeof(CFGMOD) - 1,
#ifndef NO_HELP
    .help_string = AT CFGMOD "  : Working mode selection",
#endif
    .get = at_mod_get,
    .set = at_mod_set,
    .run = at_return_error,
  },
 	/** AT+DEUI **/	
  {
    .string = AT DEUI,
		.size_string = sizeof(DEUI) - 1,
#ifndef NO_HELP
    .help_string = AT DEUI "    : Get or set the Device ID",
#endif
    .get = at_deui_get,
    .set = at_deui_set,
    .run = at_return_error,
  }, 
		/** AT+FDR **/	
	{
    .string = AT FDR,
		.size_string = sizeof(FDR) - 1,
#ifndef NO_HELP
    .help_string = AT FDR "     : Reset Parameters to Factory Default",
#endif
    .get = at_return_error,
    .set = at_return_error,
    .run = at_fdr_run,
  },
		/** AT+TDC **/	
	{
    .string = AT TDC,
		.size_string = sizeof(TDC) - 1,
#ifndef NO_HELP
    .help_string = AT TDC "     : Get or set the application data transmission interval in s",
#endif
    .get = at_tdc_get,
    .set = at_tdc_set,
    .run = at_return_error,
  },
	/** AT+PWORD **/
	{
    .string = AT PWORD,
		.size_string = sizeof(PWORD) - 1,
#ifndef NO_HELP
    .help_string = AT PWORD "   : Get or set the System password",
#endif
    .get = at_pword_get,
    .set = at_pword_set,
    .run = at_return_error,
  },
		/** AT+CFG **/	
	{
    .string = AT CFG,
		.size_string = sizeof(CFG) - 1,
#ifndef NO_HELP
    .help_string = AT CFG "     : Print all settings",
#endif
    .get = at_return_error,
    .set = at_return_error,
    .run = at_cfg_run,
  },
		/** AT+APN **/	
	{
    .string = AT APN,
		.size_string = sizeof(APN) - 1,
#ifndef NO_HELP
    .help_string = AT APN "     : Get or set the APN",
#endif
    .get = at_apn_get,
    .set = at_apn_set,
    .run = at_return_error,
  },
		/** AT+AUNAME **/	
	{
    .string = AT AUNAME,
		.size_string = sizeof(AUNAME) - 1,
#ifndef NO_HELP
    .help_string = AT AUNAME "     : Get or set the APN username",
#endif
    .get = at_apnuname_get,
    .set = at_apnuname_set,
    .run = at_return_error,
  },
		/** AT+APWD **/	
	{
    .string = AT APWD,
		.size_string = sizeof(APWD) - 1,
#ifndef NO_HELP
    .help_string = AT APWD "     : Get or set the APN password",
#endif
    .get = at_apnpwd_get,
    .set = at_apnpwd_set,
    .run = at_return_error,
  },  
		/** AT+SERVADDR **/	
	{
    .string = AT SERVADDR,
		.size_string = sizeof(SERVADDR) - 1,
#ifndef NO_HELP
    .help_string = AT SERVADDR ": Get or Set the Server address",
#endif
    .get = at_servaddr_get,
    .set = at_servaddr_set,
    .run = at_return_error,
  },
		/** AT+CLIENT **/	
	{
    .string = AT CLIENT,
		.size_string = sizeof(CLIENT) - 1,
#ifndef NO_HELP
    .help_string = AT CLIENT "  : Get or Set the MQTT clientID",
#endif
    .get = at_client_get,
    .set = at_client_set,
    .run = at_return_error,
  },	
	/** AT+UNAME **/	
	{
    .string = AT UNAME,
		.size_string = sizeof(UNAME) - 1,
#ifndef NO_HELP
    .help_string = AT UNAME "   : Get or Set the MQTT Username",
#endif
    .get = at_uname_get,
    .set = at_uname_set,
    .run = at_return_error,
  },
	/** AT+PWD **/	
	{
    .string = AT PWD,
		.size_string = sizeof(PWD) - 1,
#ifndef NO_HELP
    .help_string = AT PWD "     : Get or Set the MQTT password",
#endif
    .get = at_pwd_get,
    .set = at_pwd_set,
    .run = at_return_error,
  },
	/** AT+PUBTOPIC **/	
	{
    .string = AT PUBTOPIC,
		.size_string = sizeof(PUBTOPIC) - 1,
#ifndef NO_HELP
    .help_string = AT PUBTOPIC ": Get or set MQTT publishing topic",
#endif
    .get = at_pubtopic_get,
    .set = at_pubtopic_set,
    .run = at_return_error,
  },
	/** AT+SUBTOPIC **/	
	{
    .string = AT SUBTOPIC,
		.size_string = sizeof(SUBTOPIC) - 1,
#ifndef NO_HELP
    .help_string = AT SUBTOPIC ": Get or set MQTT subscription topic",
#endif
    .get = at_subtopic_get,
    .set = at_subtopic_set,
    .run = at_return_error,
  },
	/** AT+5VT **/	
	{
    .string = AT _5VT,
		.size_string = sizeof(_5VT) - 1,
#ifndef NO_HELP
    .help_string = AT _5VT "     : Get or Set extend the time of 5V power",
#endif
    .get = at_5vt_get,
    .set = at_5vt_set,
    .run = at_return_error,
  },
			/** AT+PRO **/	
	{
    .string = AT PRO,
		.size_string = sizeof(PRO) - 1,
#ifndef NO_HELP
    .help_string = AT PRO "     : Get or Set usage agreement (1:COAP,2:UDP,3:MQTT,4:TCP)",
#endif
    .get = at_pro_get,
    .set = at_pro_set,
    .run = at_return_error,
  },
			/** AT+RXDL **/	
	{
    .string = AT RXDL,
		.size_string = sizeof(RXDL) - 1,
#ifndef NO_HELP
    .help_string = AT RXDL "    : Get or Set the receiving time",
#endif
    .get = at_rxdl_get,
    .set = at_rxdl_set,
    .run = at_return_error,
  },
			/** AT+GETSENSORVALUE **/	
	{
    .string = AT GETSENSORVALUE,
		.size_string = sizeof(GETSENSORVALUE) - 1,
#ifndef NO_HELP
    .help_string = AT GETSENSORVALUE "     : Returns the current sensor measurement",
#endif
    .get = at_return_error,
    .set = at_getsensorvalue_set,
    .run = at_return_error,
  },
				/** AT+DNSCFG **/	
/* 	{
    .string = AT DNSCFG,
		.size_string = sizeof(DNSCFG) - 1,
#ifndef NO_HELP
    .help_string = AT DNSCFG "  : Get or Set DNS Server",
#endif
    .get = at_dnscfg_get,
    .set = at_dnscfg_set,
    .run = at_return_error,
  }, */
				/** AT+TLSMOD **/	
	{
    .string = AT TLSMOD,
		.size_string = sizeof(TLSMOD) - 1,
#ifndef NO_HELP
    .help_string = AT TLSMOD "  : Get or Set the TLS mode ",
#endif
    .get = at_tlsmod_get,
    .set = at_tlsmod_set,
    .run = at_return_error,
  },
				/** AT+SLEEP **/	
	{
    .string = AT SLEEP,
		.size_string = sizeof(SLEEP) - 1,
#ifndef NO_HELP
    .help_string = AT SLEEP "  : Set the sleep mode ",
#endif
    .get = at_return_error,
    .set = at_return_error,
    .run = at_sleep_run,
  },
				/** AT+MQOS **/	
	{
    .string = AT MQOS,
		.size_string = sizeof(MQOS) - 1,
#ifndef NO_HELP
    .help_string = AT MQOS "  : Set the QoS level of MQTT",
#endif
    .get = at_mqos_get,
    .set = at_mqos_set,
    .run = at_return_error,
  },
 				/** AT+GTIME **/	
	{
    .string = AT GTIME,
		.size_string = sizeof(GTIME) - 1,
#ifndef NO_HELP
    .help_string = AT GTIME "  : Extend the time to turn on GNSS",
#endif
    .get = at_gtime_get,
    .set = at_gtime_set,
    .run = at_return_error,
  },
				/** AT+GPS **/	
	{
    .string = AT QGPS,
		.size_string = sizeof(QGPS) - 1,
#ifndef NO_HELP
    .help_string = AT QGPS "  : Turn off and on GPS",
#endif
    .get = at_gps_get,
    .set = at_gps_set,
    .run = at_return_error,
  },
		/** AT+QGTDC **/	
	{
    .string = AT QGTDC,
		.size_string = sizeof(QGTDC) - 1,
#ifndef NO_HELP
    .help_string = AT QGTDC "     : Get or set GPS positioning interval in units of h",
#endif
    .get = at_gtdc_get,
    .set = at_gtdc_set,
    .run = at_return_error,
  }, 
 				/** AT+IOTMOD **/			
	{
	  .string = AT IOTMOD,
    .size_string = sizeof(AT IOTMOD) - 1,
#ifndef NO_HELP
    .help_string = AT IOTMOD ": Configure Network Category to be Searched for under LTE RAT",
#endif
    .get = at_iotmod_get,
    .set = at_iotmod_set,
    .run = at_return_error,
	}, 

	{
	  .string = AT PDTA,
    .size_string = sizeof(AT PDTA) - 1,
#ifndef NO_HELP
    .help_string = "AT"AT PDTA ": Print the sector data from start page to stop page\r\n",
#endif
    .get = at_return_error,
    .set = at_PDTA_set,
    .run = at_return_error,
	},
	
	{
	  .string = AT PLDTA,
    .size_string = sizeof(AT PLDTA) - 1,
#ifndef NO_HELP
    .help_string = "AT"AT PLDTA ": Print the last few sets of data\r\n",
#endif
    .get = at_return_error,
    .set = at_PLDTA_set,
    .run = at_return_error,
	},
	
	{
	  .string = AT CLRDTA,
    .size_string = sizeof(AT CLRDTA) - 1,
#ifndef NO_HELP
    .help_string = "AT"AT CLRDTA ": Clear the storage, record position back to 1st\r\n",
#endif
    .get = at_return_error,
    .set = at_return_error,
    .run = at_CLRDTA_run,
	},
      	/** AT+UDPMOD **/			
	{
	  .string = AT UDPMOD,
    .size_string = sizeof(AT UDPMOD) - 1,
#ifndef NO_HELP
    .help_string = AT UDPMOD ": Get or set UDP working mode",
#endif
    .get = at_udpmod_get,
    .set = at_udpmod_set,
    .run = at_return_error,
	},
      	/** AT+SFNT **/			
	{
	  .string = AT SFNT,
    .size_string = sizeof(AT SFNT) - 1,
#ifndef NO_HELP
    .help_string = AT SFNT ": Get or set search for network time",
#endif
    .get = at_sfnt_get,
    .set = at_sfnt_set,
    .run = at_return_error,
	},
			/** AT+LDATA **/	
	{
    .string = AT LDATA,
		.size_string = sizeof(LDATA) - 1,
#ifndef NO_HELP
    .help_string = AT LDATA "   : Get the last upload data",
#endif
    .get = at_ldata_get,
    .set = at_return_error,
    .run = at_return_error,
  },
	{
	  .string = AT REDPT,
    .size_string = sizeof(AT REDPT) - 1,
#ifndef NO_HELP
    .help_string = AT REDPT ": Get or Set the function of reconnecting the network to send data",
#endif
    .get = at_redpt_get,
    .set = at_redpt_set,
    .run = at_return_error,
	},
	{
	  .string = AT DEBUG,
    .size_string = sizeof(AT DEBUG) - 1,
#ifndef NO_HELP
    .help_string = AT DEBUG ": Get or Set the debug mode",
#endif
    .get = at_debug_get,
    .set = at_debug_set,
    .run = at_return_error,
	},  
	{
	  .string = AT QCOPS,
    .size_string = sizeof(AT QCOPS) - 1,
#ifndef NO_HELP
    .help_string = AT QCOPS ": Get or set operator code",
#endif
    .get = at_cops_get,
    .set = at_cops_set,
    .run = at_return_error,
	},

 	{
	  .string = AT CALMOD,
    .size_string = sizeof(AT CALMOD) - 1,
#ifndef NO_HELP
    .help_string = AT CALMOD ": Set the calibration mode(0:Disable ABC calibration;1:Enable ABC calibration mode)",
#endif
    .get = at_calmode_get,
    .set = at_calmode_set,
    .run = at_return_error,
	},  
	{
	  .string = AT CALCMD,
    .size_string = sizeof(AT CALCMD) - 1,
#ifndef NO_HELP
    .help_string = AT CALCMD ": Set calibration command",
#endif
    .get = at_return_error,
    .set = at_calcommand_set,
    .run = at_return_error,
	}, 
  	{
	  .string = AT TEMPALARM,
    .size_string = sizeof(AT TEMPALARM) - 1,
#ifndef NO_HELP
    .help_string = AT TEMPALARM ": Get or Set alarm of bme280temp",
#endif
    .get = at_tempalarm_get,
    .set = at_tempalarm_set,
    .run = at_return_error,
	},    
  	{
	  .string = AT CO2ALARM,
    .size_string = sizeof(AT CO2ALARM) - 1,
#ifndef NO_HELP
    .help_string = AT CO2ALARM ": Get or Set alarm of co2",
#endif
    .get = at_co2alarm_get,
    .set = at_co2alarm_set,
    .run = at_return_error,
	},  
  	{
	  .string = AT ATDC,
    .size_string = sizeof(AT ATDC) - 1,
#ifndef NO_HELP
    .help_string = AT ATDC ": Get or set the application minimum alarm interval in min",
#endif
    .get = at_atdc_get,
    .set = at_atdc_set,
    .run = at_return_error,
	},  
 				/** AT+GETLOG **/	
	{
    .string = AT GETLOG,
		.size_string = sizeof(GETLOG) - 1,
#ifndef NO_HELP
    .help_string = AT GETLOG "  : Print serial port logs",
#endif
    .get = at_return_error,
    .set = at_getlog_set,
    .run = at_getlog_run,
  },   
				/** AT+UPGRADE **/	
	{
    .string = AT UPGRADE,
		.size_string = sizeof(UPGRADE) - 1,
#ifndef NO_HELP
    .help_string = AT UPGRADE "  : OTA upgrade. ",
#endif
    .get = at_return_error,
    .set = at_upgrade_set,
    .run = at_return_error,
  },  
};
void space_fun(char *str);
ATEerror_t ATInsPro( char* at);
#endif