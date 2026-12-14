/*
 * SPDX-FileCopyrightText: 2026 Nguyễn Hữu Trung Sơn
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <string.h>
#include "esp_check.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs.h"
#include "wifi_sta.h"

#define NVS_NAMESPACE   "wifi_cfg"
#define NVS_KEY_SSID    "ssid"
#define NVS_KEY_PASS    "password"

#define SSID_MAX_LEN    32
#define PASS_MIN_LEN    8
#define PASS_MAX_LEN    64

static const char *TAG = "wifi_sta";

static uint8_t s_max_retry;
static uint8_t s_retry;
static bool s_initialized;
static bool s_has_config;
static volatile bool s_connected;
static volatile bool s_manual_disconnect;

/* Load the saved credentials into the Wi-Fi driver */
static esp_err_t apply_saved_config(void)
{
    char ssid[SSID_MAX_LEN + 1] = {0};
    char pass[PASS_MAX_LEN + 1] = {0};
    size_t ssid_len = sizeof(ssid);
    size_t pass_len = sizeof(pass);
    nvs_handle_t nvs;

    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs);
    if (err != ESP_OK) {
        return err;
    }
    err = nvs_get_str(nvs, NVS_KEY_SSID, ssid, &ssid_len);
    if (err == ESP_OK) {
        err = nvs_get_str(nvs, NVS_KEY_PASS, pass, &pass_len);
    }
    nvs_close(nvs);
    if (err != ESP_OK) {
        return err;
    }

    wifi_config_t config = {0};
    memcpy(config.sta.ssid, ssid, strlen(ssid));
    memcpy(config.sta.password, pass, strlen(pass));
    config.sta.threshold.authmode = pass[0] ? WIFI_AUTH_WPA_WPA2_PSK : WIFI_AUTH_OPEN;

    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, &config), TAG, "set_config failed");
    ESP_LOGI(TAG, "using saved network \"%s\"", ssid);
    s_has_config = true;
    return ESP_OK;
}

static void on_wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        if (s_has_config) {
            esp_wifi_connect();
        } else {
            ESP_LOGW(TAG, "no saved network, use the 'wifi_set' console command");
        }
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *event = data;
        s_connected = false;

        /* Do not count the disconnect requested by wifi_sta_apply() as a failure */
        if (s_manual_disconnect && event->reason == WIFI_REASON_ASSOC_LEAVE) {
            s_manual_disconnect = false;
            return;
        }
        if (s_retry < s_max_retry) {
            s_retry++;
            ESP_LOGW(TAG, "disconnected (reason %d), retry %u/%u", event->reason, s_retry, s_max_retry);
            esp_wifi_connect();
        } else {
            ESP_LOGE(TAG, "giving up (reason %d), run 'wifi_apply' to retry", event->reason);
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *event = data;
        s_retry = 0;
        s_connected = true;
        ESP_LOGI(TAG, "got IP " IPSTR, IP2STR(&event->ip_info.ip));
    }
}

esp_err_t wifi_sta_init(uint8_t max_retry)
{
    if (s_initialized) {
        return ESP_OK;
    }
    s_max_retry = max_retry;

    ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "netif init failed");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), TAG, "event loop failed");
    ESP_RETURN_ON_FALSE(esp_netif_create_default_wifi_sta(), ESP_FAIL, TAG, "no STA netif");

    const wifi_init_config_t init_config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&init_config), TAG, "wifi init failed");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_wifi_event, NULL),
                        TAG, "register failed");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_wifi_event, NULL),
                        TAG, "register failed");
    /* This component owns the credentials, keep the driver copy in RAM */
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), TAG, "set_storage failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "set_mode failed");

    if (apply_saved_config() != ESP_OK) {
        ESP_LOGW(TAG, "no usable saved credentials");
    }
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "start failed");
    s_initialized = true;
    return ESP_OK;
}

esp_err_t wifi_sta_set_credentials(const char *ssid, const char *password)
{
    ESP_RETURN_ON_FALSE(ssid && password, ESP_ERR_INVALID_ARG, TAG, "invalid argument");

    size_t ssid_len = strlen(ssid);
    size_t pass_len = strlen(password);
    ESP_RETURN_ON_FALSE(ssid_len > 0 && ssid_len <= SSID_MAX_LEN, ESP_ERR_INVALID_ARG,
                        TAG, "SSID must be 1-32 characters");
    ESP_RETURN_ON_FALSE(pass_len == 0 || (pass_len >= PASS_MIN_LEN && pass_len <= PASS_MAX_LEN),
                        ESP_ERR_INVALID_ARG, TAG, "password must be empty or 8-64 characters");

    nvs_handle_t nvs;
    ESP_RETURN_ON_ERROR(nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs), TAG, "nvs_open failed");
    esp_err_t err = nvs_set_str(nvs, NVS_KEY_SSID, ssid);
    if (err == ESP_OK) {
        err = nvs_set_str(nvs, NVS_KEY_PASS, password);
    }
    if (err == ESP_OK) {
        err = nvs_commit(nvs);
    }
    nvs_close(nvs);
    return err;
}

esp_err_t wifi_sta_apply(void)
{
    ESP_RETURN_ON_FALSE(s_initialized, ESP_ERR_INVALID_STATE, TAG, "not initialized");

    s_manual_disconnect = true;
    ESP_RETURN_ON_ERROR(esp_wifi_disconnect(), TAG, "disconnect failed");
    s_retry = 0;
    s_connected = false;
    ESP_RETURN_ON_ERROR(apply_saved_config(), TAG, "no usable saved credentials");
    return esp_wifi_connect();
}

bool wifi_sta_is_connected(void)
{
    return s_connected;
}
