/*
 * SPDX-FileCopyrightText: 2026 Son
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/* Small helper over the ESP-IDF i2c_master driver: one bus, any number of devices */
#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Create a master bus with the internal pull-ups enabled. */
esp_err_t i2c_bus_create(i2c_port_num_t port, gpio_num_t sda, gpio_num_t scl,
                         i2c_master_bus_handle_t *out_bus);

/** Add a 7-bit address device to the bus. */
esp_err_t i2c_bus_add_device(i2c_master_bus_handle_t bus, uint16_t address, uint32_t speed_hz,
                             i2c_master_dev_handle_t *out_dev);

#ifdef __cplusplus
}
#endif
