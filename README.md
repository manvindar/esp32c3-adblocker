# ESP32-C3 ad blocker

Run a DNS ad blocker on an ESP32-C3, with a web dashboard for query statistics and blocklist updates. Devices that use the board as their DNS server have listed ad and tracker domains blocked; other queries go to Google DNS (`8.8.8.8`) or Cloudflare (`1.1.1.1`).

The sketch starts with a built-in blocklist stored in flash and loaded into RAM. You can fetch more domains from the StevenBlack hosts repository through the dashboard. The combined list holds up to 800 domains, so a refresh loads only part of the remote list.

## What you need

- An ESP32-C3 development board and a USB data cable
- A 2.4 GHz Wi-Fi network and its credentials
- One of the build and flashing tools below

The sketch uses the Arduino framework for ESP32. Its libraries come with the ESP32 board package.

## Configuration

Edit `esp32c3_ad_blocker.ino` before building:

- `WIFI_SSID` - Wi-Fi network name
- `WIFI_PASSWORD` - Wi-Fi password
- `DNS_PORT` - DNS server port (default `53`)
- `WEB_PORT` - Web dashboard port (default `80`)
- `BLOCKLIST_URL` - Remote blocklist URL

The Wi-Fi values are placeholders. Your credentials become part of the compiled firmware, so keep configured source files and binaries private.

## Build and flash

Choose the method that fits your workflow. Board settings depend on your ESP32-C3 model; the command examples use the generic ESP32-C3 Dev Module. Replace `/dev/cu.usbmodemXXXX` with your board's serial port, such as `/dev/ttyACM0` on Linux or `COM3` on Windows.

### Arduino IDE

1. Install [Arduino IDE](https://www.arduino.cc/en/software/).
2. Add `https://espressif.github.io/arduino-esp32/package_esp32_index.json` to the additional board manager URLs in Preferences, then install `esp32` by Espressif Systems through Boards Manager.
3. Open `esp32c3_ad_blocker.ino`. If the IDE asks to move it into a matching folder, accept. Arduino expects the folder to be named `esp32c3_ad_blocker`.
4. Set your Wi-Fi credentials, select your ESP32-C3 board and serial port, and click Upload.
5. Open Serial Monitor at `115200` baud to read the board's IP address. For boards with native USB, enable USB CDC On Boot if needed for serial output.

### Arduino CLI

Install [Arduino CLI](https://arduino.github.io/arduino-cli/) and run these commands from the repository root after setting your Wi-Fi credentials. The staging folder gives the sketch the name Arduino requires.

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
mkdir -p /tmp/esp32c3_ad_blocker
cp esp32c3_ad_blocker.ino /tmp/esp32c3_ad_blocker/
arduino-cli board list
arduino-cli compile --fqbn esp32:esp32:esp32c3 --output-dir /tmp/esp32c3-build /tmp/esp32c3_ad_blocker
arduino-cli upload --fqbn esp32:esp32:esp32c3 --port /dev/cu.usbmodemXXXX --input-dir /tmp/esp32c3-build /tmp/esp32c3_ad_blocker
arduino-cli monitor --port /dev/cu.usbmodemXXXX --config baudrate=115200
```

Copy the sketch again after editing it. Use your board's FQBN and any required USB options for both compile and upload; `arduino-cli board details --fqbn esp32:esp32:esp32c3` lists options for the generic board.

### PlatformIO

Install [PlatformIO](https://platformio.org/install), either through its VS Code extension or as the command-line tool. Create a separate project folder, place the configured sketch at `src/esp32c3_ad_blocker.ino`, and add this `platformio.ini` at the project root:

```ini
[env:esp32c3]
platform = espressif32
board = esp32-c3-devkitm-1
framework = arduino
monitor_speed = 115200
```

Replace `board` with the PlatformIO board ID for your hardware. From that project folder, run:

```sh
pio run
pio run --target upload
pio device monitor
```

PlatformIO normally finds the upload port automatically. If it selects the wrong device, add `upload_port = /dev/cu.usbmodemXXXX` to `platformio.ini`. Native USB boards may also need board-specific USB CDC settings for serial output.

### esptool (compiled firmware)

[esptool](https://docs.espressif.com/projects/esptool/en/latest/esp32c3/) writes compiled firmware to the board; it does not compile the `.ino` file. Build with one of the methods above first, using your Wi-Fi credentials and board settings.

If your build produces a merged flash image containing the bootloader, partition table, and application, flash that image at offset `0x0`. The filename below is a placeholder for your merged image:

```sh
python -m venv .venv
```

Activate the environment with `source .venv/bin/activate` on macOS/Linux or `.venv\Scripts\Activate.ps1` in Windows PowerShell, then run:

```sh
python -m pip install 'esptool>=5,<6'
python -m esptool --chip esp32c3 --port /dev/cu.usbmodemXXXX --baud 460800 write-flash 0x0 merged-firmware.bin
```

For separate `.bin` files, use the files and offsets from your build tool's verbose upload command. An application-only binary cannot be flashed at `0x0` as a merged image. This repository contains source only; it does not include a ready-to-flash binary.

### If uploading fails

Check that the cable carries data, select the correct port, and close any serial monitor using it. If your board does not enter download mode automatically, hold BOOT, press and release RESET, then release BOOT and retry the upload. Press RESET after flashing if the board stays in download mode. With esptool, try a lower baud rate such as `115200` if the connection is unreliable.

## Use it on your network

1. Read the IP address from the serial output at `115200` baud.
2. Reserve that address for the board in your router's DHCP settings so clients can keep using it.
3. Set a device's DNS server to the board's IP address. To cover more devices, configure your router's DHCP DNS setting to advertise that address.
4. Open `http://<device-ip>` to see query counts, recent queries, blocked domains, free heap, uptime, and Wi-Fi signal strength. The dashboard refreshes every three seconds. You can also try `http://adblocker.local` on devices that support mDNS.
5. Use the dashboard to start or stop a remote blocklist refresh.

Only DNS requests sent to the board pass through its blocklist. A secondary DNS server or a browser's secure DNS setting can bypass it. DNS blocking also cannot distinguish ads from content served by the same domain.

## Web API

| Endpoint | Response or action |
| --- | --- |
| `GET /api/stats` | Query counts, domain count, heap, uptime, RSSI, and update status |
| `GET /api/recent` | Recent DNS queries and whether they were blocked |
| `GET /api/live-blocked` | Recent blocked domains |
| `GET /api/blocklist` | First 50 loaded domains |
| `POST /api/refresh` | Start remote blocklist refresh |
| `POST /api/stop-refresh` | Stop an in-progress refresh |
| `GET /api/debug` | Domain count, free heap, and update status |

## Limits

`MAX_DOMAINS` sets the 800-entry limit. Increasing it uses more RAM. Remote additions and query statistics are held in RAM and reset when the board restarts; each boot loads the built-in list again.

The remote list downloads over HTTPS, but the current sketch disables certificate verification. The dashboard and refresh API have no authentication, so use them on a trusted local network.

## License

This repository does not include a license file.
