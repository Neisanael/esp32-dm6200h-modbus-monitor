# ESP32 DM6200H Modbus Logger

This repository contains a program for reading 3-phase AC voltage and current data from the Schneider DM6200H digital power meter using Modbus RTU communication. The ESP32 acts as a Modbus master and continuously logs real-time electrical measurements for monitoring or further processing.

## Features
   - Reads 3-phase AC voltage (Phase R, S, T).
   - Reads 3-phase AC current (Phase R, S, T).
   - Communication via Modbus RTU (RS485).
   - Continuous real-time data logging via Serial Monitor.
   - Fully compatible with Schneider DM6200H Modbus register map.

## Hardware Requirements

   - ESP32 microcontroller board (e.g., ESP32 DevKit)
   - Schneider DM6200H digital power meter
   - RS485 to TTL converter module (e.g., MAX485)
   - Optional: External power supply for RS485 module
   - Jumper wires

## Pin Configuration

   - **RS485_RO / RX**: Pin 16 (ESP32 UART RX2)
   - **RS485_DI / TX**: Pin 17 (ESP32 UART TX2)
   - **RS485_DE_RE**: Pin 4 (Data Direction Control)
   - **GND**: Common ground between ESP32 & RS485 module
   - **5V**: Power for RS485 module

## Dependencies / Libraries

Ensure you have the following libraries installed:

1. **ModbusMaster**
   - Library for Modbus RTU communication.
   - Installation:
     ```
     #include <ModbusMaster.h>
     ```

2. **HardwareSerial**
   - ESP32 UART interface.
   - Installation:
     ```
     #include <HardwareSerial.h>
     ```

## Wiring Diagram

*(Note: Actual wiring may differ depending on your RS485 module.)*

- **DM6200H A (+)** → **RS485 A**
- **DM6200H B (−)** → **RS485 B**
- **RS485 RO** → **ESP32 RX2 (GPIO 16)**
- **RS485 DI** → **ESP32 TX2 (GPIO 17)**
- **RS485 DE + RE** → **GPIO 4**
- **GND** → **GND**
- **5V** → **5V**

## Schematic

> **Warning:**  
> Wiring may vary based on your RS485 module. Always verify module pinout and DM6200H manual to avoid damage.

## Modbus Register Address (DM6200H)

| Measurement | Register (Hex) | Description |
|------------|----------------|-------------|
| Voltage R  | 0x0000 | Phase-to-Neutral Voltage (R) |
| Voltage S  | 0x0002 | Phase-to-Neutral Voltage (S) |
| Voltage T  | 0x0004 | Phase-to-Neutral Voltage (T) |
| Current R  | 0x0006 | Phase Current (R) |
| Current S  | 0x0008 | Phase Current (S) |
| Current T  | 0x000A | Phase Current (T) |

