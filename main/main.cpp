#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_log.h"
#include "nvs_flash.h"

// BioVest Per-Driver Subdirectory Includes
#include "drivers/ad8232/ad8232.hpp"
#include "drivers/max30205/max30205.hpp"

static const char *TAG = "BIOVEST_MAIN";

// Global Sensor Objects
static AD8232 ecg_sensor(GPIO_NUM_32, GPIO_NUM_33); // LO+, LO-
static MAX30205 temp_sensor(I2C_NUM_0, 0x48);        // I2C_NUM_0, Addr 0x48

// FreeRTOS Task running on Core 1 (Sensors Sampling Task @ 100Hz)
void sensor_task(void *pvParameters) {
    TickType_t last_wake_time = xTaskGetTickCount();
    const TickType_t frequency = pdMS_TO_TICKS(10); // 10ms = 100Hz
    uint32_t sample_counter = 0;
    float current_temp = 0.0f;

    while (1) {
        // 1. Sample Heart Rate / ECG (AD8232)
        AD8232Data ecg_data = ecg_sensor.read(4); // 4x oversampling

        // 2. Sample Skin Temperature (MAX30205) once every 100 cycles (every 1 second)
        if (sample_counter % 100 == 0) {
            temp_sensor.read_temperature(current_temp);
        }

        // 3. Log sensor readings every 200 cycles (every 2 seconds) for debug monitor
        if (sample_counter % 200 == 0) {
            if (ecg_data.is_connected()) {
                ESP_LOGI("SENSOR_TASK", "[Core %d] ECG ADC: %4u | Voltage: %6.1f mV | Temp: %.2f °C",
                         xPortGetCoreID(), ecg_data.raw_adc, ecg_data.voltage_mv, current_temp);
            } else {
                ESP_LOGW("SENSOR_TASK", "[Core %d] [AD8232] LEADS OFF DETECTED (LO+: %d, LO-: %d) | Temp: %.2f °C",
                         xPortGetCoreID(), ecg_data.lead_off_positive, ecg_data.lead_off_negative, current_temp);
            }
        }

        sample_counter++;
        vTaskDelayUntil(&last_wake_time, frequency);
    }
}

// FreeRTOS Task running on Core 0 (Telemetry & BLE Task)
void telemetry_task(void *pvParameters) {
    uint32_t count = 0;
    while (1) {
        ESP_LOGI("TELEMETRY_TASK", "[Core %d] Heartbeat #%lu | Free Heap: %lu bytes",
                 xPortGetCoreID(), (unsigned long)count++, (unsigned long)esp_get_free_heap_size());
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

extern "C" void app_main(void) {
    // 1. Initialize NVS (Non-Volatile Storage)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_LOGI(TAG, "==================================================");
    ESP_LOGI(TAG, "   BioVest Smart Compression Vest - Firmware      ");
    ESP_LOGI(TAG, "==================================================");

    // 2. Print ESP32 System Information
    esp_chip_info_t chip_info;
    uint32_t flash_size;
    esp_chip_info(&chip_info);
    
    ESP_LOGI(TAG, "IDF Version: %s", esp_get_idf_version());
    ESP_LOGI(TAG, "CPU Cores: %d | Silicon Revision: %d", chip_info.cores, chip_info.revision);
    
    if (esp_flash_get_size(NULL, &flash_size) == ESP_OK) {
        ESP_LOGI(TAG, "Flash Memory Size: %lu MB", (unsigned long)(flash_size / (1024 * 1024)));
    }

    // 3. Initialize Hardware Drivers
    ESP_LOGI(TAG, "Initializing hardware sensor drivers...");
    ESP_ERROR_CHECK(ecg_sensor.init());
    ESP_ERROR_CHECK(temp_sensor.init(GPIO_NUM_21, GPIO_NUM_22, 100000));

    // 4. Launch Dual-Core FreeRTOS Tasks
    xTaskCreatePinnedToCore(sensor_task, "sensor_task", 4096, NULL, 5, NULL, 1);
    xTaskCreatePinnedToCore(telemetry_task, "telemetry_task", 4096, NULL, 4, NULL, 0);

    ESP_LOGI(TAG, "Initialization complete. FreeRTOS Tasks running on Dual-Core.");
}
