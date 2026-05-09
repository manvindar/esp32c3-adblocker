# ESP32C3 Ad Blocker

A DNS-based ad blocker built for the ESP32-C3 microcontroller. This project runs a local DNS server on the ESP32-C3, drops requests for known ad/tracker domains, forwards allowed DNS queries to upstream servers, and provides a web dashboard for monitoring status and refreshing the blocklist.

## Features

- DNS ad blocking for devices that use the ESP32-C3 as their DNS server
- Built-in blocklist stored in flash
- Remote blocklist refresh from the StevenBlack hosts repository
- Web dashboard for live statistics, recent queries, and manual refresh control
- Logs recent DNS queries and blocked domains
- Supports HTTPS download of the remote blocklist

## Requirements

- ESP32-C3 development board
- Arduino / PlatformIO environment with ESP32 support
- Wi-Fi network credentials
- Up to ~800 blocklist entries in RAM

## Configuration

Open `esp32c3_ad_blocker.ino` and replace the placeholder Wi-Fi values before uploading:

- `WIFI_SSID` - Wi-Fi network name
- `WIFI_PASSWORD` - Wi-Fi password
- `DNS_PORT` - DNS server port (default `53`)
- `WEB_PORT` - Web dashboard port (default `80`)
- `BLOCKLIST_URL` - Remote blocklist URL

The sketch includes a built-in list of top ad and tracker domains. It loads the built-in set at startup and can fetch the remote list on demand.

## Usage

1. Open `esp32c3_ad_blocker.ino` in Arduino IDE or PlatformIO.
2. Update your Wi-Fi credentials.
3. Upload the sketch to your ESP32-C3 board.
4. After boot, the board will connect to Wi-Fi and start DNS on port `53`.
5. Configure your client device or router DNS to the ESP32-C3 IP address.
6. Open the dashboard at `http://<device-ip>` to view stats and refresh the blocklist.

## API Endpoints

The sketch exposes a small web API:

- `GET /api/stats` - Current query counts, domain count, heap, uptime, RSSI, update status
- `GET /api/recent` - Recent DNS queries and whether they were blocked
- `GET /api/live-blocked` - Recent blocked domains
- `GET /api/blocklist` - First 50 loaded domains
- `POST /api/refresh` - Start remote blocklist refresh
- `POST /api/stop-refresh` - Stop an in-progress refresh

## Notes

- The code includes a hardcoded Wi-Fi SSID/password for demonstration. Replace these values before use.
- The blocklist is limited by `MAX_DOMAINS` and available RAM.
- The web dashboard is served directly from the ESP32-C3 and updates every few seconds.

## License

This repository does not include an explicit license file. Use and modify the code at your own risk.
