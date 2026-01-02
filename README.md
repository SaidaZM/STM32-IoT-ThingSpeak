# STM32 IoT – ADC + DMA + ESP8266 + ThingSpeak

This project demonstrates an **IoT embedded application** based on an **STM32F4 microcontroller**.
It acquires data from **three analog inputs** using the **ADC in scan mode with DMA**, triggered
periodically by **TIM2**, and sends the acquired data to the **ThingSpeak cloud platform**
using an **ESP8266 WiFi module** via **UART and HTTP protocol**.

---

## 📌 Features

- STM32F4 microcontroller (register-level programming)
- ADC in scan mode (3 channels)
- DMA for efficient data transfer
- Timer-triggered sampling using TIM2 (TRGO)
- ESP8266 WiFi communication via AT commands
- HTTP GET request to ThingSpeak
- Periodic cloud data upload
- No HAL / No RTOS (bare-metal approach)

---

## 🧰 Hardware Requirements

- STM32F4xx development board
- ESP8266 WiFi module
- 3 analog sensors  
  (e.g. potentiometers, temperature sensor, light sensor)
- USB-to-UART (if required)
- Stable 3.3V power supply for ESP8266

⚠️ **Note**: ESP8266 and Bluetooth modules are **not analog sensors** and are used only for communication.

---

## 🔌 Pin Configuration

| Peripheral | STM32 Pin |
|----------|-----------|
| ADC Channel 1 | PA1 |
| ADC Channel 2 | PA2 |
| ADC Channel 3 | PA3 |
| USART3 TX | PB10 |
| USART3 RX | PB11 |
| Timer Trigger | TIM2 |

---

## ⚙️ Software Architecture

- **ADC1** configured in scan mode for 3 channels
- **DMA2 Stream0** transfers ADC results to memory buffer
- **TIM2** generates periodic trigger (TRGO)
- **USART3** communicates with ESP8266
- **ThingSpeak** receives data via HTTP GET request

---

## 🌐 ThingSpeak Configuration

- Create a ThingSpeak channel
- Enable **3 fields**
- Replace the following macros in `main.c`:

```c
#define WIFI_SSID           "YOUR_WIFI_SSID"
#define WIFI_PASSWORD       "YOUR_WIFI_PASSWORD"
#define THINGSPEAK_API_KEY  "YOUR_API_KEY"

Author: Saida Zmitri
