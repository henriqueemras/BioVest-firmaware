#include "drivers/ad8232/ad8232.hpp"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

static const char *TAG = "AD8232_DRIVER";
static adc_oneshot_unit_handle_t adc1_handle = NULL;

AD8232::AD8232(gpio_num_t lo_plus_pin, gpio_num_t lo_minus_pin)
    : m_lo_plus(lo_plus_pin), m_lo_minus(lo_minus_pin) {}

esp_err_t AD8232::init() {
    // 1. Configure LO+ and LO- digital input pins
    gpio_config_t io_conf = {};
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = (1ULL << m_lo_plus) | (1ULL << m_lo_minus);
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    esp_err_t err = gpio_config(&io_conf);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure LO+/LO- GPIO pins");
        return err;
    }

    // 2. Configure ADC1 Oneshot Unit
    if (adc1_handle == NULL) {
        adc_oneshot_unit_init_cfg_t init_config = {
            .unit_id = ADC_UNIT_1,
            .clk_src = ADC_RTC_CLK_SRC_DEFAULT,
        };
        err = adc_oneshot_new_unit(&init_config, &adc1_handle);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to initialize ADC1 Unit");
            return err;
        }

        adc_oneshot_chan_cfg_t config = {
            .bitwidth = ADC_BITWIDTH_12,
            .atten = ADC_ATTEN_DB_12, // Full 0 - 3.3V voltage range
        };
        err = adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_6, &config); // GPIO 34
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to configure ADC1 Channel 6 (GPIO 34)");
            return err;
        }
    }

    ESP_LOGI(TAG, "AD8232 ECG Driver initialized (ADC1_CH6 / GPIO34 | LO+: GPIO%d | LO-: GPIO%d)",
             m_lo_plus, m_lo_minus);
    return ESP_OK;
}

AD8232Data AD8232::read(uint8_t oversample_count) {
    AD8232Data data;
    data.lead_off_positive = (gpio_get_level(m_lo_plus) == 1);
    data.lead_off_negative = (gpio_get_level(m_lo_minus) == 1);

    if (!data.is_connected()) {
        data.raw_adc = 0;
        data.voltage_mv = 0.0f;
        return data;
    }

    uint32_t adc_sum = 0;
    int raw = 0;
    uint8_t valid_samples = 0;

    for (uint8_t i = 0; i < oversample_count; i++) {
        if (adc1_handle && adc_oneshot_read(adc1_handle, ADC_CHANNEL_6, &raw) == ESP_OK) {
            adc_sum += raw;
            valid_samples++;
        }
    }

    if (valid_samples > 0) {
        data.raw_adc = (uint16_t)(adc_sum / valid_samples);
        data.voltage_mv = (data.raw_adc * 3300.0f) / 4095.0f;
    } else {
        data.raw_adc = 0;
        data.voltage_mv = 0.0f;
    }

    return data;
}
