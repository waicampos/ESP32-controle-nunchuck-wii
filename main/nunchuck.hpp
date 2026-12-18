#pragma once

#include <cstdint>
#include "driver/i2c_master.h"
#include "esp_err.h"

// Dados lidos do Nunchuck do Wii
struct NunchuckData {
    uint8_t  joy_x;   // 0..255 (centro ~128)
    uint8_t  joy_y;   // 0..255 (centro ~128)
    uint16_t accel_x; // 0..1023 (10 bits)
    uint16_t accel_y; // 0..1023
    uint16_t accel_z; // 0..1023
    bool     btn_c;   // true = pressionado
    bool     btn_z;   // true = pressionado
};

// Driver do Nunchuck (I2C, endereço 0x52), modo não criptografado.
class Nunchuck {
public:
    static constexpr uint16_t ADDRESS = 0x52;

    Nunchuck(gpio_num_t sda, gpio_num_t scl, uint32_t freq_hz = 100000);
    ~Nunchuck();

    // Configura o barramento I2C e inicializa o Nunchuck
    esp_err_t begin();

    // Lê os 6 bytes de dados e decodifica em `out`
    esp_err_t read(NunchuckData &out);

private:
    esp_err_t handshake();

    gpio_num_t sda_;
    gpio_num_t scl_;
    uint32_t freq_hz_;
    i2c_master_bus_handle_t bus_ = nullptr;
    i2c_master_dev_handle_t dev_ = nullptr;
};
