/*
 * SPDX-FileCopyrightText: 2026 Nguyễn Hữu Trung Sơn
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <stdio.h>
#include "sensor.h"

esp_err_t sensor_read(sensor_t *sensor, sensor_reading_t *out)
{
    if (!sensor || !sensor->ops || !out) {
        return ESP_ERR_INVALID_ARG;
    }
    return sensor->ops->read(sensor, out);
}

esp_err_t sensor_next_mode(sensor_t *sensor)
{
    if (!sensor || !sensor->ops) {
        return ESP_ERR_INVALID_ARG;
    }
    return sensor->ops->next_mode ? sensor->ops->next_mode(sensor) : ESP_ERR_NOT_SUPPORTED;
}

const char *sensor_mode_name(const sensor_t *sensor)
{
    return (sensor && sensor->ops && sensor->ops->mode_name) ? sensor->ops->mode_name(sensor) : "";
}

esp_err_t sensor_reading_to_json(const sensor_reading_t *reading, const char *device_id,
                                 const char *mode, char *buf, size_t size)
{
    if (!reading || !device_id || !mode || !buf) {
        return ESP_ERR_INVALID_ARG;
    }

    int len = snprintf(buf, size, "{\"device_id\":\"%s\",\"mode\":\"%s\"", device_id, mode);

    for (size_t i = 0; i < reading->count && len >= 0 && (size_t)len < size; i++) {
        int n = snprintf(buf + len, size - len, ",\"%s\":%.2f",
                         reading->channels[i].key, reading->channels[i].value);
        len = (n < 0) ? n : len + n;
    }

    if (len < 0 || (size_t)len + 2 > size) {
        return ESP_ERR_INVALID_SIZE;
    }
    buf[len] = '}';
    buf[len + 1] = '\0';
    return ESP_OK;
}
