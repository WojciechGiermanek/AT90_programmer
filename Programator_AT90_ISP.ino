#include <avr/pgmspace.h>

//====================================
//	WSAD DLA ST90S1200
//====================================
const uint16_t firmware[] PROGMEM = {

  // Przykladowy wsad: miganie LED na PD6 (pin 11)

  0xE400, 0xBB01, 0x9A96, 0xD003,
  0x9896, 0xD001, 0xCFFB, 0xE013,
  0xEF2F, 0xEF3F, 0x953A, 0xF7F1,
  0x952A, 0xF7D9, 0x951A, 0xF7C1,
  0x9508

};

//====================================
//	KONFIG SPI
//====================================
// Arduino UNO (ATmega328P, 16 MHz) -> AT90S1200, internal RC enabled.
const byte RST = 10, MOSI_PIN = 11, MISO_PIN = 12, SCK_PIN = 13;
const uint16_t WORDS = sizeof(firmware) / sizeof(firmware[0]);
static_assert(sizeof(firmware) <= 1024, "Firmware exceeds AT90S1200 Flash");

byte transferByte(byte data) {
  byte result = 0;
  for (int i = 7; i >= 0; --i) {
    digitalWrite(MOSI_PIN, bitRead(data, i));
    delayMicroseconds(50);
    digitalWrite(SCK_PIN, HIGH);
    delayMicroseconds(50);
    result = (result << 1) | digitalRead(MISO_PIN);
    digitalWrite(SCK_PIN, LOW);
  }
  return result;
}
byte command(byte a, byte b, byte c, byte d) {
  transferByte(a); transferByte(b); transferByte(c);
  return transferByte(d);
}
void enterISP() {
  digitalWrite(RST, LOW);
  pinMode(RST, OUTPUT);
  delay(20);
  digitalWrite(SCK_PIN, LOW);
  digitalWrite(MOSI_PIN, LOW);
  pinMode(MOSI_PIN, OUTPUT);
  pinMode(MISO_PIN, INPUT_PULLUP);
  pinMode(SCK_PIN, OUTPUT);
  digitalWrite(RST, HIGH);
  delay(10);
  digitalWrite(RST, LOW);
  delay(50);
  command(0xAC, 0x53, 0, 0);
}

void releaseBus(bool runTarget) {
  pinMode(MOSI_PIN, INPUT); digitalWrite(MOSI_PIN, LOW);
  pinMode(MISO_PIN, INPUT); digitalWrite(MISO_PIN, LOW);
  pinMode(SCK_PIN, INPUT); digitalWrite(SCK_PIN, LOW);
  digitalWrite(RST, runTarget ? HIGH : LOW);
}
//====================================
//  IDENTYFIKACJA MIKROKONTROLERA
//====================================
bool signature() {
  byte a = command(0x30, 0, 0, 0);
  byte b = command(0x30, 0, 1, 0);
  byte c = command(0x30, 0, 2, 0);
  Serial.print(F("Sygnatura: "));
  Serial.print(a, HEX); Serial.print(' ');
  Serial.print(b, HEX); Serial.print(' ');
  Serial.println(c, HEX);
  return a == 0x1E && b == 0x90 && c == 0x01;
}

bool enterChecked() {
  for (byte attempt = 0; attempt < 3; ++attempt) {
    enterISP();
    if (signature()) return true;
  }
  return false;
}
//======================================
//  KASOWANIE, ZAPIS I WERYFIKACJA FLASH
//======================================
void programTarget() {
  Serial.print(F("Firmware: ")); Serial.print(sizeof(firmware));
  Serial.println(F(" / 1024 bajtow"));
  if (!enterChecked()) {
    Serial.println(F("BLAD SYGNATURY. Nie kasowano pamieci."));
    releaseBus(false);
    return;
  }
  Serial.println(F("Kasowanie Flash i EEPROM..."));
  command(0xAC, 0x80, 0, 0);
  delay(100);
  if (!enterChecked()) {
    Serial.println(F("BLAD SYGNATURY po kasowaniu."));
    releaseBus(false);
    return;
  }
  Serial.println(F("Zapis..."));
  for (uint16_t i = 0; i < WORDS; ++i) {
    uint16_t w = pgm_read_word(&firmware[i]);
    command(0x40, highByte(i), lowByte(i), lowByte(w));
    delay(20);
    command(0x48, highByte(i), lowByte(i), highByte(w));
    delay(20);
  }
  Serial.println(F("Weryfikacja..."));
  for (uint16_t i = 0; i < WORDS; ++i) {
    uint16_t w = command(0x20, highByte(i), lowByte(i), 0);
    w |= (uint16_t)command(0x28, highByte(i), lowByte(i), 0) << 8;
    if (w != pgm_read_word(&firmware[i])) {
      Serial.print(F("BLAD pod adresem slowa: ")); Serial.println(i);
      releaseBus(false);
      return;
    }
  }
  releaseBus(true);
  Serial.println(F("SUKCES. Emulator 0x27 uruchomiony."));
}
//====================================
//	Inicjalizacja
//====================================
void setup() {
  Serial.begin(115200);
  digitalWrite(RST, HIGH); pinMode(RST, OUTPUT);
  releaseBus(true);
  Serial.println(F("AT90S1200 - PCF8574 write-only V8"));
  Serial.println(F("T - sygnatura, W - kasuj i zapisz, R - reset, S - rozmiar"));
}
//====================================
//	Pętla główna
//====================================
void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  switch(c) {
    case 'T': case 't': enterChecked(); releaseBus(true); break;
    case 'W': case 'w': programTarget(); break;
    case 'R': case 'r': digitalWrite(RST, LOW); delay(100); releaseBus(true); break;
    case 'S': case 's': Serial.println(sizeof(firmware)); break;
  }
}
