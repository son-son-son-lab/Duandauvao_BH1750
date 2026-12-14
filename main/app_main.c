/*
 * SPDX-FileCopyrightText: 2026 Nguyễn Hữu Trung Sơn
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/*
 * Light IoT: read a sensor, print the value and upload it to an HTTP server.
 * This file only wires components together; it has no sensor-specific code.
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "sdkconfig.h"

#include "app_console.h"
#include "buttons.h"
#include "i2c_bus.h"
#include "sensor.h"
#include "telemetry.h"
#include "wifi_sta.h"

#define JSON_MAX_LEN        192
#define UPLOAD_QUEUE_LEN    8

enum { BUTTON_MODE, BUTTON_WIFI, BUTTON_COUNT };

static const char *TAG = "app";

static QueueHandle_t s_upload_queue;

/* Uploading runs in its own task so a slow server never stalls sampling or buttons */
static void upload_task(void *arg)
{
    char json[JSON_MAX_LEN];
    while (true) {
        if (xQueueReceive(s_upload_queue, json, portMAX_DELAY) == pdTRUE && wifi_sta_is_connected()) {
            telemetry_post_json(json);      /* Errors are logged by the component */
        }
    }
}

static void sample(sensor_t *sensor)
{
    sensor_reading_t reading = {0};
    esp_err_t err = sensor_read(sensor, &reading);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s read failed: %s", sensor->name, esp_err_to_name(err));
        return;
    }

    char json[JSON_MAX_LEN];
    err = sensor_reading_to_json(&reading, CONFIG_APP_DEVICE_ID, sensor_mode_name(sensor), json, sizeof(json));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "cannot serialize: %s", esp_err_to_name(err));
        return;
    }

    if (!app_console_is_quiet()) {
        printf("%s\n", json);
    }
    if (wifi_sta_is_connected() && xQueueSend(s_upload_queue, json, 0) != pdTRUE) {
        ESP_LOGW(TAG, "upload queue full, sample dropped");
    }
}

static void on_button(size_t button, sensor_t *sensor)
{
    esp_err_t err = ESP_OK;
    if (button == BUTTON_MODE) {
        err = sensor_next_mode(sensor);
        ESP_LOGI(TAG, "mode: %s", sensor_mode_name(sensor));
    } else if (button == BUTTON_WIFI) {
        err = wifi_sta_apply();
    }
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "button action failed: %s", esp_err_to_name(err));
    }
}

static void init_nvs(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

void app_main(void)
{
    init_nvs();
    ESP_ERROR_CHECK(wifi_sta_init(CONFIG_APP_WIFI_MAX_RETRY));

    static const telemetry_config_t telemetry = {
        .host = CONFIG_APP_SERVER_HOST,
        .port = CONFIG_APP_SERVER_PORT,
        .path = "/api/readings",
        .timeout_ms = CONFIG_APP_HTTP_TIMEOUT_MS,
    };
    ESP_ERROR_CHECK(telemetry_init(&telemetry));

    i2c_master_bus_handle_t i2c_bus;
    ESP_ERROR_CHECK(i2c_bus_create(I2C_NUM_0, CONFIG_APP_I2C_SDA_GPIO, CONFIG_APP_I2C_SCL_GPIO, &i2c_bus));

    static sensor_t sensor;
    ESP_ERROR_CHECK(sensor_create(i2c_bus, &sensor));

    static const gpio_num_t button_gpios[BUTTON_COUNT] = {
        [BUTTON_MODE] = CONFIG_APP_BUTTON_MODE_GPIO,
        [BUTTON_WIFI] = CONFIG_APP_BUTTON_WIFI_GPIO,
    };
    ESP_ERROR_CHECK(buttons_init(button_gpios, BUTTON_COUNT));

    s_upload_queue = xQueueCreate(UPLOAD_QUEUE_LEN, JSON_MAX_LEN);
    ESP_ERROR_CHECK(s_upload_queue ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(xTaskCreate(upload_task, "upload", 4096, NULL, 4, NULL) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);

    ESP_ERROR_CHECK(app_console_start());

    const TickType_t period = pdMS_TO_TICKS(CONFIG_APP_SAMPLE_PERIOD_MS);
    while (true) {
        sample(&sensor);

        /* Wait for the next sample while staying responsive to the buttons */
        const TickType_t start = xTaskGetTickCount();
        TickType_t elapsed = 0;
        size_t button;
        while (elapsed < period && buttons_wait_press(&button, period - elapsed)) {
            on_button(button, &sensor);
            if (button == BUTTON_MODE) {
                break;      /* Sample immediately in the new mode */
            }
            elapsed = xTaskGetTickCount() - start;
        }
    }
}
