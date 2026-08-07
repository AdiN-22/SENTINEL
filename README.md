# Sentinel — Wearable Soldier Monitoring System

A LoRa-based wearable telemetry system that fuses IMU, heart-rate/PPG, and GPS data on a
field-worn ESP32 node, transmits it over a 433MHz LoRa link, and displays live link-quality
diagnostics on a companion base station.

**Status:** Actively under development (prototyping stage). Base station code is a work in progress.

## Overview

The wearable node reads motion (IMU), heart-rate/SpO2 signal (MAX3010x), and GPS position, then
transmits a compact CSV-style packet over LoRa every 500ms. The base station listens for these
packets, tracks RSSI/SNR link quality, flags a 5-second link-loss condition, and shows live status
on an OLED.

## Hardware

| Component | Part |
|---|---|
| MCU | ESP32 (on both base stn and soldier unit)     |
| IMU | MPU6050 (accel + gyro) |
| Heart-rate/SpO2 | MAX30105/MAX30102 |
| GPS | u-blox-style module (via TinyGPSPlus) |
| Radio | SX127x LoRa module, 433MHz |
| Display | SH1106 128x64 OLED (I2C) |

## Repo structure

```
sentinel/
├── wearable_node.ino #ESP32 firmware for the body-worn telemetry node
│   
└── base_station.ino # ESP32 firmware for the receiving base station
├── .gitignore
└── README.md
 
```

## Wearable Node (Tx)

- Reads MPU6050 (accel/gyro), MAX3010x (IR/PPG), and GPS (TinyGPSPlus) each loop
- Packs sensor data into a CSV-style payload: `AX,AY,AZ,GX,GY,GZ,IR,LAT,LNG,SAT`
- Transmits over LoRa every 500ms (SF7, 125kHz BW, coding rate 4/5, 17dBm)
- Live OLED readout of orientation, IR value, GPS fix, and TX/fail packet counts

## Base Station (Rx)

- Listens continuously for incoming LoRa packets
- Logs RSSI and SNR per packet for link-quality tracking
- Detects link loss after 5 seconds of silence and flags it on-screen
- Parses the incoming CSV payload and mirrors sensor readings on its own OLED

## Pin Reference (both nodes)

| Signal | GPIO |
|---|---|
| LoRa SCK / MISO / MOSI | 18 / 19 / 23 |
| LoRa NSS / RST / DIO0 | 5 / 14 / 2 |
| I2C SDA / SCL | 21 / 22 |
| GPS RX / TX (wearable only) | 16 / 17 |

## Roadmap

- [ ] Multi-node mesh scalability
- [ ] AES-encrypted telemetry (currently plaintext CSV)
- [ ] TinyML on-device state classification
- [ ] HaptiCom haptic command protocol
- [ ] Web dashboard (Leaflet.js + Chart.js)

## Dependencies

`LoRa`, `TinyGPSPlus`, `Adafruit_MPU6050`, `Adafruit_Sensor`, `Adafruit_GFX`,
`Adafruit_SH110X`, `SparkFun MAX3010x` (`MAX30105.h`) — all installable via Arduino Library Manager.
