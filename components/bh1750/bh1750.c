/*
 * SPDX-FileCopyrightText: 2026 Nguyễn Hữu Trung Sơn
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "bh1750.h"
#include "bh1750_defs.h"

typedef struct {
    const char *name;
    uint8_t opcode;
    uint8_t measure_ms;
    bool one_time;      /* Sensor powers down after each measurement */
    float divisor;      /* H-resolution mode 2 counts in 0.5 lx steps */
} mode_info_t;

static const mode_info_t s_modes[BH1750_MODE_MAX] = {
    [BH1750_MODE_CONT_H]  = {"CONT_H",  BH1750_CMD_CONT_H,  BH1750_MEAS_TIME_H_MS, false, 1.0f},
    [BH1750_MODE_CONT_H2] = {"CONT_H2", BH1750_CMD_CONT_H2, BH1750_MEAS_TIME_H_MS, false, 2.0f},
    [BH1750_MODE_CONT_L]  = {"CONT_L",  BH1750_CMD_CONT_L,  BH1750_MEAS_TIME_L_MS, false, 1.0f},
    [BH1750_MODE_ONCE_H]  = {"ONCE_H",  BH1750_CMD_ONCE_H,  BH1750_MEAS_TIME_H_MS, true,  1.0f},
    [BH1750_MODE_ONCE_H2] = {"ONCE_H2", BH1750_CMD_ONCE_H2, BH1750_MEAS_TIME_H_MS, true,  2.0f},
    [BH1750_MODE_ONCE_L]  = {"ONCE_L",  BH1750_CMD_ONCE_L,  BH1750_MEAS_TIME_L_MS, true,  1.0f},
};

static bool mode_is_valid(bh1750_mode_t mode)
{
    return (unsigned)mode < BH1750_MODE_MAX;
}

static bh1750_status_t send_cmd(const bh1750_dev_t *dev, uint8_t cmd)
{
    return dev->hal.i2c_write(dev->hal.ctx, &cmd, 1) == 0 ? BH1750_OK : BH1750_ERR_I2C;
}

/* Power on, send the measurement opcode and wait for the first result */
static bh1750_status_t start_measurement(const bh1750_dev_t *dev, const mode_info_t *info)
{
    bh1750_status_t st = send_cmd(dev, BH1750_CMD_POWER_ON);
    if (st == BH1750_OK) {
        st = send_cmd(dev, info->opcode);
    }
    if (st == BH1750_OK) {
        dev->hal.delay_ms(dev->hal.ctx, info->measure_ms);
    }
    return st;
}

static bh1750_status_t apply_mode(bh1750_dev_t *dev, bh1750_mode_t mode)
{
    /* Power-cycle and reset to discard the result of the previous mode */
    static const uint8_t sequence[] = {BH1750_CMD_POWER_DOWN, BH1750_CMD_POWER_ON, BH1750_CMD_RESET};

    for (size_t i = 0; i < sizeof(sequence); i++) {
        bh1750_status_t st = send_cmd(dev, sequence[i]);
        if (st != BH1750_OK) {
            return st;
        }
    }

    dev->mode = mode;
    /* One-time modes are triggered in bh1750_read() */
    return s_modes[mode].one_time ? BH1750_OK : start_measurement(dev, &s_modes[mode]);
}

bh1750_status_t bh1750_init(bh1750_dev_t *dev, const bh1750_hal_t *hal, bh1750_mode_t mode)
{
    if (!dev || !hal || !hal->i2c_write || !hal->i2c_read || !hal->delay_ms || !mode_is_valid(mode)) {
        return BH1750_ERR_PARAM;
    }

    dev->hal = *hal;
    dev->initialized = false;

    bh1750_status_t st = apply_mode(dev, mode);
    dev->initialized = (st == BH1750_OK);
    return st;
}

bh1750_status_t bh1750_set_mode(bh1750_dev_t *dev, bh1750_mode_t mode)
{
    if (!dev || !mode_is_valid(mode)) {
        return BH1750_ERR_PARAM;
    }
    if (!dev->initialized) {
        return BH1750_ERR_NOT_INIT;
    }
    return apply_mode(dev, mode);
}

bh1750_status_t bh1750_read(bh1750_dev_t *dev, uint16_t *raw, float *lux)
{
    if (!dev) {
        return BH1750_ERR_PARAM;
    }
    if (!dev->initialized) {
        return BH1750_ERR_NOT_INIT;
    }

    const mode_info_t *info = &s_modes[dev->mode];
    if (info->one_time) {
        bh1750_status_t st = start_measurement(dev, info);
        if (st != BH1750_OK) {
            return st;
        }
    }

    uint8_t data[2];
    if (dev->hal.i2c_read(dev->hal.ctx, data, sizeof(data)) != 0) {
        return BH1750_ERR_I2C;
    }

    uint16_t value = (uint16_t)((data[0] << 8) | data[1]);
    if (raw) {
        *raw = value;
    }
    if (lux) {
        *lux = bh1750_raw_to_lux(value, dev->mode);
    }
    return BH1750_OK;
}

bh1750_status_t bh1750_deinit(bh1750_dev_t *dev)
{
    if (!dev) {
        return BH1750_ERR_PARAM;
    }
    if (!dev->initialized) {
        return BH1750_OK;
    }
    dev->initialized = false;
    return send_cmd(dev, BH1750_CMD_POWER_DOWN);
}

float bh1750_raw_to_lux(uint16_t raw, bh1750_mode_t mode)
{
    float divisor = mode_is_valid(mode) ? s_modes[mode].divisor : 1.0f;
    return (float)raw / BH1750_COUNTS_PER_LUX / divisor;
}

const char *bh1750_mode_to_str(bh1750_mode_t mode)
{
    return mode_is_valid(mode) ? s_modes[mode].name : "UNKNOWN";
}

const char *bh1750_status_to_str(bh1750_status_t status)
{
    switch (status) {
    case BH1750_OK:           return "BH1750_OK";
    case BH1750_ERR_PARAM:    return "BH1750_ERR_PARAM";
    case BH1750_ERR_I2C:      return "BH1750_ERR_I2C";
    case BH1750_ERR_NOT_INIT: return "BH1750_ERR_NOT_INIT";
    default:                  return "UNKNOWN";
    }
}
