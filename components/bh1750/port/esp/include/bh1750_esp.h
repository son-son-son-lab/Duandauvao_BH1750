/*
 * SPDX-FileCopyrightText: 2026 Son
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/* ESP-IDF (i2c_master driver) binding for the BH1750 driver */
#pragma once

#include "driver/i2c_master.h"
#include "bh1750.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Per-sensor context. Must stay valid as long as the device handle is used. */
typedef struct {
    i2c_master_dev_handle_t i2c_dev;    /*!< Device already added to the bus */
    int timeout_ms;                     /*!< Transfer timeout, -1 waits forever */
} bh1750_esp_ctx_t;

/** Build a HAL table that drives the sensor described by `ctx`. */
bh1750_hal_t bh1750_esp_hal(bh1750_esp_ctx_t *ctx);

#ifdef __cplusplus
}
#endif
