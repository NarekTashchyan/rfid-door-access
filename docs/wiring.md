# Wiring (NodeMCU ESP-32S)

Pin names (P5, P18 …) are printed on the **back** of the board. With the board face-up, count pins from the end opposite the USB port.

| Component | Component pin | ESP32 pin | Note |
|---|---|---|---|
| RC522 | SDA (SS) | P5 | SPI |
| RC522 | SCK | P18 | SPI |
| RC522 | MOSI | P23 | SPI |
| RC522 | MISO | P19 | SPI |
| RC522 | RST | P4 | moved from P22 (used by the LCD) |
| RC522 | IRQ | — | not connected |
| RC522 | 3.3V | 3V3 | **never 5 V** |
| RC522 | GND | GND | |
| 16×2 LCD (I2C) | SDA | P21 | default I2C |
| 16×2 LCD (I2C) | SCL | P22 | default I2C |
| 16×2 LCD (I2C) | VCC | 5 V rail | breadboard + rail, fed from the 5V pin |
| 16×2 LCD (I2C) | GND | GND rail | |
| RGB LED module | R / G / B | P25 / P26 / P27 | resistors on the module |
| RGB LED module | − | GND | common cathode |
| SG90 servo | orange (signal) | P13 | |
| SG90 servo | red (+) | 5 V rail | |
| SG90 servo | brown (−) | GND rail | |

Tip: a 470–1000 µF capacitor across the 5 V and GND rails reduces resets when the servo moves.
