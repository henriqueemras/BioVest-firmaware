#pragma once

#include <cstdint>
#include "esp_err.h"
#include "driver/gpio.h"

struct AD8232Data {
    uint16_t raw_adc;       // 0 - 4095
    float voltage_mv;       // Calculated voltage in mV
    bool lead_off_positive; // LO+ status
    bool lead_off_negative; // LO- status
    
    bool is_connected() const {
        return !lead_off_positive && !lead_off_negative;
    }
};

class AD8232 {
public:
    AD8232(gpio_num_t lo_plus_pin = GPIO_NUM_32, gpio_num_t lo_minus_pin = GPIO_NUM_33);
    esp_err_t init();
    AD8232Data read(uint8_t oversample_count = 4);

private:
    gpio_num_t m_lo_plus;
    gpio_num_t m_lo_minus;
};
