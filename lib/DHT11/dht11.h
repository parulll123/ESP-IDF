#ifndef DHT11_H
#define DHT11_H

#include <stdint.h>
#include "driver/gpio.h"
#include "esp_err.h"

/* =========================================
   STRUCTURE PENYIMPAN DATA SENSOR
   ========================================= */
typedef struct {
    uint8_t humidity;       // Humidity integer
    uint8_t temperature;    // Temperature integer
} dht11_data_t;

/* =========================================
   FUNCTION DECLARATIONS
   ========================================= */

/**
 * @brief Inisialisasi GPIO DHT11
 * @param pin GPIO yang digunakan
 */
void dht11_init(gpio_num_t pin);

/**
 * @brief Membaca data humidity & temperature
 * @param data pointer struct hasil pembacaan
 * @return esp_err_t
 */
esp_err_t dht11_read(dht11_data_t *data);

#endif
