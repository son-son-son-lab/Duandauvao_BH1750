/*
 * SPDX-FileCopyrightText: 2026 Son
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/* Debounced active-low push buttons (GPIO to GND, internal pull-up) */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "driver/gpio.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BUTTONS_MAX 8

/** Configure the GPIOs and start the polling task. Call once. */
esp_err_t buttons_init(const gpio_num_t *gpios, size_t count);

/** Wait for a press. `index` is the position of the button in the GPIO array. */
bool buttons_wait_press(size_t *index, TickType_t ticks_to_wait);

#ifdef __cplusplus
}
#endif
