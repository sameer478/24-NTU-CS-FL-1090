# ESP32-Static-IP-Homework

**Course:** Embedded IoT Systems | **Instructor:** Dr. Nasir Mahmood
**Student:** Sameer Abbas (24-NTU-CS-FL-1090)

## Objective
Connect an ESP32 to Wi-Fi in Station mode using a manually configured
**Static IP** (instead of DHCP) and verify the settings in the Serial Monitor.
The project runs in the Wokwi simulator and on a physical ESP32.

## Hardware / Simulation Setup
- **Simulation:** ESP32 DevKit C v4 in Wokwi (VS Code + PlatformIO + Wokwi extension)
- **Physical:** ESP32 DevKit connected to a PC with a USB cable; 2.4 GHz Wi-Fi
- No extra components. Output goes to the Serial Monitor at 115200 baud.

## Wi-Fi Configuration
| Environment | SSID | Password |
|---|---|---|
| `wokwi` | `Wokwi-GUEST` | *(none)* |
| `esp32_physicalgit` | your Wi-Fi name (edit `src/main.cpp`) | your password |

## Static IP Parameters
| Parameter | Wokwi | Physical |
|---|---|---|
| Static IP | 10.13.37.200 | 192.168.0.200 |
| Gateway | 10.13.37.1 | 192.168.0.1 |
| Subnet Mask | 255.255.255.0 | 255.255.255.0 |
| Primary DNS | 8.8.8.8 | 8.8.8.8 |
| Secondary DNS | 8.8.4.4 | 8.8.4.4 |

Home-router addresses do not work in Wokwi, so the simulation uses Wokwi's own
network (10.13.37.0/24). For the physical board the IP belongs to the router's subnet
and is not used by any other device.

## How to Run
**Wokwi:** build the `wokwi` environment (PlatformIO: Build), then press F1 and run
*Wokwi: Start Simulator*.
**Physical:** set your Wi-Fi name and password in `src/main.cpp`, then
`pio run -e esp32_physical -t upload` and `pio device monitor`
(press EN on the board).

## Expected Output
```
Connecting to WiFi...
WiFi Connected Successfully!
Network Configuration:
IP Address: 192.168.0.200
Gateway: 192.168.0.1
Subnet Mask: 255.255.255.0
Primary DNS: 8.8.8.8
Secondary DNS: 8.8.4.4
```
(In Wokwi the IP and Gateway lines show the 10.13.37.x values.)

## Files
`src/main.cpp`, `platformio.ini`, `diagram.json`, `wokwi.toml`, `README.md`
