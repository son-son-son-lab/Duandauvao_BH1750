/*
 * SPDX-FileCopyrightText: 2026 Son
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/* Serial console (esp_console REPL): Wi-Fi setup and runtime log control */
#pragma once

#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Register the commands and start the REPL. */
esp_err_t app_console_start(void);

/** True after `log * none`; the application should then stop printing data. */
bool app_console_is_quiet(void);

#ifdef __cplusplus
}
#endif
