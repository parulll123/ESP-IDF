#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"

#include "max6675.h"

#define TAG "MAX6675_APP"

/* ================================
   SPI PIN CONFIGURATION (ESP32)
   ================================ */
#define PIN_NUM_MISO  19
#define PIN_NUM_MOSI  -1    // Not used (read-only device)
#define PIN_NUM_CLK   18
#define PIN_NUM_CS    5

void app_main(void)
{
    esp_err_t ret;

    /* =====================================================
       1️⃣ CONFIGURE SPI BUS
       ===================================================== */

    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_NUM_MISO,
        .mosi_io_num = PIN_NUM_MOSI,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 2   // Only 16-bit data
    };

    ret = spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_DISABLED);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SPI bus init failed");
        return;
    }

    /* =====================================================
       2️⃣ CONFIGURE SPI DEVICE (MAX6675)
       ===================================================== */

    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 1000000,   // 1 MHz (safe under 4.3 MHz max)
        .mode = 0,                   // SPI Mode 0 (CPOL=0, CPHA=0)
        .spics_io_num = -1,          // Manual CS control
        .queue_size = 1
    };

    spi_device_handle_t spi;
    ret = spi_bus_add_device(SPI2_HOST, &devcfg, &spi);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SPI device add failed");
        return;
    }

    /* =====================================================
       3️⃣ INITIALIZE MAX6675 LIBRARY
       ===================================================== */

    max6675_t sensor;

    ret = max6675_init(&sensor, spi, PIN_NUM_CS);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "MAX6675 init failed");
        return;
    }

    ESP_LOGI(TAG, "MAX6675 initialized");

    /* =====================================================
       4️⃣ READ LOOP
       ===================================================== */

    while (1) {

        float temperature = 0.0;

        max6675_status_t status = max6675_read(&sensor, &temperature);

        if (status == MAX6675_OK) {
            ESP_LOGI(TAG, "Temperature: %.2f °C", temperature);
        }
        else if (status == MAX6675_ERROR_OPEN_TC) {
            ESP_LOGW(TAG, "Thermocouple OPEN detected!");
        }
        else {
            ESP_LOGE(TAG, "SPI read error");
        }

        vTaskDelay(pdMS_TO_TICKS(1000));  // Read every 1 second
    }
}
