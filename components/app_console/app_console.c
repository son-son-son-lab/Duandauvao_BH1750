/*
 * SPDX-FileCopyrightText: 2026 Nguyễn Hữu Trung Sơn
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <stdio.h>
#include <string.h>
#include "esp_check.h"
#include "esp_console.h"
#include "esp_log.h"
#include "esp_system.h"
#include "wifi_sta.h"
#include "app_console.h"

static const char *TAG = "console";

static volatile bool s_quiet;

static int cmd_wifi_set(int argc, char **argv)
{
    if (argc < 2 || argc > 3) {
        printf("usage: wifi_set <ssid> [password]  (quote values containing spaces)\n");
        return 1;
    }
    esp_err_t err = wifi_sta_set_credentials(argv[1], argc == 3 ? argv[2] : "");
    printf("%s\n", err == ESP_OK ? "saved, run 'wifi_apply' or press the Wi-Fi button" : esp_err_to_name(err));
    return err == ESP_OK ? 0 : 1;
}

static int cmd_wifi_apply(int argc, char **argv)
{
    esp_err_t err = wifi_sta_apply();
    printf("%s\n", esp_err_to_name(err));
    return err == ESP_OK ? 0 : 1;
}

static int cmd_status(int argc, char **argv)
{
    printf("wifi: %s\n", wifi_sta_is_connected() ? "connected" : "disconnected");
    printf("free heap: %lu bytes (minimum %lu)\n",
           (unsigned long)esp_get_free_heap_size(), (unsigned long)esp_get_minimum_free_heap_size());
    return 0;
}

static int cmd_log(int argc, char **argv)
{
    static const char *const names[] = {"none", "error", "warn", "info", "debug", "verbose"};

    if (argc == 3) {
        for (int level = ESP_LOG_NONE; level <= ESP_LOG_VERBOSE; level++) {
            if (strcmp(argv[2], names[level]) == 0) {
                esp_log_level_set(argv[1], (esp_log_level_t)level);
                if (strcmp(argv[1], "*") == 0) {
                    s_quiet = (level == ESP_LOG_NONE);
                }
                return 0;
            }
        }
    }
    printf("usage: log <tag|*> <none|error|warn|info|debug|verbose>\n");
    return 1;
}

esp_err_t app_console_start(void)
{
    static const esp_console_cmd_t commands[] = {
        {.command = "wifi_set", .help = "Save Wi-Fi credentials: wifi_set <ssid> [password]", .func = cmd_wifi_set},
        {.command = "wifi_apply", .help = "Reconnect with the saved credentials", .func = cmd_wifi_apply},
        {.command = "status", .help = "Show Wi-Fi state and heap usage", .func = cmd_status},
        {.command = "log", .help = "Set log level: log <tag|*> <level>", .func = cmd_log},
    };

    esp_console_repl_t *repl = NULL;
    esp_console_repl_config_t repl_config = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    repl_config.prompt = "iot>";

    ESP_RETURN_ON_ERROR(esp_console_new_repl_stdio(&repl_config, &repl), TAG, "REPL init failed");
    ESP_RETURN_ON_ERROR(esp_console_register_help_command(), TAG, "help failed");
    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        ESP_RETURN_ON_ERROR(esp_console_cmd_register(&commands[i]), TAG, "register failed");
    }
    return esp_console_start_repl(repl);
}

bool app_console_is_quiet(void)
{
    return s_quiet;
}
