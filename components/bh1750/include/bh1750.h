/*
 * SPDX-FileCopyrightText: 2026 Son
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/**
 * @file
 * @brief Portable driver for the ROHM BH1750FVI ambient light sensor.
 *
 * The driver has no platform dependency. I2C and delay functions are injected
 * through @ref bh1750_hal_t, so it can run on any MCU or in a host unit test.
 * A ready-made ESP-IDF binding is provided in port/esp.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BH1750_I2C_ADDR_LOW     0x23    /*!< ADDR pin low or floating */
#define BH1750_I2C_ADDR_HIGH    0x5C    /*!< ADDR pin high */

/** Driver status codes */
typedef enum {
    BH1750_OK = 0,              /*!< Success */
    BH1750_ERR_PARAM = -1,      /*!< Invalid argument */
    BH1750_ERR_I2C = -2,        /*!< I2C transfer failed */
    BH1750_ERR_NOT_INIT = -3,   /*!< Device not initialized */
} bh1750_status_t;

/** Measurement modes */
typedef enum {
    BH1750_MODE_CONT_H = 0,     /*!< Continuous, 1 lx */
    BH1750_MODE_CONT_H2,        /*!< Continuous, 0.5 lx */
    BH1750_MODE_CONT_L,         /*!< Continuous, 4 lx */
    BH1750_MODE_ONCE_H,         /*!< One-time, 1 lx */
    BH1750_MODE_ONCE_H2,        /*!< One-time, 0.5 lx */
    BH1750_MODE_ONCE_L,         /*!< One-time, 4 lx */
    BH1750_MODE_MAX,
} bh1750_mode_t;

/** Platform functions required by the driver */
typedef struct {
    int (*i2c_write)(void *ctx, const uint8_t *data, size_t len);  /*!< Return 0 on success */
    int (*i2c_read)(void *ctx, uint8_t *data, size_t len);         /*!< Return 0 on success */
    void (*delay_ms)(void *ctx, uint32_t ms);                      /*!< Block at least `ms` */
    void *ctx;                                                     /*!< Passed to every callback */
} bh1750_hal_t;

/** Device handle. Allocate one per sensor; fields are private to the driver. */
typedef struct {
    bh1750_hal_t hal;
    bh1750_mode_t mode;
    bool initialized;
} bh1750_dev_t;

/** Initialize the sensor and select a measurement mode. */
bh1750_status_t bh1750_init(bh1750_dev_t *dev, const bh1750_hal_t *hal, bh1750_mode_t mode);

/** Change the measurement mode. */
bh1750_status_t bh1750_set_mode(bh1750_dev_t *dev, bh1750_mode_t mode);

/**
 * @brief Take one reading in the current mode.
 *
 * One-time modes are triggered automatically and block for the conversion time.
 *
 * @param dev Device handle
 * @param[out] raw Raw register value, may be NULL
 * @param[out] lux Illuminance in lux, may be NULL
 */
bh1750_status_t bh1750_read(bh1750_dev_t *dev, uint16_t *raw, float *lux);

/** Power the sensor down and invalidate the handle. */
bh1750_status_t bh1750_deinit(bh1750_dev_t *dev);

/** Convert a raw value to lux for the given mode. */
float bh1750_raw_to_lux(uint16_t raw, bh1750_mode_t mode);

/** Short identifier such as "CONT_H", or "UNKNOWN". */
const char *bh1750_mode_to_str(bh1750_mode_t mode);

/** Status code name, for logging. */
const char *bh1750_status_to_str(bh1750_status_t status);

#ifdef __cplusplus
}
#endif
