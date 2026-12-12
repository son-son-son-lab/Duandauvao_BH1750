/*
 * SPDX-FileCopyrightText: 2026 Son
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/* HTTP JSON uploader with mDNS host resolution. Knows nothing about the sensor. */
#pragma once

#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char *host;       /*!< mDNS host name (without .local) or IPv4 address */
    uint16_t port;
    const char *path;       /*!< e.g. "/api/readings" */
    int timeout_ms;
} telemetry_config_t;

/** Call after the network stack is up. The strings must stay valid. */
esp_err_t telemetry_init(const telemetry_config_t *config);

/** POST a JSON document. Succeeds on any 2xx answer. */
esp_err_t telemetry_post_json(const char *json);

#ifdef __cplusplus
}
#endif
