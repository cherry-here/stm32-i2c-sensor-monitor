# I2C Sensor Monitoring: Temp & Humidity with OLED Display

> STM32F103C8T6-based environmental monitoring system reading real-time temperature and humidity from a BME280 sensor over I2C, displaying live data on an SSD1306 OLED display with configurable alert thresholds and UART data logging.

## Overview

An STM32F103C8T6 "Blue Pill" microcontroller reads temperature and humidity data from a Bosch BME280 environmental sensor via the I2C peripheral at 400 kHz. The readings are displayed in real-time on a 128x64 SSD1306 OLED display and simultaneously logged over USART1 at 115200 baud for serial monitor viewing. Configurable alert thresholds trigger UART warning messages when temperature or humidity exceeds safe bounds.

The firmware demonstrates bare-metal peripheral configuration using the STM32 HAL library: I2C bus initialization with correct timing parameters, BME280 register-level communication for sensor compensation calculations, and SSD1306 OLED command/data protocol for text rendering. The system is built in STM32CubeIDE and flashed via ST-Link V2 using SWD.

## Key Metrics
| Metric | Value |
|--------|-------|
| I2C Bus Speed | 400 kHz |
| Temperature Accuracy | +-0.5 C (BME280) |
| Humidity Accuracy | +-3% RH (BME280) |
| Display | 128x64 OLED (SSD1306) |
| Data Logging | UART 115200 baud |
| Update Rate | 2 seconds |

## Hardware Connection Table

| Component | STM32 Pin | Interface | Address | Notes |
|-----------|-----------|-----------|---------|-------|
| BME280 SDA | PB7 | I2C1 Data | 0x76 | SDO pin grounded |
| BME280 SCL | PB6 | I2C1 Clock | 0x76 | |
| BME280 VCC | 3.3V | Power | -- | 200 uA typical |
| BME280 GND | GND | Power | -- | |
| SSD1306 SDA | PB7 | I2C1 Data | 0x3C | Shares I2C bus |
| SSD1306 SCL | PB6 | I2C1 Clock | 0x3C | Shares I2C bus |
| SSD1306 VCC | 3.3V | Power | -- | |
| ST-Link SWDIO | PA13 | SWD | -- | Debug |
| ST-Link SWCLK | PA14 | SWD | -- | Debug |
| USART1 TX | PA9 | UART1 | -- | Debug serial |
| USART1 RX | PA10 | UART1 | -- | Debug serial |

### Important Notes
- BME280 and SSD1306 share the same I2C1 bus (PB6/PB7)
- BME280 address is 0x76 (when SDO pin is connected to GND)
- SSD1306 address is 0x3C (when SA0 pin is connected to GND)
- Use 4.7k pull-up resistors on SDA and SCL lines

## Alert Thresholds (Configurable)
| Parameter | Warning Low | Warning High |
|-----------|-------------|--------------|
| Temperature | 10 C | 35 C |
| Humidity | 30% | 80% |

## Tech Stack
- **MCU**: STM32F103C8T6 (ARM Cortex-M3, 72 MHz)
- **Sensor**: BME280 (Temperature + Humidity + Pressure)
- **Display**: SSD1306 128x64 OLED (I2C)
- **Framework**: STM32 HAL Library
- **IDE**: STM32CubeIDE
- **Debugger**: ST-Link V2 (SWD)
- **Language**: C

## Author
**Mothi Charan Naik Desavath** -- Embedded Systems Engineer