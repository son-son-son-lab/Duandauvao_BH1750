/*
 * SPDX-FileCopyrightText: 2026 Son
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/* sensor.h backend for the BH1750 */
#include "esp_check.h"
#include "sdkconfig.h"
#include "bh1750.h"
#include "bh1750_esp.h"
#include "i2c_bus.h"
#include "sensor.h"

static const char *TAG = "sensor_bh1750";

typedef struct {
    bh1750_dev_t dev;
    bh1750_esp_ctx_t esp;
    bh1750_mode_t mode;
} backend_t;

static backend_t s_backend;

static esp_err_t to_esp_err(bh1750_status_t st)
{
    switch (st) {
    case BH1750_OK:           return ESP_OK;
    case BH1750_ERR_PARAM:    return ESP_ERR_INVALID_ARG;
    case BH1750_ERR_NOT_INIT: return ESP_ERR_INVALID_STATE;
    default:                  return ESP_FAIL;
    }
}

static esp_err_t start(backend_t *b)
{
    const bh1750_hal_t hal = bh1750_esp_hal(&b->esp);
    return to_esp_err(bh1750_init(&b->dev, &hal, b->mode));
}

static esp_err_t read_lux(sensor_t *sensor, sensor_reading_t *out)
{
    backend_t *b = sensor->ctx;

    /* Recover if the sensor was missing or unplugged at start-up */
    if (!b->dev.initialized) {
        ESP_RETURN_ON_ERROR(start(b), TAG, "sensor not responding");
    }

    float lux;
    bh1750_status_t st = bh1750_read(&b->dev, NULL, &lux);
    if (st != BH1750_OK) {
        b->dev.initialized = false;     /* Re-initialize on the next read */
        return to_esp_err(st);
    }

    out->count = 1;
    out->channels[0] = (sensor_channel_t) {.key = "lux", .unit = "lx", .value = lux};
    return ESP_OK;
}

static esp_err_t next_mode(sensor_t *sensor)
{
    backend_t *b = sensor->ctx;
    b->mode = (bh1750_mode_t)((b->mode + 1) % BH1750_MODE_MAX);
    b->dev.initialized = false;
    return start(b);
}

static const char *mode_name(const sensor_t *sensor)
{
    const backend_t *b = sensor->ctx;
    return bh1750_mode_to_str(b->mode);
}

static const sensor_ops_t s_ops = {
    .read = read_lux,
    .next_mode = next_mode,
    .mode_name = mode_name,
};

esp_err_t sensor_create(i2c_master_bus_handle_t bus, sensor_t *out)
{
    ESP_RETURN_ON_FALSE(bus && out, ESP_ERR_INVALID_ARG, TAG, "invalid argument");

    s_backend.mode = BH1750_MODE_CONT_H;
    s_backend.esp.timeout_ms = CONFIG_APP_I2C_TIMEOUT_MS;
    ESP_RETURN_ON_ERROR(i2c_bus_add_device(bus, CONFIG_APP_BH1750_ADDR, CONFIG_APP_I2C_FREQ_HZ,
                                           &s_backend.esp.i2c_dev),
                        TAG, "cannot add I2C device");

    *out = (sensor_t) {.name = "BH1750", .ops = &s_ops, .ctx = &s_backend};

    if (start(&s_backend) != ESP_OK) {
        ESP_LOGW(TAG, "not detected, will retry on each read");
    }
    return ESP_OK;
}
