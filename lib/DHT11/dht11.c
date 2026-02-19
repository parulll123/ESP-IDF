#include "dht11.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
/* =========================================
   VARIABEL GLOBAL INTERNAL
   ========================================= */

static gpio_num_t dht_pin;

/* =========================================
   FUNGSI DELAY MICROSECOND
   ESP-IDF delay µs pakai ets_delay_us
   ========================================= */
static void dht11_delay_us(uint32_t us)
{
    esp_rom_delay_us(us);
}

/* =========================================
   FUNGSI TUNGGU LEVEL PIN
   Untuk deteksi response & bit timing
   ========================================= */
static int wait_for_level(int level, uint32_t timeout_us)
{
    int64_t start = esp_timer_get_time();

    while (gpio_get_level(dht_pin) != level)
    {
        if ((esp_timer_get_time() - start) > timeout_us)
            return -1; // timeout
    }
    return 0;
}

/* =========================================
   INIT GPIO
   ========================================= */
void dht11_init(gpio_num_t pin)
{
    dht_pin = pin;

    gpio_set_direction(dht_pin, GPIO_MODE_OUTPUT);
    gpio_set_level(dht_pin, 1); // Idle HIGH
}

/* =========================================
   BACA 1 BIT DATA DHT11
   Berdasarkan durasi HIGH pulse
   ========================================= */
static int read_bit(void)
{
    /* Tunggu LOW 50 µs selesai */
    if (wait_for_level(1, 100) < 0)
        return -1;

    int64_t start = esp_timer_get_time();

    /* Tunggu HIGH selesai */
    if (wait_for_level(0, 100) < 0)
        return -1;

    int64_t duration = esp_timer_get_time() - start;

    /* 
       Jika durasi HIGH > ~50 µs → bit = 1
       Jika lebih pendek → bit = 0
    */
    return (duration > 50) ? 1 : 0;
}

/* =========================================
   FUNGSI UTAMA PEMBACAAN DHT11
   ========================================= */
esp_err_t dht11_read(dht11_data_t *data)
{
    if (!data) return ESP_ERR_INVALID_ARG;

    uint8_t bits[5] = {0};

    /* ================================
       1. START SIGNAL DARI MCU
       ================================ */

    gpio_set_direction(dht_pin, GPIO_MODE_OUTPUT);

    gpio_set_level(dht_pin, 0);
    vTaskDelay(pdMS_TO_TICKS(20));   // LOW ≥18 ms

    gpio_set_level(dht_pin, 1);
    dht11_delay_us(30);              // HIGH 20–40 µs

    gpio_set_direction(dht_pin, GPIO_MODE_INPUT);

    /* ================================
       2. RESPONSE DARI DHT11
       ================================ */

    if (wait_for_level(0, 100) < 0) return ESP_ERR_TIMEOUT;
    if (wait_for_level(1, 100) < 0) return ESP_ERR_TIMEOUT;
    if (wait_for_level(0, 100) < 0) return ESP_ERR_TIMEOUT;

    /* ================================
       3. BACA 40 BIT DATA
       ================================ */

    for (int i = 0; i < 40; i++)
    {
        int bit = read_bit();
        if (bit < 0) return ESP_ERR_TIMEOUT;

        bits[i / 8] <<= 1;
        bits[i / 8] |= bit;
    }

    /* ================================
       4. VALIDASI CHECKSUM
       ================================ */

    uint8_t checksum =
        bits[0] + bits[1] + bits[2] + bits[3];

    if (checksum != bits[4])
        return ESP_FAIL;

    /* ================================
       5. PARSING DATA
       ================================ */

    data->humidity    = bits[0];
    data->temperature = bits[2];

    return ESP_OK;
}
