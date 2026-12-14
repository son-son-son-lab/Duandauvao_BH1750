/*
 * SPDX-FileCopyrightText: 2026 Nguyễn Hữu Trung Sơn
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "bh1750.h"

static const char *TAG = "example";

typedef struct {
    i2c_master_dev_handle_t i2c_dev;
    int timeout_ms;
} example_i2c_ctx_t;

static int esp_i2c_write(void *ctx, const uint8_t *data, size_t len)
{
    const example_i2c_ctx_t *i2c = ctx;
    esp_err_t err = i2c_master_transmit(i2c->i2c_dev, data, len, i2c->timeout_ms);
    if (err != ESP_OK) {
        ESP_LOGD(TAG, "write 0x%02x: %s", data[0], esp_err_to_name(err));
    }
    return err == ESP_OK ? 0 : -1;
}

static int esp_i2c_read(void *ctx, uint8_t *data, size_t len)
{
    const example_i2c_ctx_t *i2c = ctx;
    esp_err_t err = i2c_master_receive(i2c->i2c_dev, data, len, i2c->timeout_ms);
    if (err != ESP_OK) {
        ESP_LOGD(TAG, "read: %s", esp_err_to_name(err));
    }
    return err == ESP_OK ? 0 : -1;
}

static void esp_delay_ms(void *ctx, uint32_t ms)
{
    (void)ctx;
    vTaskDelay(pdMS_TO_TICKS(ms) + 1);
}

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
    static example_i2c_ctx_t i2c_ctx = {.timeout_ms = 1000};
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dev_config, &i2c_ctx.i2c_dev));

    bh1750_dev_t sensor;
    const bh1750_hal_t hal = {
        .i2c_write = esp_i2c_write,
        .i2c_read = esp_i2c_read,
        .delay_ms = esp_delay_ms,
        .ctx = &i2c_ctx,
    };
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
