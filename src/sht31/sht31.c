#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/i2c.h>
#include "sht31.h"
#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(user_sht31, CONFIG_SLM_LOG_LEVEL);

static bool is_sleeping = false;
const struct device *i2c_dev = DEVICE_DT_GET(DT_NODELABEL(arduino_i2c));

static uint8_t crc8(const uint8_t *data, uint8_t len) {
    uint8_t crc = 0xFF;
    for (uint8_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 8; bit > 0; --bit) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x31;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}


int sht31_init(const struct device *i2c_dev) {
    if (!device_is_ready(i2c_dev)) {
        LOG_ERR("I2C device not ready\n");
        return -1;
    }
    return 0;
}

uint8_t sht3x_Detect(void)
{
	uint8_t sht3x_state_send[2]={0xF3,0x2D};
	uint8_t sht3x_state_recieve[2]={0};
	i2c_write(i2c_dev,sht3x_state_send,2,SHT30_ADDR);
	i2c_read(i2c_dev,sht3x_state_recieve,2,SHT30_ADDR);
//	printk("%.2x %.2x",sht3x_state_recieve[0],sht3x_state_recieve[1]);
	if(sht3x_state_recieve[0]!=0 || sht3x_state_recieve[1]!=0)
		return 1;
	return 0;
}

int sht31_read(const struct device *i2c_dev, float *temperature, float *humidity) {
    uint8_t tx_buf[2] = {SHT30_MEASURE_HIGHREP_SINGLE >> 8, SHT30_MEASURE_HIGHREP_SINGLE & 0xFF};
    uint8_t rx_buf[SHT30_READ_LEN];


    int write_ret = i2c_write(i2c_dev, tx_buf, sizeof(tx_buf), SHT30_ADDR);
    if (write_ret != 0) {
        LOG_ERR("Failed to send measurement command: %d\n", write_ret);
        return -1;
    } else {
        LOG_INF("Send measurement command success\n");
    }


    k_sleep(K_MSEC(15));


    int read_ret = i2c_read(i2c_dev, rx_buf, sizeof(rx_buf), SHT30_ADDR);
    if (read_ret != 0) {
        LOG_ERR("Failed to read measurement result: %d\n", read_ret);
        return -1;
    } else {
        LOG_INF("Read measurement result success\n");
    }


    if (crc8(rx_buf, 2) != rx_buf[2]) {
        LOG_ERR("Temperature CRC check failed\n");
        return -1;
    } else {
        LOG_INF("Temperature CRC check success\n");
    }


    if (crc8(&rx_buf[3], 2) != rx_buf[5]) {
        LOG_ERR("Humidity CRC check failed\n");
        return -1;
    } else {
        LOG_INF("Humidity CRC check success\n");
    }


    LOG_INF("Raw temperature: 0x%02x%02x, Raw humidity: 0x%02x%02x\n", rx_buf[0], rx_buf[1], rx_buf[3], rx_buf[4]);


    uint16_t temp_raw = (rx_buf[0] << 8) | rx_buf[1];
    *temperature = -45.0 + (175.0 * temp_raw) / 0xFFFF;


    uint16_t humi_raw = (rx_buf[3] << 8) | rx_buf[4];
    *humidity = 100.0 * humi_raw / 0xFFFF;

    return 0;
}

int sht31_send_command(const struct device *i2c_dev,uint16_t command)
{
    if (!device_is_ready(i2c_dev)) {
        LOG_ERR("I2C device not ready\n");
        return -ENODEV;
    }

    uint8_t cmd_buf[2] = {command >> 8, command & 0xFF};
    
    int ret = i2c_write(i2c_dev, cmd_buf, sizeof(cmd_buf), SHT30_ADDR);
    if (ret < 0) {
        LOG_ERR("Failed to send command 0x%04X: %d\n", command, ret);
        return ret;
    }
    
    return 0;
}

int sht31_sleep(const struct device *i2c_dev)
{
    if (is_sleeping) {
        LOG_INF("SHT31 is already in sleep mode\n");
        return 0;
    }

    int ret = sht31_send_command(i2c_dev,SHT31_CMD_SLEEP);
    if (ret == 0) {
        is_sleeping = true;
    } else {
        LOG_ERR("Failed to put SHT31 to sleep: %d\n", ret);
    }
    
    return ret;
}

void sht31Data(float* tem,float* hum)
{
    float temperature, humidity;
    int ret = sht31_read(i2c_dev, &temperature, &humidity);
    if (ret == 0) {
            printk("temp: %0.2f°C, hum: %0.2f%%\n", temperature, humidity);

    } else {
            LOG_ERR("Failed to read SHT31 data %d\n", ret);
        }	
    if (sht31_sleep(i2c_dev) == 0) {
            LOG_INF("SHT31 entered sleep mode\n");
        }	

        *tem=temperature;
        *hum=humidity;        
}