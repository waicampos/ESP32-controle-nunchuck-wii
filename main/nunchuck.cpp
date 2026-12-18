#include "nunchuck.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_check.h"

static const char *TAG = "nunchuck";
static constexpr int TIMEOUT_MS = 50;

Nunchuck::Nunchuck(gpio_num_t sda, gpio_num_t scl, uint32_t freq_hz)
    : sda_(sda), scl_(scl), freq_hz_(freq_hz) {}

Nunchuck::~Nunchuck()
{
    if (dev_) i2c_master_bus_rm_device(dev_);
    if (bus_) i2c_del_master_bus(bus_);
}

esp_err_t Nunchuck::begin()
{
    i2c_master_bus_config_t bus_cfg = {};
    bus_cfg.i2c_port = -1;                 // seleção automática
    bus_cfg.sda_io_num = sda_;
    bus_cfg.scl_io_num = scl_;
    bus_cfg.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_cfg.glitch_ignore_cnt = 7;
    bus_cfg.flags.enable_internal_pullup = 1; // prefira pull-ups externos de 4,7k
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_cfg, &bus_), TAG, "i2c_new_master_bus");

    i2c_device_config_t dev_cfg = {};
    dev_cfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev_cfg.device_address = ADDRESS;
    dev_cfg.scl_speed_hz = freq_hz_;
    ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(bus_, &dev_cfg, &dev_), TAG, "add_device");

    esp_err_t err = i2c_master_probe(bus_, ADDRESS, TIMEOUT_MS);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Nunchuck não encontrado em 0x%02X (%s)", ADDRESS, esp_err_to_name(err));
        return err;
    }
    return handshake();
}

esp_err_t Nunchuck::handshake()
{
    // Inicialização "nova" (sem criptografia), funciona também com clones:
    // escreve 0x55 em 0xF0 e 0x00 em 0xFB.
    const uint8_t init1[] = {0xF0, 0x55};
    const uint8_t init2[] = {0xFB, 0x00};

    esp_err_t err = i2c_master_transmit(dev_, init1, sizeof(init1), TIMEOUT_MS);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(10));

    err = i2c_master_transmit(dev_, init2, sizeof(init2), TIMEOUT_MS);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(10));

    ESP_LOGI(TAG, "Nunchuck inicializado");
    return ESP_OK;
}

esp_err_t Nunchuck::read(NunchuckData &out)
{
    // Aponta para o registrador 0x00 e aguarda a conversão
    const uint8_t reg = 0x00;
    esp_err_t err = i2c_master_transmit(dev_, &reg, 1, TIMEOUT_MS);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(2)); // o Nunchuck precisa de um tempo entre escrita e leitura

    uint8_t d[6];
    err = i2c_master_receive(dev_, d, sizeof(d), TIMEOUT_MS);
    if (err != ESP_OK) return err;

    // Todos 0xFF geralmente indica que o Nunchuck perdeu a inicialização
    bool all_ff = true;
    for (uint8_t b : d) all_ff &= (b == 0xFF);
    if (all_ff) {
        handshake();
        return ESP_ERR_INVALID_RESPONSE;
    }

    // Byte 5: bit0 = Z, bit1 = C (0 = pressionado), bits 2..7 = LSBs do acelerômetro
    out.joy_x   = d[0];
    out.joy_y   = d[1];
    out.accel_x = (uint16_t(d[2]) << 2) | ((d[5] >> 2) & 0x03);
    out.accel_y = (uint16_t(d[3]) << 2) | ((d[5] >> 4) & 0x03);
    out.accel_z = (uint16_t(d[4]) << 2) | ((d[5] >> 6) & 0x03);
    out.btn_z   = !(d[5] & 0x01);
    out.btn_c   = !(d[5] & 0x02);
    return ESP_OK;
}
