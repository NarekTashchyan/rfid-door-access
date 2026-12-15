/*
  RFID door project - step 1: scan a card and show its UID

  Works on both boards: the pins are chosen automatically from the board
  selected in Tools -> Board.

  RC522 pin   | ESP32 dev board        | Arduino Uno
  ------------+------------------------+------------
  SDA (SS)    | GPIO 5   (D5 / IO5)    | D10
  SCK         | GPIO 18  (D18 / IO18)  | D13
  MOSI        | GPIO 23  (D23 / IO23)  | D11
  MISO        | GPIO 19  (D19 / IO19)  | D12
  RST         | GPIO 4   (P4)          | D9
  IRQ         | not connected          | not connected
  3.3V        | 3V3                    | 3.3V   (NEVER 5V)
  GND         | GND                    | GND

  Library: "MFRC522" by GithubCommunity (version 1.4.x) from the Library Manager.

  Usage: upload, open Tools -> Serial Monitor at 115200 baud, hold a card
  near the reader. Each card is printed once; take it away and bring it back
  to read it again.
*/

#include <SPI.h>
#include <MFRC522.h>

#if defined(ESP32)
  // ESP32: SPI.begin() uses the default VSPI pins SCK 18, MISO 19, MOSI 23.
  const byte PIN_RFID_SS  = 5;
  const byte PIN_RFID_RST = 4;    // P22 is used by the LCD (I2C SCL)
#else
  // Arduino Uno: hardware SPI is fixed on SCK 13, MISO 12, MOSI 11.
  const byte PIN_RFID_SS  = 10;
  const byte PIN_RFID_RST = 9;
#endif

const unsigned long SERIAL_BAUD = 115200;

MFRC522 rfid(PIN_RFID_SS, PIN_RFID_RST);

unsigned long scanCount = 0;

// Prints the UID as uppercase hex, e.g. "04 A1 B2 C3" (with spaces)
// or "04A1B2C3" (without spaces, the format used later in the log).
void printUid(const MFRC522::Uid &uid, bool withSpaces) {
  for (byte i = 0; i < uid.size; i++) {
    if (withSpaces && i > 0) Serial.print(' ');
    if (uid.uidByte[i] < 0x10) Serial.print('0');   // keep two digits per byte
    Serial.print(uid.uidByte[i], HEX);
  }
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  while (!Serial) { }     // harmless on the Uno, needed on some other boards

  SPI.begin();
  rfid.PCD_Init();
  delay(50);              // give the reader a moment after reset

  // Check that the RC522 answers. 0x00 or 0xFF means no reader / bad wiring.
  byte version = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  Serial.println();
  Serial.println(F("=== RFID scanner ==="));
  if (version == 0x00 || version == 0xFF) {
    Serial.println(F("ERROR: RC522 not found. Check the wiring table at the top of this file."));
    while (true) { }      // stop here until the board is reset
  }
  Serial.print(F("RC522 found, firmware version 0x"));
  Serial.println(version, HEX);
  Serial.println(F("Hold a card near the reader..."));
}

void loop() {
  // Nothing to do until a new card is in the field and its UID is read.
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  scanCount++;
  MFRC522::PICC_Type type = rfid.PICC_GetType(rfid.uid.sak);

  Serial.println();
  Serial.print(F("Scan #"));
  Serial.println(scanCount);

  Serial.print(F("  UID:       "));
  printUid(rfid.uid, true);
  Serial.println();

  Serial.print(F("  UID (log): "));
  printUid(rfid.uid, false);
  Serial.println();

  Serial.print(F("  Length:    "));
  Serial.print(rfid.uid.size);
  Serial.println(F(" bytes"));

  Serial.print(F("  Card type: "));
  Serial.println(rfid.PICC_GetTypeName(type));

  // Put the card to sleep so it is not read again while it stays on the reader.
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
