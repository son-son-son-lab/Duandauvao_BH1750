/*
 * SPDX-FileCopyrightText: 2026 Son
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "bh1750.h"
#include "bh1750_esp.h"

static const char *TAG = "example";

void app_main(void)
{
    const i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = 21,
        .scl_io_num = 22,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus));

    const i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BH1750_I2C_ADDR_LOW,
        .scl_speed_hz = 100000,
    };
    static bh1750_esp_ctx_t ctx = {.timeout_ms = 1000};
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dev_config, &ctx.i2c_dev));

    bh1750_dev_t sensor;
    const bh1750_hal_t hal = bh1750_esp_hal(&ctx);
    bh1750_status_t st = bh1750_init(&sensor, &hal, BH1750_MODE_CONT_H);
    if (st != BH1750_OK) {
        ESP_LOGE(TAG, "init failed: %s", bh1750_status_to_str(st));
        return;
    }

    while (true) {
        float lux;
        st = bh1750_read(&sensor, NULL, &lux);
        if (st == BH1750_OK) {
            ESP_LOGI(TAG, "%.2f lx", lux);
        } else {
            ESP_LOGE(TAG, "read failed: %s", bh1750_status_to_str(st));
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
