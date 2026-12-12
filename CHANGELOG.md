# Changelog

## 2.0.0

### Changed
- BH1750 driver is now platform independent, with a separate ESP-IDF port.
- New product-independent `sensor` interface, selectable in menuconfig.
- Serial commands use `esp_console`: `wifi_set`, `wifi_apply`, `status`, `log`.
- Uploading runs in its own task.
- Pins, sample period and device ID moved to menuconfig (`APP_` prefix).
- JSON printed on the console now matches the uploaded payload.

### Added
- Simulated sensor backend, host unit test, component example, CI, license.

### Fixed
- Reconnecting from the button no longer counts as a failed Wi-Fi retry.
- Open (password-less) networks can be joined.
- A sensor missing at start-up is re-initialized later.
- Dashboard escapes server data; server limits the request body size.
