#ifndef MAX6675_H
#define MAX6675_H

/**
 * @file max6675.h
 * @brief Library interface for MAX6675 Thermocouple Converter
 *        using ESP-IDF SPI framework
 */

#include <stdio.h>
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================
   MACRO & CONSTANT
   ============================================================ */

/**
 * @brief Resolution of MAX6675 temperature data
 * Datasheet: 0.25 °C per bit
 */
#define MAX6675_RESOLUTION   0.25

/**
 * @brief Minimum conversion delay (ms)
 * Datasheet conversion time ≈ 220 ms
 */
#define MAX6675_CONVERSION_TIME_MS   220

/* ============================================================
   ERROR STATUS ENUM
   ============================================================ */

/**
 * @brief Status return for MAX6675 operations
 */
typedef enum {
    MAX6675_OK = 0,
    MAX6675_ERROR_OPEN_TC,     // Thermocouple open
    MAX6675_ERROR_SPI,         // SPI communication failed
    MAX6675_ERROR_TIMEOUT
} max6675_status_t;

/* ============================================================
   SENSOR HANDLE STRUCT
   ============================================================ */

/**
 * @brief MAX6675 device structure
 * Stores SPI handle and chip select pin
 */
typedef struct {
    spi_device_handle_t spi;   // SPI device handle
    gpio_num_t cs_pin;         // Chip Select pin
} max6675_t;

/* ============================================================
   FUNCTION PROTOTYPES
   ============================================================ */

/**
 * @brief Initialize MAX6675 device
 * 
 * @param dev Pointer to MAX6675 structure
 * @param spi SPI device handle
 * @param cs_pin GPIO used for Chip Select
 * 
 * @return ESP_OK if success
 */
esp_err_t max6675_init(max6675_t *dev,
                       spi_device_handle_t spi,
                       gpio_num_t cs_pin);

/**
 * @brief Read temperature from MAX6675
 * 
 * This function performs:
 *  - 16-bit SPI read
 *  - Data parsing
 *  - Open thermocouple detection
 *  - Temperature conversion to Celsius
 * 
 * @param dev Pointer to MAX6675 structure
 * @param temperature Pointer to store result (°C)
 * 
 * @return max6675_status_t
 */
max6675_status_t max6675_read(max6675_t *dev,
                              float *temperature);

#ifdef __cplusplus
}
#endif

#endif /* MAX6675_H */
