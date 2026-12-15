# RFID Door Access System

University project — *Project S1 - Digital manufacturing*, UFAR, 2026-2027
Team: Narek Tashchyan, Robert Yesayan, Erik Grigoryan, Lusine Karapetyan, Svetlana Muradyan
Professor: Narek Margaryan

A person holds an RFID card near the reader. An ESP32 checks the card's UID:

- **authorized card** → green LED, LCD shows `ACCESS GRANTED / Welcome!`, gate (servo) opens for 5 s
- **any other card** → red LED, LCD shows `ACCESS REFUSED` and the card UID, gate stays closed

![Architecture](docs/images/arch.png)

## Hardware

NodeMCU ESP-32S, RC522 RFID reader (13.56 MHz), 16×2 LCD with PCF8574T I2C adapter,
RGB LED module (common cathode), Tower Pro SG90 servo, breadboard and jumper wires.
Full wiring: [docs/wiring.md](docs/wiring.md).

## Software

| Sketch | What it does |
|---|---|
| `firmware/rfid_scan/rfid_scan.ino` | Reads a card and prints its UID (use it to find the UID of a new card) |
| `firmware/rfid_access/rfid_access.ino` | Main program: card check, LCD, LED, servo gate, debug output |

## How to run

1. Install Arduino IDE 2 and, in Boards Manager, **esp32 by Espressif Systems**.
2. In Library Manager install: **MFRC522** by GithubCommunity (1.4.x), **LiquidCrystal I2C** by Frank de Brabander, **ESP32Servo** by Kevin Harrington.
3. Open `firmware/rfid_access/rfid_access.ino`.
4. Tools → Board → **ESP32 Dev Module**; Tools → Port → `/dev/cu.usbserial-…` (macOS).
5. Upload (hold the **BOOT** button if it stops at `Connecting....`).
6. Serial Monitor at **115200 baud**.

To authorize another card: upload `rfid_scan.ino`, scan the card, and copy its UID bytes into
`AUTHORIZED_UID[]` at the top of `rfid_access.ino`.

## Status

Done: UID reading, one authorized card, LCD messages, RGB LED, servo gate.
Planned: buzzer, entry logging on the laptop (CSV), several named cards, master card, enclosure.

## Known limitations

- The system trusts the card UID only; UIDs can be copied. Not for real security use.
- The RGB LED module is dim on 3.3 V outputs.
- The LCD runs on 5 V and pulls SDA/SCL to 5 V; an I2C level shifter is recommended.
# rfid-door-access
