/*
 * SPDX-FileCopyrightText: 2026 Nguyễn Hữu Trung Sơn
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_check.h"
#include "buttons.h"

#define POLL_MS             10
#define DEBOUNCE_SAMPLES    3   /* A level must be stable for 30 ms */

static const char *TAG = "buttons";

static gpio_num_t s_gpios[BUTTONS_MAX];
static size_t s_count;
static QueueHandle_t s_queue;

static void buttons_task(void *arg)
{
    int stable[BUTTONS_MAX];
    int changed[BUTTONS_MAX] = {0};

    for (size_t i = 0; i < s_count; i++) {
        stable[i] = gpio_get_level(s_gpios[i]);
    }

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(POLL_MS));
        for (size_t i = 0; i < s_count; i++) {
            int level = gpio_get_level(s_gpios[i]);
            if (level == stable[i]) {
                changed[i] = 0;
            } else if (++changed[i] >= DEBOUNCE_SAMPLES) {
                stable[i] = level;
                changed[i] = 0;
                if (level == 0) {
                    ESP_LOGD(TAG, "GPIO%d pressed", s_gpios[i]);
                    xQueueSend(s_queue, &i, 0);     /* Drop the event if full */
                }
            }
        }
    }
}

esp_err_t buttons_init(const gpio_num_t *gpios, size_t count)
{
    ESP_RETURN_ON_FALSE(gpios && count > 0 && count <= BUTTONS_MAX, ESP_ERR_INVALID_ARG,
                        TAG, "invalid argument");
    ESP_RETURN_ON_FALSE(!s_queue, ESP_ERR_INVALID_STATE, TAG, "already initialized");

    gpio_config_t config = {
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    for (size_t i = 0; i < count; i++) {
        config.pin_bit_mask |= 1ULL << gpios[i];
    }
    ESP_RETURN_ON_ERROR(gpio_config(&config), TAG, "gpio_config failed");

    memcpy(s_gpios, gpios, count * sizeof(gpios[0]));
    s_count = count;
    s_queue = xQueueCreate(8, sizeof(size_t));
    ESP_RETURN_ON_FALSE(s_queue, ESP_ERR_NO_MEM, TAG, "no queue");
    ESP_RETURN_ON_FALSE(xTaskCreate(buttons_task, "buttons", 3072, NULL, 5, NULL) == pdPASS,
                        ESP_ERR_NO_MEM, TAG, "no task");
    return ESP_OK;
}

bool buttons_wait_press(size_t *index, TickType_t ticks_to_wait)
{
    return s_queue && index && xQueueReceive(s_queue, index, ticks_to_wait) == pdTRUE;
}
