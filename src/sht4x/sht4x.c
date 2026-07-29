#include "I2C_A/I2C_A.h"
#include "sht4x.h"
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>

static float gxht30_temp_record=10;
static uint8_t communication_buffer[6] = {0};
static uint8_t _i2c_address;

uint8_t SHT40_I2C_Write_Len(uint8_t addr,uint8_t reg,uint8_t len,const uint8_t *buf)
{
    uint8_t i;
    TMP117_I2C_Start();
     TMP117_I2C_SendByte((addr<<1)|0); 
    if(TMP117_I2C_WaitAck())          
    {
        TMP117_I2C_Stop();
        return 1;
    }          
    for(i=0;i<len;i++)
    {
         TMP117_I2C_SendByte(buf[i]); 
        if(TMP117_I2C_WaitAck())      
        {
            TMP117_I2C_Stop();
            return 1;
        }
    }
    TMP117_I2C_Stop();
    return 0;
} 

uint8_t SHT40_I2C_Read_Len(uint8_t addr,uint8_t reg,uint8_t len,uint8_t *buf)
{             		
	  TMP117_I2C_Start();                
     TMP117_I2C_SendByte((addr<<1)|1); 
    TMP117_I2C_WaitAck();
				
    while(len)
    {
        if(len==1)*buf=TMP117_I2C_ReadByte(0);
		else *buf=TMP117_I2C_ReadByte(1);		
		len--;
		buf++;  
    }
    TMP117_I2C_Stop();                 
    return 0;      
}

void sht4x_get_data(sht4x_data_t *sht4x_data)
{
	uint8_t error;
  uint8_t times = 0;
	
	do
	{
		times++;
	  error = sht4x_measure_high_precision_ticks(&sht4x_data->temp_sht,&sht4x_data->hum_sht);
	}while(times < 4 && error != NO_ERROR);

  if(error != NO_ERROR || sht4x_data->temp_sht-gxht30_temp_record>30 || sht4x_data->temp_sht-gxht30_temp_record<-30)
	{
		error = sht4x_soft_reset();
		times = 0;
		
		do
		{
			times++;
			error = sht4x_measure_high_precision_ticks(&sht4x_data->temp_sht,&sht4x_data->hum_sht);
		}while(times < 4 && error != NO_ERROR);
	}
	
  if(error == NO_ERROR)
	{

		if(sht4x_data->temp_sht>125)
		{
			sht4x_data->temp_sht=125;
		}
		else if(sht4x_data->temp_sht<-40)
		{
			sht4x_data->temp_sht=-40;
		}
		
		if(sht4x_data->hum_sht>100)
		{
			sht4x_data->hum_sht=100;
		}
		else if(sht4x_data->hum_sht<0)
		{
			sht4x_data->hum_sht=0;
		}
		
		gxht30_temp_record=sht4x_data->temp_sht;
	}
	else
	{
		sht4x_data->temp_sht=327.67;
		sht4x_data->hum_sht=3276.7;
	}	
}

float sht4x_signal_temperature(uint16_t temperature_ticks) 
{
    float temperature = 0.0;
    temperature = (float)(temperature_ticks);
    temperature = ((temperature * 175.0) / 65535.0) - 45.0;
    return temperature;
}

float sht4x_signal_humidity(uint16_t humidity_ticks) 
{
    float humidity = 0.0;
    humidity = (float)(humidity_ticks);
    humidity = ((humidity * 125.0) / 65535.0) - 6.0;
    return humidity;
}

uint16_t sensirion_common_bytes_to_uint16_t(const uint8_t* bytes) 
{
    return (uint16_t)bytes[0] << 8 | (uint16_t)bytes[1];
}

uint32_t sensirion_common_bytes_to_uint32_t(const uint8_t* bytes) 
{
    return (uint32_t)bytes[0] << 24 | (uint32_t)bytes[1] << 16 |
           (uint32_t)bytes[2] << 8 | (uint32_t)bytes[3];
}

void sht4x_init(uint8_t i2c_address) 
{
    _i2c_address = i2c_address;
}

int16_t sht4x_serial_number(uint32_t* serial_number) 
{
    int16_t local_error = NO_ERROR;
    uint8_t* buffer_ptr = communication_buffer;
    uint16_t local_offset = 0;
    local_offset =
        sensirion_i2c_add_command8_to_buffer(buffer_ptr, local_offset, 0x89);
    local_error =
        sensirion_i2c_write_data(_i2c_address, buffer_ptr, local_offset);
    if (local_error != NO_ERROR) {
        return local_error;
    }
    k_sleep(K_MSEC(10));
    local_error = sensirion_i2c_read_data_inplace(_i2c_address, buffer_ptr, 4);
    if (local_error != NO_ERROR) {
        return local_error;
    }
    *serial_number = sensirion_common_bytes_to_uint32_t(&buffer_ptr[0]);
    return local_error;
}

int16_t sht4x_soft_reset(void) 
{
    int16_t local_error = NO_ERROR;
    uint8_t* buffer_ptr = communication_buffer;
    uint16_t local_offset = 0;
    local_offset =
        sensirion_i2c_add_command8_to_buffer(buffer_ptr, local_offset, 0x94);
    local_error =
        sensirion_i2c_write_data(_i2c_address, buffer_ptr, local_offset);
    if (local_error != NO_ERROR) {
        return local_error;
    }
    k_sleep(K_MSEC(10));
    return local_error;
}

int16_t sht4x_measure_high_precision_ticks(float* temperature, float* humidity) 
{
	  uint16_t temperature_ticks=0,humidity_ticks=0;
    int16_t local_error = NO_ERROR;
    uint8_t* buffer_ptr = communication_buffer;
    uint16_t local_offset = 0;
    local_offset =
        sensirion_i2c_add_command8_to_buffer(buffer_ptr, local_offset, 0xfd);
    local_error =
        sensirion_i2c_write_data(_i2c_address, buffer_ptr, local_offset);
    if (local_error != NO_ERROR) {
        return local_error;
    }
    k_sleep(K_MSEC(20));
    local_error = sensirion_i2c_read_data_inplace(_i2c_address, buffer_ptr, 4);
    if (local_error != NO_ERROR) {
        return local_error;
    }
    temperature_ticks = sensirion_common_bytes_to_uint16_t(&buffer_ptr[0]);
    humidity_ticks = sensirion_common_bytes_to_uint16_t(&buffer_ptr[2]);
		*temperature=sht4x_signal_temperature(temperature_ticks);		
		*humidity =sht4x_signal_humidity(humidity_ticks);		
    return local_error;
}

uint8_t sensirion_i2c_generate_crc(const uint8_t* data, uint16_t count) 
{
    uint16_t current_byte;
    uint8_t crc = CRC8_INIT;
    uint8_t crc_bit;

    /* calculates 8-Bit checksum with given polynomial */
    for (current_byte = 0; current_byte < count; ++current_byte) {
        crc ^= (data[current_byte]);
        for (crc_bit = 8; crc_bit > 0; --crc_bit) {
            if (crc & 0x80)
                crc = (crc << 1) ^ CRC8_POLYNOMIAL;
            else
                crc = (crc << 1);
        }
    }
    return crc;
}

int8_t sensirion_i2c_check_crc(const uint8_t* data, uint16_t count,uint8_t checksum) 
{
    if (sensirion_i2c_generate_crc(data, count) != checksum)
        return CRC_ERROR;
    return NO_ERROR;
}

uint16_t sensirion_i2c_add_command8_to_buffer(uint8_t* buffer, uint16_t offset,uint8_t command) 
{
    buffer[offset++] = command;
    return offset;
}

int16_t sensirion_i2c_write_data(uint8_t address, const uint8_t* data,uint16_t data_length) 
{
    return SHT40_I2C_Write_Len(address,0,data_length,data);
}

int16_t sensirion_i2c_read_data_inplace(uint8_t address, uint8_t* buffer,uint16_t expected_data_length) 
{
    int16_t error;
    uint16_t i, j;
    uint16_t size = (expected_data_length / SENSIRION_WORD_SIZE) *
                    (SENSIRION_WORD_SIZE + CRC8_LEN);

    if (expected_data_length % SENSIRION_WORD_SIZE != 0) {
        return BYTE_NUM_ERROR;
    }

		error = SHT40_I2C_Read_Len(address,0,size,buffer);
    if (error) {
        return error;
    }

    for (i = 0, j = 0; i < size; i += SENSIRION_WORD_SIZE + CRC8_LEN) {

        error = sensirion_i2c_check_crc(&buffer[i], SENSIRION_WORD_SIZE,
                                        buffer[i + SENSIRION_WORD_SIZE]);
        if (error) {
            return error;
        }
        buffer[j++] = buffer[i];
        buffer[j++] = buffer[i + 1];
    }

    return NO_ERROR;
}
