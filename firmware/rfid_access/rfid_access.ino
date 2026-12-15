/*
  RFID door project - step 5 (ESP32 only): authorized card + RGB LED + 16x2 LCD + servo gate
  Board: NodeMCU ESP-32S  (Arduino IDE: Tools -> Board -> ESP32 Dev Module)

  Scans a card:
    authorized card -> "ACCESS GRANTED" on screen + green LED + gate opens (servo to 90 deg)
    any other card  -> "ACCESS REFUSED" + the card's UID on screen + red LED, gate stays closed
  After RESULT_SHOW_MS the gate closes (servo to 0 deg), the screen goes back to
  "Scan your card" and the LED turns off.

  This version also prints DEBUG lines in the Serial Monitor:
    - why the board started (power on, reset button, brownout = power dip, crash...)
    - when the LED goes on and off, and after how many milliseconds
  so we can see what turns the LED off too early.

  Wiring (NodeMCU ESP-32S):

  RC522       | ESP32          RGB module | ESP32        LCD (I2C) | ESP32
  ------------+-------         -----------+------        ----------+------
  SDA (SS)    | P5             R          | P25          GND       | GND
  SCK         | P18            G          | P26          VCC       | 5V
  MOSI        | P23            B          | P27          SDA       | P21
  MISO        | P19            - (minus)  | GND          SCL       | P22
  RST         | P4
  IRQ         | not connected
  3.3V        | 3V3  (NEVER 5V)
  GND         | GND

  SG90 servo (gate)  | ESP32
  -------------------+------------------------------------------
  Orange (signal)    | P13
  Red (+)            | 5V   (shared with the LCD's VCC via the breadboard + rail)
  Brown (-)          | GND  (via the breadboard - rail)

  Libraries (Library Manager):
    "MFRC522" by GithubCommunity (version 1.4.x)
    "LiquidCrystal I2C" by Frank de Brabander
    "ESP32Servo" by Kevin Harrington
  Serial Monitor: 115200 baud.
*/

#include <SPI.h>
#include <Wire.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <esp_system.h>      // esp_reset_reason()
#include "driver/gpio.h"     // gpio_set_drive_capability()

// ---- Pins (NodeMCU ESP-32S) ----
const byte PIN_RFID_SS  = 5;
const byte PIN_RFID_RST = 4;
const byte PIN_LED_R    = 25;
const byte PIN_LED_G    = 26;
const byte PIN_LED_B    = 27;
const byte PIN_SERVO    = 13;
// LCD uses the default I2C pins: SDA = 21, SCL = 22

// ---- Settings ----
const unsigned long SERIAL_BAUD    = 115200;
const unsigned long RESULT_SHOW_MS = 5000;   // how long the result stays on LED and screen,
                                             // and how long the gate stays open

// Gate angles. Tune these on the real model: 0 = arm down (closed), 90 = arm up (open).
const int GATE_CLOSED_DEG = 0;
const int GATE_OPEN_DEG   = 90;

// The RGB module's "-" pin goes to GND (common cathode): HIGH turns a colour on.
// If the LED works the wrong way round, set this to true and wire its common pin to 3V3.
const bool LED_COMMON_ANODE = false;

// ---- The one authorized card ----
const byte AUTHORIZED_UID[] = { 0x7B, 0x5D, 0xA3, 0x11 };
const byte AUTHORIZED_UID_SIZE = sizeof(AUTHORIZED_UID);

MFRC522 rfid(PIN_RFID_SS, PIN_RFID_RST);
LiquidCrystal_I2C *lcd = nullptr;
Servo gate;
bool gateOpen = false;

// Result currently shown (LED colour is re-applied every loop while it is active).
bool resultActive = false;
bool resultRed = false, resultGreen = false, resultBlue = false;
unsigned long resultStartedAt = 0;

// ---------- LED ----------

void setLed(bool red, bool green, bool blue) {
  digitalWrite(PIN_LED_R, (red   != LED_COMMON_ANODE) ? HIGH : LOW);
  digitalWrite(PIN_LED_G, (green != LED_COMMON_ANODE) ? HIGH : LOW);
  digitalWrite(PIN_LED_B, (blue  != LED_COMMON_ANODE) ? HIGH : LOW);
}

// Prepares an LED pin: output, strongest drive (about 40 mA max) for a bit more brightness.
void setupLedPin(byte pin) {
  pinMode(pin, OUTPUT);
  gpio_set_drive_capability((gpio_num_t)pin, GPIO_DRIVE_CAP_3);
}

// ---------- LCD ----------

byte findLcdAddress() {
  const byte candidates[] = { 0x27, 0x3F };
  for (byte i = 0; i < sizeof(candidates); i++) {
    Wire.beginTransmission(candidates[i]);
    if (Wire.endTransmission() == 0) return candidates[i];
  }
  return 0;
}

void lcdShow(const char *line1, const char *line2) {
  if (lcd == nullptr) return;
  lcd->clear();
  lcd->setCursor(0, 0);
  lcd->print(line1);
  lcd->setCursor(0, 1);
  lcd->print(line2);
}

// ---------- Gate (servo) ----------

void openGate() {
  gate.write(GATE_OPEN_DEG);
  gateOpen = true;
  Serial.println(F("[GATE] open"));
}

void closeGate() {
  gate.write(GATE_CLOSED_DEG);
  gateOpen = false;
  Serial.println(F("[GATE] closed"));
}

// ---------- Result handling ----------

void startResult(bool red, bool green, bool blue, const char *line1, const char *line2) {
  resultRed = red; resultGreen = green; resultBlue = blue;
  resultActive = true;
  resultStartedAt = millis();
  setLed(red, green, blue);
  lcdShow(line1, line2);
  Serial.print(F("[DEBUG] LED ON  at "));
  Serial.print(resultStartedAt);
  Serial.println(F(" ms"));
}

void showIdle() {
  if (gateOpen) closeGate();
  setLed(false, false, false);
  lcdShow("Scan your card", "");
}

// ---------- RFID ----------

void uidToText(const MFRC522::Uid &uid, char *text, size_t textSize) {
  bool withSpaces = (uid.size <= 5);
  size_t pos = 0;
  text[0] = '\0';
  for (byte i = 0; i < uid.size && pos + 3 < textSize; i++) {
    if (withSpaces && i > 0) text[pos++] = ' ';
    snprintf(text + pos, textSize - pos, "%02X", uid.uidByte[i]);
    pos += 2;
  }
}

bool isAuthorized(const MFRC522::Uid &uid) {
  if (uid.size != AUTHORIZED_UID_SIZE) return false;
  for (byte i = 0; i < AUTHORIZED_UID_SIZE; i++) {
    if (uid.uidByte[i] != AUTHORIZED_UID[i]) return false;
  }
  return true;
}

// ---------- Debug: why did the board start? ----------

const char *resetReasonText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:  return "power on";
    case ESP_RST_EXT:      return "external reset";
    case ESP_RST_SW:       return "software restart (e.g. after upload)";
    case ESP_RST_PANIC:    return "CRASH (panic)";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "WATCHDOG (program froze)";
    case ESP_RST_BROWNOUT: return "BROWNOUT (power dipped too low)";
    default:               return "other";
  }
}

// ---------- setup / loop ----------

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(200);
  Serial.println();
  Serial.println(F("=== RFID access control (ESP32) ==="));
  Serial.print(F("[DEBUG] Board started because: "));
  Serial.println(resetReasonText());

  setupLedPin(PIN_LED_R);
  setupLedPin(PIN_LED_G);
  setupLedPin(PIN_LED_B);

  // LED wiring test: red, green, blue, 1 s each, then off.
  Serial.println(F("[DEBUG] LED test: red"));   setLed(true, false, false);  delay(1000);
  Serial.println(F("[DEBUG] LED test: green")); setLed(false, true, false);  delay(1000);
  Serial.println(F("[DEBUG] LED test: blue"));  setLed(false, false, true);  delay(1000);
  setLed(false, false, false);

  // Gate: standard 50 Hz servo signal, 500-2400 us pulse range (fits the SG90).
  gate.setPeriodHertz(50);
  gate.attach(PIN_SERVO, 500, 2400);
  closeGate();

  Wire.begin();   // SDA 21, SCL 22
  byte lcdAddress = findLcdAddress();
  if (lcdAddress != 0) {
    lcd = new LiquidCrystal_I2C(lcdAddress, 16, 2);
    lcd->init();
    lcd->backlight();
    Serial.print(F("LCD found at address 0x"));
    Serial.println(lcdAddress, HEX);
    lcdShow("RFID door", "Starting...");
  } else {
    Serial.println(F("LCD not found (check SDA/SCL/VCC/GND). Continuing without screen."));
  }

  SPI.begin();
  rfid.PCD_Init();
  delay(50);
  byte version = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  if (version == 0x00 || version == 0xFF) {
    Serial.println(F("ERROR: RC522 not found. Check the wiring table at the top of this file."));
    setLed(true, false, false);
    lcdShow("ERROR:", "RFID not found");
    while (true) { delay(1000); }
  }

  Serial.println(F("RC522 ready. Scan a card..."));
  showIdle();
}

void loop() {
  if (resultActive) {
    unsigned long elapsed = millis() - resultStartedAt;
    if (elapsed >= RESULT_SHOW_MS) {
      resultActive = false;
      showIdle();
      Serial.print(F("[DEBUG] LED OFF after "));
      Serial.print(elapsed);
      Serial.println(F(" ms"));
    } else {
      // Keep the colour on: re-apply it every loop in case anything switched it off.
      setLed(resultRed, resultGreen, resultBlue);
    }
  }

  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  char uidText[21];
  uidToText(rfid.uid, uidText, sizeof(uidText));

  Serial.println();
  Serial.print(F("Card: "));
  Serial.println(uidText);

  if (isAuthorized(rfid.uid)) {
    Serial.println(F(">>> ACCESS GRANTED <<<"));
    startResult(false, true, false, "ACCESS GRANTED", "Welcome!");
    openGate();
  } else {
    Serial.println(F(">>> ACCESS REFUSED <<<"));
    startResult(true, false, false, "ACCESS REFUSED", uidText);
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
