/*
 * SPDX-FileCopyrightText: 2026 Son
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/**
 * @file
 * @brief Product-independent sensor interface.
 *
 * The application only uses this header. Supporting another sensor means adding
 * one backend file that implements sensor_create() and the operations table.
 */
#pragma once

#include <stddef.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SENSOR_MAX_CHANNELS 4

/** One measured quantity */
typedef struct {
    const char *key;    /*!< JSON field name, e.g. "lux" */
    const char *unit;   /*!< e.g. "lx" */
    float value;
} sensor_channel_t;

/** Result of one measurement */
typedef struct {
    sensor_channel_t channels[SENSOR_MAX_CHANNELS];
    size_t count;
} sensor_reading_t;

typedef struct sensor sensor_t;

/** Operations implemented by each backend. next_mode may be NULL. */
typedef struct {
    esp_err_t (*read)(sensor_t *sensor, sensor_reading_t *out);
    esp_err_t (*next_mode)(sensor_t *sensor);
    const char *(*mode_name)(const sensor_t *sensor);
} sensor_ops_t;

struct sensor {
    const char *name;
    const sensor_ops_t *ops;
    void *ctx;          /*!< Backend private data */
};

/** Create the sensor selected in menuconfig. Implemented by the backend. */
esp_err_t sensor_create(i2c_master_bus_handle_t bus, sensor_t *out);

esp_err_t sensor_read(sensor_t *sensor, sensor_reading_t *out);

/** Returns ESP_ERR_NOT_SUPPORTED if the sensor has a single mode. */
esp_err_t sensor_next_mode(sensor_t *sensor);

/** Current mode identifier, "" if the sensor has no modes. */
const char *sensor_mode_name(const sensor_t *sensor);

/**
 * @brief Serialize a reading: {"device_id":"..","mode":"..","<key>":value,...}
 *
 * @return ESP_ERR_INVALID_SIZE if the buffer is too small.
 */
esp_err_t sensor_reading_to_json(const sensor_reading_t *reading, const char *device_id,
                                 const char *mode, char *buf, size_t size);

#ifdef __cplusplus
}
#endif
