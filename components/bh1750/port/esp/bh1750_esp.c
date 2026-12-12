/*
 * SPDX-FileCopyrightText: 2026 Son
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "bh1750_esp.h"

static const char *TAG = "bh1750_esp";

static int esp_write(void *ctx, const uint8_t *data, size_t len)
{
    const bh1750_esp_ctx_t *c = ctx;
    esp_err_t err = i2c_master_transmit(c->i2c_dev, data, len, c->timeout_ms);
    if (err != ESP_OK) {
        /* Keep the ESP-IDF error visible: the portable driver only reports ERR_I2C */
        ESP_LOGD(TAG, "write 0x%02x: %s", data[0], esp_err_to_name(err));
    }
    return err == ESP_OK ? 0 : -1;
}

static int esp_read(void *ctx, uint8_t *data, size_t len)
{
    const bh1750_esp_ctx_t *c = ctx;
    esp_err_t err = i2c_master_receive(c->i2c_dev, data, len, c->timeout_ms);
    if (err != ESP_OK) {
        ESP_LOGD(TAG, "read: %s", esp_err_to_name(err));
    }
    return err == ESP_OK ? 0 : -1;
}

static void esp_delay(void *ctx, uint32_t ms)
{
    (void)ctx;
    /* +1 tick so the wait is never shorter than requested */
    vTaskDelay(pdMS_TO_TICKS(ms) + 1);
}

bh1750_hal_t bh1750_esp_hal(bh1750_esp_ctx_t *ctx)
{
    return (bh1750_hal_t) {
        .i2c_write = esp_write,
        .i2c_read = esp_read,
        .delay_ms = esp_delay,
        .ctx = ctx,
    };
}
