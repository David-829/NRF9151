#ifndef __FLASH_ERASEPROGRAM_H__
#define __FLASH_ERASEPROGRAM_H__
#include <stdint.h>

#define FLASH_BASE      ((uint32_t)0x00000000) /*!< The Flash base address */
#define FLASH_PAGE_SIZE   4096
#define FLASH_USER_START_ADDR_CONFIG   (0x000f5000)        /* Start @ of user Flash area store config */
#define FLASH_USER_END_ADDR            (0x000f6000)   

#define FLASH_USER_Pword_CONFIG         (0x000f6000)        
#define FLASH_USER_Pword_END_ADDR       (0x000f7000)   
/**
 * 52KB
 * 
 */	
#define FLASH_SENSOR_DATA_START_ADDR   (0x000e8000)          
#define FLASH_SENSOR_DATA_END_ADDR     (0x000f5000)
/*
 * 10KB
 */	
#define FLASH_USER_START_DATALOG   (0x000f7000)          
#define FLASH_USER_END_DATALOG     (0x000f9800)

void init_flash_devices(void);
void  FLASH_program(uint32_t offset, uint8_t * data, uint16_t len);
void  FLASH_erase_devices(uint32_t offset, uint32_t size);

uint8_t read_data_on_flash_buff(uint16_t address_start,uint16_t address_end);
uint8_t read_data_on_flash_buff_last_sets_data(uint8_t status,uint32_t address_start,uint16_t last_sets_data);

uint32_t find_addr_first_after_systemreset(uint32_t addr);
void  FLASH_erase_all_sensor_data_storage(uint32_t page_address);
uint32_t find_addr(uint32_t addr);
uint32_t store_sensor_data(uint32_t add,uint8_t *sensor_data);

void  FLASH_erase_all_serial_log_storage(uint32_t page_address);
uint32_t find_addr_first_after_serial_log(uint32_t addr);
uint32_t find_serial_log_addr(uint32_t addr);
uint32_t store_serial_log_data(uint32_t add,uint8_t *serial_log);
void Serial_log_Print(void);
uint32_t FLASH_read(uint32_t Address);
#endif