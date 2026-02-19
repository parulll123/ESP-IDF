/**
 * @file max6675.c
 * @brief Implementation of MAX6675 Thermocouple Converter
 *        using ESP-IDF SPI driver
 */

#include "max6675.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* ============================================================
   INTERNAL HELPER FUNCTION
   ============================================================ */

/**
 * @brief Perform SPI read of 16-bit data from MAX6675
 *
 * MAX6675 is a read-only SPI device.
 * Data is shifted out on SO pin when CS is LOW
 * and clock pulses are applied.
 *
 * @param dev Pointer to MAX6675 device structure
 * @param data Pointer to store raw 16-bit data
 *
 * @return ESP_OK if success
 */
static esp_err_t max6675_spi_read(max6675_t *dev, uint16_t *data)
{
    spi_transaction_t t;
    memset(&t, 0, sizeof(t));

    t.length = 16;           // MAX6675 outputs 16 bits
    t.rx_buffer = data;     // Only RX is used (read-only device)

    // Pull CS low to start communication
    gpio_set_level(dev->cs_pin, 0);

    esp_err_t ret = spi_device_transmit(dev->spi, &t);

    // Pull CS high to end communication
    gpio_set_level(dev->cs_pin, 1);

    return ret;
}

/* ============================================================
   PUBLIC FUNCTION IMPLEMENTATION
   ============================================================ */

/**
 * @brief Initialize MAX6675 device
 *
 * This function:
 *  - Stores SPI handle
 *  - Configures CS pin as output
 *  - Sets CS to idle HIGH state
 *
 * @param dev Pointer to MAX6675 structure
 * @param spi SPI device handle (already initialized)
 * @param cs_pin GPIO pin used as Chip Select
 *
 * @return ESP_OK if success
 */
esp_err_t max6675_init(max6675_t *dev,
                       spi_device_handle_t spi,
                       gpio_num_t cs_pin)
{
    if (dev == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    dev->spi = spi;
    dev->cs_pin = cs_pin;

    // Configure CS pin
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << cs_pin),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    // CS idle state is HIGH
    gpio_set_level(cs_pin, 1);

    return ESP_OK;
}

/**
 * @brief Read temperature from MAX6675
 *
 * Data format (16-bit):
 *  D15        : Dummy bit (always 0)
 *  D14 - D3   : 12-bit temperature data
 *  D2         : Open thermocouple detection
 *  D1         : Device ID (always 0)
 *  D0         : Tri-state
 *
 * Temperature resolution = 0.25 °C / bit
 *
 * @param dev Pointer to MAX6675 device structure
 * @param temperature Pointer to store temperature value (°C)
 *
 * @return max6675_status_t
 */
max6675_status_t max6675_read(max6675_t *dev,
                              float *temperature)
{
    uint16_t raw_data = 0;
    esp_err_t ret;

    if (dev == NULL || temperature == NULL) {
        return MAX6675_ERROR_SPI;
    }

    // MAX6675 conversion time is ~220 ms
    // Ensure enough delay between consecutive reads
    vTaskDelay(pdMS_TO_TICKS(MAX6675_CONVERSION_TIME_MS));

    // Read raw 16-bit data from sensor
    ret = max6675_spi_read(dev, &raw_data);
    if (ret != ESP_OK) {
        return MAX6675_ERROR_SPI;
    }

    /**
     * Bit D2 indicates open thermocouple condition.
     * If this bit is HIGH, the thermocouple is not connected.
     */
    if (raw_data & 0x0004) {
        return MAX6675_ERROR_OPEN_TC;
    }

    /**
     * Extract temperature data:
     *  - Shift right by 3 to remove D0–D2
     *  - Mask 12 bits (D14–D3)
     */
    uint16_t temp_raw = (raw_data >> 3) & 0x0FFF;

    /**
     * Convert raw data to Celsius.
     * Each bit represents 0.25 °C.
     */
    *temperature = temp_raw * MAX6675_RESOLUTION;

    return MAX6675_OK;
}
