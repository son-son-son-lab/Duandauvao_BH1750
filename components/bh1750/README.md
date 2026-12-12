# BH1750 driver

Portable C driver for the ROHM BH1750FVI ambient light sensor.

## Layout

| Path | Content |
| --- | --- |
| `include/bh1750.h` | Public API, no platform dependency |
| `private_include/` | Opcodes and timings |
| `port/esp/` | ESP-IDF `i2c_master` binding |
| `examples/basic/` | Minimal ESP-IDF project |

## Porting to another platform

Fill a `bh1750_hal_t` with `i2c_write`, `i2c_read`, `delay_ms` and a `ctx`
pointer, then call `bh1750_init()`. Each sensor gets its own `bh1750_dev_t`,
so several sensors can be used at once.

## License

Apache-2.0, see [LICENSE](LICENSE).
