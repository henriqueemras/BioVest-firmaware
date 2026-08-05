#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_log.h"
#include "nvs_flash.h"

static const char *TAG = "BIOVEST_MAIN";

// FreeRTOS Task running on Core 1 (Sensors)
void sensor_task(void *pvParameters) {
    uint32_t count = 0;
    while (1) {
        ESP_LOGI("SENSOR_TASK", "[Core %d] Cycle #%lu | BioVest Sensor Loop Active | Free Heap: %lu bytes",
                 xPortGetCoreID(), (unsigned long)count++, (unsigned long)esp_get_free_heap_size());
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

// FreeRTOS Task running on Core 0 (Telemetry & BLE)
void telemetry_task(void *pvParameters) {
    uint32_t count = 0;
    while (1) {
        ESP_LOGI("TELEMETRY_TASK", "[Core %d] Cycle #%lu | BioVest Telemetry Heartbeat",
                 xPortGetCoreID(), (unsigned long)count++);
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

    // 3. Launch Dual-Core FreeRTOS Tasks
    xTaskCreatePinnedToCore(sensor_task, "sensor_task", 4096, NULL, 5, NULL, 1);
    xTaskCreatePinnedToCore(telemetry_task, "telemetry_task", 4096, NULL, 4, NULL, 0);

    ESP_LOGI(TAG, "Initialization complete. FreeRTOS Scheduler running.");
}
