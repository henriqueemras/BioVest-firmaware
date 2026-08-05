#pragma once

#include <cstdint>
#include "esp_err.h"
#include "driver/i2c.h"

class MAX30205 {
public:
    MAX30205(i2c_port_t i2c_port = I2C_NUM_0, uint8_t dev_addr = 0x48);
    esp_err_t init(gpio_num_t sda_pin = GPIO_NUM_21, gpio_num_t scl_pin = GPIO_NUM_22, uint32_t clk_speed = 100000);
    esp_err_t read_temperature(float &temp_celsius);

private:
    i2c_port_t m_port;
    uint8_t m_addr;
};
