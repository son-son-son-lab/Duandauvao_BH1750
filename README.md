| Supported Targets | ESP32 |
| ----------------- | ----- |

# Light IoT

An ESP32 reads a BH1750 ambient light sensor and sends the values over Wi-Fi to
an HTTP server that stores them in PostgreSQL and shows a web dashboard.

```
BH1750 --I2C--> ESP32 --HTTP POST--> server/server.py --> PostgreSQL
```

## Project structure

```
├── main/                 Application wiring only (app_main.c)
├── components/
│   ├── bh1750/           Portable driver + ESP-IDF port, example, host test
│   ├── sensor/           Product-independent sensor interface and backends
│   ├── i2c_bus/          I2C master helper
│   ├── buttons/          Debounced push buttons
│   ├── wifi_sta/         Wi-Fi station, credentials in NVS
│   ├── telemetry/        HTTP JSON upload, mDNS
│   └── app_console/      Serial commands
├── server/               Python server and dashboard
└── docs/                 Vietnamese guide
```

## How to use

### Hardware required

An ESP32 board, a BH1750 module and two push buttons.

| Signal | Default GPIO |
| --- | --- |
| BH1750 SDA | 21 |
| BH1750 SCL | 22 |
| Mode button (to GND) | 18 |
| Wi-Fi button (to GND) | 19 |

### mDNS

Run `idf.py add-dependency espressif/mdns`

### Configure

Start the server first (see [server/README.md](server/README.md)), then run
`idf.py set-target esp32` and `idf.py menuconfig`:

- **Application → Network → Server host**: mDNS name or IP address of your computer
- **Sensor → Sensor backend**: BH1750, or Simulated to test without hardware

### Build and flash

```bash
idf.py -p PORT flash monitor
```

Then save your Wi-Fi network on the serial console:

```
iot> wifi_set "My network" mypassword
iot> wifi_apply
```

Exit the monitor with `Ctrl-]`.

## Console commands

| Command | Description |
| --- | --- |
| `help` | List commands |
| `wifi_set <ssid> [password]` | Save credentials to NVS |
| `wifi_apply` | Reconnect with the saved credentials |
| `status` | Wi-Fi state and free heap |
| `log <tag\|*> <level>` | Change log level; `log * none` silences output |

## Example output

Illustrative:

```
I (812) i2c_bus: bus ready: SDA=21 SCL=22
I (2450) wifi_sta: got IP 192.168.1.23
{"device_id":"esp32-bh1750-01","mode":"CONT_H","lux":240.00}
```

## Troubleshooting

| Symptom | Check |
| --- | --- |
| `BH1750 read failed` | Wiring, power, I2C address; try `log bh1750_esp debug` |
| `cannot resolve <host>.local` | Same network? mDNS allowed by the router? Use an IP address |
| `server returned HTTP 4xx/5xx` | Server terminal output and database state |
| No Wi-Fi | ESP32 supports 2.4 GHz only; run `wifi_set` again |

## Security notes

Wi-Fi credentials are stored unencrypted in NVS, and traffic is plain HTTP
without authentication. Use on a trusted network only.

## License

Apache-2.0, see [LICENSE](LICENSE).
