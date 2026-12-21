# AT90S1200 HVPP V2

Wersja eksperymentalna, bez testu fizycznego. Arduino UNO 16 MHz, AT90S1200 DIP20, ręczne 12 V na RESET. Dokumentacja Atmel 0838H–AVR–03/02, strony 37–43: https://ww1.microchip.com/downloads/en/DeviceDoc/DOC0838.PDF

## Połączenia

| UNO | AT90S1200 | Funkcja |
|---|---:|---|
| D2 | 12 | DATA0 |
| D3 | 13 | DATA1 |
| D4 | 14 | DATA2 |
| D5 | 15 | DATA3 |
| D6 | 16 | DATA4 |
| D7 | 17 | DATA5 |
| D8 | 18 | DATA6 |
| D9 | 19 | DATA7 |
| D10 | 6 | OE |
| D11 | 7 | WR |
| D12 | 8 | BS |
| D13 | 9 | XA0 |
| A0 | 11 | XA1 |
| A1 | 5 | XTAL1 |
| A2 | 3 | RDY/BSY (nowy przewód, wymagany do zapisu) |
| 5V | 20 | VCC |
| GND | 10 | GND |
| GND lub 12 V ręcznie | 1 | RESET |

Nóżki 2 i 4 wolne. Odłącz LCD, ISP oraz inne obciążenia. Masa PD wspólna z UNO. RESET nie jest połączony z żadnym wyjściem UNO. Zweryfikuj napięcie PD (11,5–12,5 V) przed podłączeniem. VCC 4,5–5,5 V. Nie zwieraj 12 V do GND ani 5 V. Nie zostawiaj 12 V na RESET po wyłączeniu VCC. Zalecany kondensator 100 nF przy VCC/GND.

## Uruchomienie

Przy wyłączonym zasilaniu połącz układ, RESET do GND. Zasil UNO i AT90, otwórz monitor 115200 baud z zakończeniem Newline (lub Both NL & CR). Poczekaj na komunikat inicjalizacji (BS=0). Odłącz RESET od GND, podłącz 12 V. Wpisz T i Enter. Oczekiwana sygnatura 1E 90 01. Zacznij od F, D, E (bez zapisu). Na końcu Q, odłącz 12 V, połącz RESET z GND, wyłącz zasilanie przed rozłączaniem. Nie resetuj UNO w czasie sesji HVPP.

## Menu

| Polecenie | Funkcja |
|---|---|
| T | Sygnatura / wejście do menu |
| F | Fuse i lock |
| 1 / 2 | Włącz / wyłącz RCEN |
| 3 / 4 | Włącz / wyłącz SPIEN |
| L / K | Lock mode 2 / 3 |
| C | Kasowanie Flash, EEPROM i lock |
| D | Odczyt Flash jako tablica C++ |
| E | Odczyt EEPROM jako hex |
| W | Zapis tablicy firmware[] do pustej Flash |
| P | Zapis jednego bajtu EEPROM (AA VV hex) |
| Q | Koniec sesji |
| H | Pomoc |

Operacje zmieniające pamięć wymagają osobnego potwierdzenia TAK. W nie kasuje automatycznie, sprawdza pustą Flash i weryfikuje pełne 1024 B po zapisie. C kasuje także EEPROM i odblokowuje lock bity; nie zmienia fuse. Zrób kopię przed C. P korzysta z automatycznego kasowania bajtu EEPROM. Fuse nie można zmieniać przy aktywnych lock bitach. Lock można cofnąć tylko przez C. Tryb 3 blokuje weryfikację pamięci. Przy błędzie RDY przerwij sesję i sprawdź połączenie. Nie wykonuj kolejnych zapisów bez ustalenia przyczyny.

## Szczegóły

Odczyt fuse/lock: LB1 bit 7, LB2 bit 6, SPIEN bit 5, RCEN bit 0. Zapis lock: LB1 bit 1, LB2 bit 2. Bity aktywne w stanie 0. Impuls WR fuse 1,5 ms, erase 10 ms; obie operacje nie sygnalizują BUSY. Flash/EEPROM/lock: impuls 10 us i kontrola RDY. Wsad przykładowy Blink na PD6; podłącz LED dopiero po odłączeniu HVPP, przez 330 Ω do GND. Nie testowano fizycznie.
