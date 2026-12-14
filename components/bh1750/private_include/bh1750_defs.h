/*
 * SPDX-FileCopyrightText: 2026 Nguyễn Hữu Trung Sơn
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/* Opcodes and timings from the BH1750FVI datasheet */
#pragma once

#define BH1750_CMD_POWER_DOWN       0x00
#define BH1750_CMD_POWER_ON         0x01
#define BH1750_CMD_RESET            0x07    /* Only accepted while powered on */

#define BH1750_CMD_CONT_H           0x10
#define BH1750_CMD_CONT_H2          0x11
#define BH1750_CMD_CONT_L           0x13
#define BH1750_CMD_ONCE_H           0x20
#define BH1750_CMD_ONCE_H2          0x21
#define BH1750_CMD_ONCE_L           0x23

#define BH1750_MEAS_TIME_H_MS       180     /* Maximum, high resolution */
#define BH1750_MEAS_TIME_L_MS       24      /* Maximum, low resolution */

#define BH1750_COUNTS_PER_LUX       1.2f
