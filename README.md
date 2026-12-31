# HeatGuard

HeatGuard is a low-cost, open hardware device that warns people in classrooms when heat becomes dangerous. It measures temperature and humidity, calculates the heat index, and alerts the room with an LED and a buzzer.

> **Project status:** The PCB schematic and layout are designed in EasyEDA. The board has not been manufactured or tested yet, and the firmware is in planning.

## Why

Summer temperatures are rising, and many classrooms are not built to stay safe during heat waves. Students and teachers often do not notice dangerous conditions until someone feels unwell. HeatGuard gives a clear, local warning that does not depend on an internet connection.

## Features (planned)

- Measures air temperature and relative humidity with a BME280 sensor
- Calculates the heat index, which describes how hot conditions feel to the body
- Shows a status LED and sounds a buzzer when the heat index passes a configurable threshold
- Runs on USB power (5 V)
- Uses a custom two-layer PCB designed in EasyEDA

## Hardware

### Main components

| Ref | Part | Description | LCSC |
|-----|------|-------------|------|
| U1 | ESP32-WROOM-32E-N4 | Wi-Fi and Bluetooth microcontroller module, 4 MB flash | C701341 |
| U2 | BME280 | Temperature, humidity and pressure sensor, I²C | C92489 |
| U3 | AMS1117-3.3 | 3.3 V LDO regulator, SOT-223 | C6186 |
| U4 | CH340C | USB-to-UART bridge for programming | C84681 |
| USB2 | TYPE-C 16PIN | USB-C receptacle | C393939 |
| BUZZER1 | FUET-9650B-3V | Active buzzer, 3 kHz, SMD | C391032 |
| D1 | KT-0603R | Red status LED, 0603 | C2286 |
| R2, R4 | 5.1 kΩ, 0603 | USB-C CC pull-downs | C23186 |
| R1, R5 | 10 kΩ, 0603 | Pull-ups (EN and BOOT) | C25804 |
| R3 | 330 Ω, 0603 | LED current limit | To be confirmed |
| C1, C3, C4 | 100 nF, 0603 | Decoupling | C14663 |
| C2 | 10 µF, 0603 | Regulator output filtering | C19702 |
| SW1, SW2 | Tactile switch | BOOT and RESET | To be confirmed |

Parts marked "To be confirmed" still need an LCSC number before ordering.

### Pin assignments

| Function | ESP32 pin (GPIO) |
|----------|------------------|
| I²C SDA (BME280) | IO21 |
| I²C SCL (BME280) | IO22 |
| Buzzer | IO25 |
| Status LED | IO26 |
| BOOT button | IO0 |
| UART TX (to CH340C) | TXD0 (GPIO1) |
| UART RX (from CH340C) | RXD0 (GPIO3) |

### Power

USB-C provides 5 V. The AMS1117-3.3 regulator produces the 3.3 V rail for the ESP32 and the BME280. The CH340C is powered from 5 V.

## Programming

The board is programmed over USB through the CH340C. To enter firmware upload mode, hold BOOT, press RESET, and release BOOT. Automatic programming with DTR and RTS is not implemented yet.

The default threshold is a placeholder and has not been validated. It will be set after testing.

## Repository layout

```
HeatGuard/
├── hardware/     EasyEDA project files, schematic and BOM
├── firmware/     ESP32 source code (planned)
├── docs/         Documentation and photos (planned)
└── README.md
```

## Sustainable Development Goals

HeatGuard primarily supports **SDG 13 (Climate Action)** by helping schools adapt to extreme heat. It also supports **SDG 3 (Good Health and Well-being)** by reducing heat-related health risks and **SDG 4 (Quality Education)** by keeping learning environments safe.

## Contributing

Contributions are welcome, especially for firmware, PCB review and testing in real environments. Please open an issue before starting major changes.
