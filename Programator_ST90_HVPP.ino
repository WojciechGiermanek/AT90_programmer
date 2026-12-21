#include <Arduino.h>
#include <avr/pgmspace.h>

// AT90S1200 HVPP V2 - Atmel 0838H-AVR-03/02, pp. 37-43.
// RESET 12 V manually controlled. Never connect RESET to Arduino.
const byte DATA[8] = {2,3,4,5,6,7,8,9};
const byte OE=10, WR=11, BS=12, XA0=13, XA1=A0, XTAL=A1, RDY=A2;

// Example image: blink PD6 (pin 11), about 0.195 s per state at 1 MHz.
// Replace this array with your own 16-bit AVR words.
const uint16_t firmware[] PROGMEM = {
  0xE400, 0xBB01, 0x9A96, 0xD003,
  0x9896, 0xD001, 0xCFFB, 0xEF1F,
  0xEF2F, 0x952A, 0xF7F1, 0x951A,
  0xF7D9, 0x9508
};
static_assert(sizeof(firmware)>0 && sizeof(firmware)<=1024, "Flash size");

// Bus and command primitives
void inputBus() {
  for(byte i=0;i<8;i++){ pinMode(DATA[i],INPUT); digitalWrite(DATA[i],LOW); }
}
void idle() {
  digitalWrite(OE,HIGH); digitalWrite(WR,HIGH);
  inputBus(); digitalWrite(BS,LOW); digitalWrite(XA0,LOW);
  digitalWrite(XA1,LOW); digitalWrite(XTAL,LOW);
}
void load(byte action, bool high, byte value) {
  digitalWrite(OE,HIGH); delayMicroseconds(10);
  digitalWrite(BS,high); digitalWrite(XA0,action&1);
  digitalWrite(XA1,(action>>1)&1);
  for(byte i=0;i<8;i++){ digitalWrite(DATA[i],bitRead(value,i)); pinMode(DATA[i],OUTPUT); }
  delayMicroseconds(10); digitalWrite(XTAL,HIGH);
  delayMicroseconds(10); digitalWrite(XTAL,LOW); delayMicroseconds(10);
}
void cmd(byte c){load(2,false,c);}
void addr(uint16_t a){load(0,true,highByte(a));load(0,false,lowByte(a));}
byte readByte(bool high){
  inputBus(); digitalWrite(BS,high); delayMicroseconds(10);
  digitalWrite(OE,LOW); delayMicroseconds(20);
  byte v=0; for(byte i=0;i<8;i++) bitWrite(v,i,digitalRead(DATA[i]));
  digitalWrite(OE,HIGH); delayMicroseconds(10); return v;
}
void pulseWR(unsigned int us){
  delayMicroseconds(10); digitalWrite(WR,LOW); delayMicroseconds(us);
  digitalWrite(WR,HIGH); delayMicroseconds(10);
}
bool writeByte(bool high, byte v){
  // Fig. 31/32: latch data with BS low, then select byte for WR.
  load(1,false,v); digitalWrite(BS,high); pulseWR(10);
  // Require busy assertion, then ready; fail on missing RDY wire.
  // pulseWR returns ~10 us after WR rises, well within 0.5 ms minimum cycle.
  if(digitalRead(RDY)!=LOW){Serial.println(F("BLAD: brak BUSY"));return false;}
  unsigned long start=millis();
  while(digitalRead(RDY)==LOW){if(millis()-start>=50){Serial.println(F("BLAD: timeout RDY"));return false;}}
  delayMicroseconds(10); return true;
}
void hex8(byte v){if(v<16)Serial.print('0');Serial.print(v,HEX);}
void hex16(uint16_t v){hex8(highByte(v));hex8(lowByte(v));}
bool signature(){
  byte s[3]; cmd(0x08);
  for(byte i=0;i<3;i++){load(0,false,i);s[i]=readByte(false);}
  Serial.print(F("SYGNATURA: "));for(byte i=0;i<3;i++){hex8(s[i]);Serial.print(' ');}Serial.println();
  return s[0]==0x1E && s[1]==0x90 && s[2]==0x01;
}
byte fuses(){cmd(0x04);return readByte(true);}
void showFuses(){
  byte f=fuses();Serial.print(F("Fuse/Lock: 0x"));hex8(f);Serial.println();
  Serial.print(F("RCEN: "));Serial.println((f&1)?F("OFF"):F("ON"));
  Serial.print(F("SPIEN: "));Serial.println((f&0x20)?F("OFF"):F("ON"));
  Serial.print(F("LB1/LB2: "));Serial.print((f>>7)&1);Serial.print('/');Serial.println((f>>6)&1);
}
uint16_t flashWord(uint16_t a){cmd(0x02);addr(a);byte lo=readByte(false);byte hi=readByte(true);return uint16_t(hi)<<8|lo;}
byte eeByte(byte a){cmd(0x03);load(0,false,a);return readByte(false);}
// All destructive actions require explicit confirmation on a separate line.
bool line(char *s, byte n){
  byte i=0;bool overflow=false;
  for(;;){if(!Serial.available())continue;char c=Serial.read();if(c=='\r')continue;
    if(c=='\n'){s[i]=0;return !overflow;}if(i<n-1)s[i++]=c;else overflow=true;}
}
bool confirm(){
  char s[20];Serial.println(F("Wpisz TAK i Enter, inaczej anulowanie."));
  return line(s,sizeof(s)) && !strcmp(s,"TAK");
}
bool unlocked(){if((fuses()&0xC0)!=0xC0){Serial.println(F("LOCK aktywny. Najpierw C (kasuje dane)."));return false;}return true;}
void changeFuse(byte mask,bool off){
  if(!unlocked())return; byte old=fuses();byte v=0xDE|(old&0x21);
  if(off)v|=mask;else v&=~mask;
  Serial.print(F("Nowe fuse: 0x"));hex8(v);Serial.println();
  if((old&0x21)==(v&0x21)){Serial.println(F("Bez zmian."));return;}
  if(!confirm()||!signature())return;
  cmd(0x40);load(1,false,v);pulseWR(1500);delay(20);
  Serial.println((fuses()&0x21)==(v&0x21)?F("OK fuse"):F("BLAD fuse"));showFuses();
}
void lockBits(bool both){
  byte old=fuses();if(!both && !(old&0x40)){Serial.println(F("Nie mozna cofnac LB2 bez erase."));return;}
  Serial.println(F("Blokada zapisu; tryb 3 blokuje takze weryfikacje."));
  if(!confirm()||!signature())return;
  cmd(0x20);bool ok=writeByte(false,both?0xF9:0xFD);
  if(ok){byte expect=(old&0xC0)&(both?0:0x40);Serial.println((fuses()&0xC0)==expect?F("OK lock"):F("BLAD lock"));}showFuses();
}
bool blank(){
  for(uint16_t i=0;i<512;i++)if(flashWord(i)!=0xFFFF)return false;
  for(byte i=0;i<64;i++)if(eeByte(i)!=0xFF)return false;
  return true;
}
void eraseChip(){
  byte old=fuses();Serial.println(F("UWAGA: kasowanie FLASH + EEPROM + LOCK."));
  if(!confirm()||!signature())return;
  cmd(0x80);pulseWR(10000);delay(20);
  byte now=fuses();bool ok=(now&0xC0)==0xC0 && (now&0x21)==(old&0x21) && blank();
  Serial.println(ok?F("OK erase + blank check"):F("BLAD erase"));
}
void dumpFlash(){
  if((fuses()&0xC0)==0){Serial.println(F("Odczyt zablokowany"));return;}
  Serial.println(F("const uint16_t firmware[] PROGMEM = {"));
  for(uint16_t i=0;i<512;i++){if(i%8==0)Serial.print(F("  "));Serial.print(F("0x"));hex16(flashWord(i));if(i!=511)Serial.print(F(", "));if(i%8==7)Serial.println();}Serial.println(F("};"));
}
void dumpEEPROM(){
  if((fuses()&0xC0)==0){Serial.println(F("Odczyt zablokowany"));return;}
  for(byte i=0;i<64;i++){if(i%16==0){hex8(i);Serial.print(F(": "));}hex8(eeByte(i));Serial.print(' ');if(i%16==15)Serial.println();}
}
void programFlash(){
  if(!unlocked())return;
  // No implicit erase: require entire Flash blank before writing.
  for(uint16_t i=0;i<512;i++)if(flashWord(i)!=0xFFFF){Serial.println(F("Flash niepusta. Uzyj C."));return;}
  Serial.println(F("Zapis tablicy firmware[]."));if(!confirm()||!signature())return;
  for(uint16_t i=0;i<sizeof(firmware)/2;i++){
    uint16_t w=pgm_read_word(&firmware[i]);cmd(0x10);addr(i);
    if(lowByte(w)!=0xFF && !writeByte(false,lowByte(w)))return;
    if(highByte(w)!=0xFF && !writeByte(true,highByte(w)))return;
  }
  for(uint16_t i=0;i<512;i++){uint16_t expected=i<sizeof(firmware)/2?pgm_read_word(&firmware[i]):0xFFFF;if(flashWord(i)!=expected){Serial.print(F("BLAD Flash @ "));hex16(i);Serial.println();return;}}
  Serial.println(F("OK Flash: wszystkie 1024 B zweryfikowane"));
}
int nibble(char c){if(c>='0'&&c<='9')return c-'0';if(c>='A'&&c<='F')return c-'A'+10;if(c>='a'&&c<='f')return c-'a'+10;return -1;}
void programEEPROM(){
  if(!unlocked())return;char s[16];Serial.println(F("Podaj adres i bajt HEX: AA VV (00-3F)."));
  if(!line(s,sizeof(s))||strlen(s)!=5||s[2]!=' '){Serial.println(F("BLAD formatu"));return;}
  int a=nibble(s[0]),b=nibble(s[1]),c=nibble(s[3]),d=nibble(s[4]);
  if(a<0||b<0||c<0||d<0||a>3){Serial.println(F("BLAD zakresu"));return;}
  byte address=a*16+b,value=c*16+d;
  if(!confirm()||!signature())return;
  cmd(0x11);load(0,false,address);if(!writeByte(false,value))return;
  Serial.println(eeByte(address)==value?F("OK EEPROM"):F("BLAD EEPROM"));
}
void menu(){Serial.println(F("T sygnatura | F fuse/lock | 1 RC ON | 2 RC OFF | 3 ISP ON | 4 ISP OFF\nL lock 2 | K lock 3 | C erase | D Flash dump | E EEPROM dump\nW Flash write | P EEPROM write | Q koniec | H pomoc"));}
bool active=false;
void setup(){
  Serial.begin(115200);digitalWrite(OE,HIGH);digitalWrite(WR,HIGH);
  pinMode(OE,OUTPUT);pinMode(WR,OUTPUT);pinMode(BS,OUTPUT);pinMode(XA0,OUTPUT);pinMode(XA1,OUTPUT);pinMode(XTAL,OUTPUT);pinMode(RDY,INPUT);idle();
  Serial.println(F("AT90S1200 HVPP V2. RESET poczatkowo GND. Przy 5 V VCC przeloz RESET na 12 V. Wpisz T + Enter."));
}
void loop(){
  char s[16];if(!line(s,sizeof(s))||strlen(s)!=1)return;char c=toupper(s[0]);
  if(c=='Q'){idle();active=false;Serial.println(F("Odlacz 12 V RESET, polacz RESET z GND, wylacz oba zasilania przed rozlaczeniem."));return;}
  if(c=='T'){active=signature();idle();if(active)menu();else Serial.println(F("BLAD sygnatury"));return;}
  if(!active){Serial.println(F("Najpierw T"));return;}
  if(c=='H'){menu();return;}
  if(!signature()){active=false;idle();return;}
  switch(c){case 'F':showFuses();break;case '1':changeFuse(1,false);break;case '2':changeFuse(1,true);break;case '3':changeFuse(0x20,false);break;case '4':changeFuse(0x20,true);break;case 'L':lockBits(false);break;case 'K':lockBits(true);break;case 'C':eraseChip();break;case 'D':dumpFlash();break;case 'E':dumpEEPROM();break;case 'W':programFlash();break;case 'P':programEEPROM();break;default:menu();}
  idle();
}
