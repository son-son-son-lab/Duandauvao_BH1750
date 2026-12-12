/*
 * SPDX-FileCopyrightText: 2026 Son
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/* Wi-Fi station with credentials stored in NVS */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Start Wi-Fi and connect with the saved credentials, if any. NVS must be initialized. */
esp_err_t wifi_sta_init(uint8_t max_retry);

/** Validate and save credentials. They take effect on wifi_sta_apply(). */
esp_err_t wifi_sta_set_credentials(const char *ssid, const char *password);

/** Reload the saved credentials and reconnect. */
esp_err_t wifi_sta_apply(void);

/** True once an IP address has been obtained. */
bool wifi_sta_is_connected(void);

#ifdef __cplusplus
}
#endif
