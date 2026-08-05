#include "drivers/max30205/max30205.hpp"
#include "esp_log.h"

static const char *TAG = "MAX30205_DRIVER";
#define MAX30205_REG_TEMP 0x00

MAX30205::MAX30205(i2c_port_t i2c_port, uint8_t dev_addr)
    : m_port(i2c_port), m_addr(dev_addr) {}

esp_err_t MAX30205::init(gpio_num_t sda_pin, gpio_num_t scl_pin, uint32_t clk_speed) {
    i2c_config_t conf = {};
    conf.mode = I2C_MODE_MASTER;
    conf.sda_io_num = sda_pin;
    conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
    conf.scl_io_num = scl_pin;
    conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
    conf.master.clk_speed = clk_speed;
    
    esp_err_t err = i2c_param_config(m_port, &conf);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C param config failed (err: 0x%X)", err);
        return err;
    }

    err = i2c_driver_install(m_port, conf.mode, 0, 0, 0);
    if (err == ESP_ERR_INVALID_STATE) {
        // I2C driver already installed by another device on the same bus
        err = ESP_OK;
    }
    
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "MAX30205 Temp Driver initialized on I2C port %d (SDA: %d, SCL: %d, Addr: 0x%02X)",
                 m_port, sda_pin, scl_pin, m_addr);
    } else {
        ESP_LOGE(TAG, "I2C driver install failed (err: 0x%X)", err);
    }
    return err;
}

esp_err_t MAX30205::read_temperature(float &temp_celsius) {
    uint8_t reg = MAX30205_REG_TEMP;
    uint8_t data[2] = {0};

    esp_err_t err = i2c_master_write_read_device(m_port, m_addr, &reg, 1, data, 2, pdMS_TO_TICKS(100));
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Failed to read temperature from MAX30205 (err: 0x%X / Addr 0x%02X)", err, m_addr);
        temp_celsius = 0.0f;
        return err;
    }

    // Combine MSB and LSB (16-bit 2's complement value)
    int16_t raw = (int16_t)((data[0] << 8) | data[1]);
    temp_celsius = raw * 0.00390625f; // 1 / 256 degrees C resolution
    return ESP_OK;
}
