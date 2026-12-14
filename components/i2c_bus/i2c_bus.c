/*
 * SPDX-FileCopyrightText: 2026 Nguyễn Hữu Trung Sơn
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "esp_check.h"
#include "i2c_bus.h"

static const char *TAG = "i2c_bus";

esp_err_t i2c_bus_create(i2c_port_num_t port, gpio_num_t sda, gpio_num_t scl,
                         i2c_master_bus_handle_t *out_bus)
{
    ESP_RETURN_ON_FALSE(out_bus, ESP_ERR_INVALID_ARG, TAG, "out_bus is NULL");

    const i2c_master_bus_config_t config = {
        .i2c_port = port,
        .sda_io_num = sda,
        .scl_io_num = scl,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&config, out_bus), TAG, "bus init failed");
    ESP_LOGI(TAG, "bus ready: SDA=%d SCL=%d", sda, scl);
    return ESP_OK;
}

esp_err_t i2c_bus_add_device(i2c_master_bus_handle_t bus, uint16_t address, uint32_t speed_hz,
                             i2c_master_dev_handle_t *out_dev)
{
    ESP_RETURN_ON_FALSE(bus && out_dev, ESP_ERR_INVALID_ARG, TAG, "invalid argument");

    const i2c_device_config_t config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = speed_hz,
    };
    return i2c_master_bus_add_device(bus, &config, out_dev);
}
