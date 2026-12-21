const byte DATA[8] = {2, 3, 4, 5, 6, 7, 8, 9};

const byte OE  = 10;
const byte WR  = 11;
const byte BS  = 12;
const byte XA0 = 13;
const byte XA1 = A0;
const byte XTAL = A1;

void pulse() {
  delayMicroseconds(10);
  digitalWrite(XTAL, HIGH);
  delayMicroseconds(10);
  digitalWrite(XTAL, LOW);
  delayMicroseconds(10);
}

void setData(byte value) {
  digitalWrite(OE, HIGH);

  for (byte i = 0; i < 8; i++) {
    digitalWrite(DATA[i], bitRead(value, i));
    pinMode(DATA[i], OUTPUT);
  }
}

void loadCommand(byte command) {
  digitalWrite(BS, LOW);
  digitalWrite(XA1, HIGH);
  digitalWrite(XA0, LOW);
  setData(command);
  pulse();
}

void loadData(byte value) {
  digitalWrite(BS, LOW);
  digitalWrite(XA1, LOW);
  digitalWrite(XA0, HIGH);
  setData(value);
  pulse();
}

byte readData() {
  byte result = 0;

  for (byte i = 0; i < 8; i++) {
    pinMode(DATA[i], INPUT);
    digitalWrite(DATA[i], LOW);
  }

  digitalWrite(OE, LOW);
  delayMicroseconds(20);

  for (byte i = 0; i < 8; i++) {
    bitWrite(result, i, digitalRead(DATA[i]));
  }

  digitalWrite(OE, HIGH);
  delayMicroseconds(20);

  return result;
}

byte readSignature(byte address) {
  loadCommand(0x08);

  digitalWrite(XA0, LOW);
  digitalWrite(XA1, LOW);
  digitalWrite(BS, LOW);

  setData(address);
  pulse();

  return readData();
}

byte readFuses() {
  loadCommand(0x04);
  digitalWrite(BS, HIGH);
  return readData();
}

void waitFor(char c) {
  while (true) {
    if (Serial.available()) {
      if (Serial.read() == c) return;
    }
  }
}

void setup() {
  Serial.begin(115200);

  digitalWrite(OE, HIGH);
  digitalWrite(WR, HIGH);

  pinMode(OE, OUTPUT);
  pinMode(WR, OUTPUT);
  pinMode(BS, OUTPUT);
  pinMode(XA0, OUTPUT);
  pinMode(XA1, OUTPUT);
  pinMode(XTAL, OUTPUT);

  digitalWrite(BS, LOW);
  digitalWrite(XA0, LOW);
  digitalWrite(XA1, LOW);
  digitalWrite(XTAL, LOW);

  Serial.println("Programator RCEN AT90S1200");
  Serial.println("Przeloz RESET z GND na 12V.");
  Serial.println("Nastepnie wyslij literke T.");

  waitFor('T');

  delay(100);

  byte s0 = readSignature(0);
  byte s1 = readSignature(1);
  byte s2 = readSignature(2);

  Serial.print("Sygnatura: ");
  Serial.print(s0, HEX);
  Serial.print(" ");
  Serial.print(s1, HEX);
  Serial.print(" ");
  Serial.println(s2, HEX);

  if (s0 != 0x1E || s1 != 0x90 || s2 != 0x01) {
    Serial.println("BLAD! Zapis anulowany.");
    Serial.println("Odlacz 12V od RESET.");
    return;
  }

  byte fuses = readFuses();

  Serial.print("Fuse/Lock: 0x");
  Serial.println(fuses, HEX);

  if ((fuses & 0x01) == 0) {
    Serial.println("RCEN jest juz aktywny!");
    Serial.println("Odlacz 12V od RESET.");
    return;
  }

  Serial.println("RCEN jest wylaczony.");
  Serial.println("Wyslij W, aby go wlaczyc.");

  waitFor('W');

  // Zachowanie SPIEN, aktywacja RCEN
  byte newFuse = 0xDE | (fuses & 0x20);

  loadCommand(0x40);
  loadData(newFuse);

  digitalWrite(WR, LOW);
  delayMicroseconds(1500);
  digitalWrite(WR, HIGH);

  delay(20);

  byte result = readFuses();

  Serial.print("Fuse/Lock po zapisie: 0x");
  Serial.println(result, HEX);

  if ((result & 0x01) == 0) {
    Serial.println("SUKCES! RCEN aktywny.");
  } else {
    Serial.println("BLAD zapisu RCEN.");
  }

  Serial.println("Odlacz 12V od RESET.");
}

void loop() {
}