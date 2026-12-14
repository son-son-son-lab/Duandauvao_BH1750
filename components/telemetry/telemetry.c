/*
 * SPDX-FileCopyrightText: 2026 Nguyễn Hữu Trung Sơn
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <stdio.h>
#include <string.h>
#include "esp_check.h"
#include "esp_http_client.h"
#include "esp_netif_ip_addr.h"
#include "mdns.h"
#include "telemetry.h"

#define MDNS_TIMEOUT_MS 3000

static const char *TAG = "telemetry";

static telemetry_config_t s_config;
static esp_ip4_addr_t s_server_ip;      /* Cached, 0 means unresolved */

static esp_err_t resolve_host(void)
{
    if (s_server_ip.addr != 0) {
        return ESP_OK;
    }
    if (esp_netif_str_to_ip4(s_config.host, &s_server_ip) == ESP_OK) {
        return ESP_OK;                  /* Already an IPv4 address */
    }
    esp_err_t err = mdns_query_a(s_config.host, MDNS_TIMEOUT_MS, &s_server_ip);
    if (err != ESP_OK) {
        s_server_ip.addr = 0;
        ESP_LOGE(TAG, "cannot resolve %s.local: %s", s_config.host, esp_err_to_name(err));
    }
    return err;
}

esp_err_t telemetry_init(const telemetry_config_t *config)
{
    ESP_RETURN_ON_FALSE(config && config->host && config->path, ESP_ERR_INVALID_ARG,
                        TAG, "invalid argument");
    s_config = *config;
    return mdns_init();
}

esp_err_t telemetry_post_json(const char *json)
{
    ESP_RETURN_ON_FALSE(json && s_config.host, ESP_ERR_INVALID_STATE, TAG, "not ready");
    esp_err_t err = resolve_host();
    if (err != ESP_OK) {
        return err;
    }

    char url[128];
    snprintf(url, sizeof(url), "http://" IPSTR ":%u%s", IP2STR(&s_server_ip), s_config.port, s_config.path);

    const esp_http_client_config_t http_config = {
        .url = url,
        .method = HTTP_METHOD_POST,
        .timeout_ms = s_config.timeout_ms,
    };
    esp_http_client_handle_t client = esp_http_client_init(&http_config);
    ESP_RETURN_ON_FALSE(client, ESP_FAIL, TAG, "client init failed");

    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_post_field(client, json, strlen(json));

    err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        if (status < 200 || status >= 300) {
            ESP_LOGW(TAG, "server returned HTTP %d", status);
            err = ESP_ERR_INVALID_RESPONSE;
        } else {
            ESP_LOGD(TAG, "POST %s: %s", url, json);
        }
    } else {
        ESP_LOGE(TAG, "POST %s failed: %s", url, esp_err_to_name(err));
        s_server_ip.addr = 0;           /* The server may have a new address */
    }

    esp_http_client_cleanup(client);
    return err;
}
