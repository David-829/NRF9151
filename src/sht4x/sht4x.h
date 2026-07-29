#ifndef SHT4X_H
#define SHT4X_H

#include <zephyr/types.h>


typedef struct{
	
	float temp_sht;
	float hum_sht;

} sht4x_data_t;

#define SHT40_I2C_ADDR_44 0x44
#define SHT40_I2C_ADDR_45 0x45
#define SHT41_I2C_ADDR_44 0x44
#define SHT41_I2C_ADDR_45 0x45
#define SHT45_I2C_ADDR_44 0x44
#define SHT45_I2C_ADDR_45 0x45

#define NO_ERROR 0
#define NOT_IMPLEMENTED_ERROR 31
#define SENSIRION_COMMAND_SIZE 2
#define SENSIRION_WORD_SIZE 2
#define SENSIRION_NUM_WORDS(x) (sizeof(x) / SENSIRION_WORD_SIZE)
#define SENSIRION_MAX_BUFFER_WORDS 32

#define CRC_ERROR 1
#define I2C_BUS_ERROR 2
#define I2C_NACK_ERROR 3
#define BYTE_NUM_ERROR 4

#define CRC8_POLYNOMIAL 0x31
#define CRC8_INIT 0xFF
#define CRC8_LEN 1

#define SENSIRION_COMMAND_SIZE 2
#define SENSIRION_WORD_SIZE 2
#define SENSIRION_NUM_WORDS(x) (sizeof(x) / SENSIRION_WORD_SIZE)
#define SENSIRION_MAX_BUFFER_WORDS 32

typedef enum {
    MEASURE_HIGH_PRECISION_TICKS_CMD_ID = 0xfd,
    MEASURE_MEDIUM_PRECISION_TICKS_CMD_ID = 0xf6,
    MEASURE_LOWEST_PRECISION_TICKS_CMD_ID = 0xe0,
    ACTIVATE_HIGHEST_HEATER_POWER_LONG_TICKS_CMD_ID = 0x39,
    ACTIVATE_HIGHEST_HEATER_POWER_SHORT_TICKS_CMD_ID = 0x32,
    ACTIVATE_MEDIUM_HEATER_POWER_LONG_TICKS_CMD_ID = 0x2f,
    ACTIVATE_MEDIUM_HEATER_POWER_SHORT_TICKS_CMD_ID = 0x24,
    ACTIVATE_LOWEST_HEATER_POWER_LONG_TICKS_CMD_ID = 0x1e,
    ACTIVATE_LOWEST_HEATER_POWER_SHORT_TICKS_CMD_ID = 0x15,
    SERIAL_NUMBER_CMD_ID = 0x89,
    SOFT_RESET_CMD_ID = 0x94,
} cmd_id_t;

void sht4x_get_data(sht4x_data_t *sht4x_data);
float sht4x_signal_temperature(uint16_t temperature_ticks);
float sht4x_signal_humidity(uint16_t humidity_ticks);
uint16_t sensirion_common_bytes_to_uint16_t(const uint8_t* bytes);
uint32_t sensirion_common_bytes_to_uint32_t(const uint8_t* bytes);
void sht4x_init(uint8_t i2c_address);
int16_t sht4x_serial_number(uint32_t* serial_number);
int16_t sht4x_soft_reset(void);
int16_t sht4x_measure_high_precision_ticks(float* temperature, float* humidity);
uint8_t sensirion_i2c_generate_crc(const uint8_t* data, uint16_t count);
int8_t sensirion_i2c_check_crc(const uint8_t* data, uint16_t count,uint8_t checksum);
uint16_t sensirion_i2c_add_command8_to_buffer(uint8_t* buffer, uint16_t offset,uint8_t command);
int16_t sensirion_i2c_write_data(uint8_t address, const uint8_t* data,uint16_t data_length);
int16_t sensirion_i2c_read_data_inplace(uint8_t address, uint8_t* buffer,uint16_t expected_data_length);
#endif
