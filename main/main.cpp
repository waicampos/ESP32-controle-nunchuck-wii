#include <cstdio>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nunchuck.hpp"

// Ligações (ESP32-S3-WROOM-1 N16R8):
//   Nunchuck  ->  ESP32-S3
//   3V3 (+)   ->  3V3
//   GND (-)   ->  GND
//   SDA (D)   ->  GPIO8
//   SCL (C)   ->  GPIO9
// Recomenda-se pull-ups de 4,7k em SDA e SCL para 3V3.
// Evite GPIO26-32 (flash) e GPIO35-37 (PSRAM octal) nesta placa.
static constexpr gpio_num_t PIN_SDA = GPIO_NUM_8;
static constexpr gpio_num_t PIN_SCL = GPIO_NUM_9;

static const char *TAG = "main";

extern "C" void app_main(void)
{
    static Nunchuck nunchuck(PIN_SDA, PIN_SCL);

    while (nunchuck.begin() != ESP_OK) {
        ESP_LOGW(TAG, "Falha ao inicializar, tentando novamente em 1 s...");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }

    NunchuckData d{};
    while (true) {
        esp_err_t err = nunchuck.read(d);
        if (err == ESP_OK) {
            printf("JX:%3u JY:%3u | AX:%4u AY:%4u AZ:%4u | C:%d Z:%d\n",
                   d.joy_x, d.joy_y, d.accel_x, d.accel_y, d.accel_z,
                   d.btn_c, d.btn_z);
        } else {
            ESP_LOGW(TAG, "Erro de leitura: %s", esp_err_to_name(err));
        }
        vTaskDelay(pdMS_TO_TICKS(50)); // ~20 leituras por segundo
    }
}
