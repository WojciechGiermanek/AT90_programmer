# AT90S1200 Programmer

![Platforma](https://img.shields.io/badge/platform-Arduino%20UNO-00979D)
![MCU](https://img.shields.io/badge/MCU-AT90S1200-blue)
![Interfejs](https://img.shields.io/badge/interfejs-ISP%20%2F%20HVPP-orange)
![Licencja](https://img.shields.io/badge/license-MIT-green)

Zestaw dwóch dedykowanych programatorów mikrokontrolera **Atmel AT90S1200**, wykorzystujących Arduino UNO (ATmega328P). Projekt umożliwia programowanie pamięci Flash bezpośrednio kodem maszynowym AVR oraz przewiduje konfigurację mikrokontrolera za pomocą programowania wysokonapięciowego.

Celem projektu jest umożliwienie pracy ze starszym mikrokontrolerem AVR przy użyciu prostych, ogólnodostępnych elementów, bez konieczności korzystania z dedykowanego programatora sprzętowego.

## Dostępne programatory

### ISP – In-System Programming

Programator szeregowy przeznaczony do codziennego wgrywania i testowania własnych programów na AT90S1200. W konfiguracji z aktywnym wewnętrznym oscylatorem RC nie wymaga zewnętrznego zegara ani napięcia 12 V.

- Odczyt i sprawdzanie sygnatury mikrokontrolera.
- Kasowanie pamięci Flash i EEPROM.
- Zapis wymiennego wsadu z tablicy `firmware[]`.
- Automatyczna weryfikacja zapisanego wsadu Flash.
- Reset i uruchamianie mikrokontrolera.
- Programowa komunikacja ISP przez sześć połączeń, łącznie z zasilaniem.

**Kod:** [Programator_AT90_ISP.ino](Programator_AT90_ISP.ino)  
**Dokumentacja i schemat:** [README_ISP.md](README_ISP.md)

### HVPP – High Voltage Parallel Programming

Programator równoległy wykorzystujący napięcie 12 V na wejściu RESET. Rozszerzona wersja V2 została przygotowana jako narzędzie konfiguracyjne i ratunkowe, m.in. do aktywacji wewnętrznego oscylatora oraz przywracania dostępu przez ISP.

- Odczyt sygnatury, fuse bitów i lock bitów.
- Konfiguracja RCEN oraz SPIEN.
- Ustawianie zabezpieczeń pamięci.
- Kasowanie mikrokontrolera i sprawdzanie pustej pamięci.
- Odczyt i zapis Flash oraz EEPROM.
- Eksport Flash jako tablicy C++ zgodnej z programatorem ISP.
- Kontrola sygnału RDY/BSY oraz potwierdzanie operacji zmieniających pamięć.

> **Status: eksperymentalny.** Rozszerzona wersja HVPP V2 nie została jeszcze przetestowana na fizycznym mikrokontrolerze. Powyższe funkcje są zaimplementowane w kodzie, ale ich działanie sprzętowe wymaga potwierdzenia.

**Kod:** [Programator_ST90_HVPP.ino](Programator_ST90_HVPP.ino)  
**Dokumentacja i schemat:** [README_MVPP.md](README_MVPP.md)

## Porównanie funkcji

| Funkcja | ISP | HVPP V2* |
|---|:---:|:---:|
| Odczyt sygnatury | Tak | Tak |
| Kasowanie układu | Tak | Tak |
| Zapis Flash | Tak | Tak |
| Weryfikacja zapisu Flash | Tak | Tak |
| Eksport zawartości Flash | Nie | Tak |
| Odczyt i zapis EEPROM | Nie | Tak |
| Odczyt i zmiana fuse bitów | Nie | Tak |
| Ustawianie lock bitów | Nie | Tak |
| Praca bez aktywnego ISP | Nie | Tak |
| Napięcie 12 V na RESET | Nie | Tak |

\* Funkcje zaimplementowane, niepotwierdzone testem sprzętowym w wersji V2.

## Mikrokontroler

| Parametr | Wartość |
|---|---|
| Model | AT90S1200 / AT90S1200-12PC |
| Architektura | 8-bit AVR |
| Obudowa używana w projekcie | DIP-20 |
| Sygnatura | `0x1E 0x90 0x01` |
| Flash | 1024 B (512 słów 16-bitowych) |
| EEPROM | 64 B |
| SRAM | Brak |
| Rejestry robocze | 32 × 8 bitów |
| Napięcie zasilania w projekcie | 5 V |
| Wewnętrzny oscylator RC | Nominalnie 1 MHz |

## Wymagania sprzętowe

- Arduino UNO z ATmega328P (16 MHz).
- Mikrokontroler AT90S1200.
- Płytka stykowa i przewody połączeniowe.
- Arduino IDE z obsługą Arduino AVR Boards.
- Dla HVPP: źródło 12 V (np. USB-C PD Trigger), wspólna masa i dodatkowe połączenia magistrali równoległej.

Do przykładowego programu Blink potrzebna jest również dioda LED oraz rezystor szeregowy 330 Ω.

## Szybki start

1. Wybierz programator: ISP do zwykłego zapisu programu, HVPP do konfiguracji fuse bitów lub odzyskiwania dostępu (wersja V2 eksperymentalna).
2. Otwórz odpowiedni plik `.ino` w Arduino IDE. Każdy programator umieść w osobnym katalogu szkicu o nazwie zgodnej z nazwą pliku, bez rozszerzenia `.ino`. Nie kompiluj obu szkiców razem.
3. Wybierz płytkę Arduino UNO i odpowiedni port szeregowy, a następnie wgraj szkic do Arduino.
4. Przy wyłączonym zasilaniu podłącz AT90S1200 według instrukcji wybranego programatora.
5. Otwórz monitor portu szeregowego z prędkością **115200 baud**. W HVPP ustaw zakończenie linii `Newline` lub `Both NL & CR`.
6. Postępuj zgodnie z instrukcją [ISP](README_ISP.md) lub [HVPP](README_MVPP.md). Polecenie `T` sprawdza sygnaturę mikrokontrolera. Oczekiwany wynik to `1E 90 01`.

Jeżeli wewnętrzny oscylator RC jest aktywny i ISP jest włączone, do kolejnych projektów wystarczy prostszy programator ISP. W przeciwnym razie konieczne może być zapewnienie zegara lub odpowiednie skonfigurowanie fuse bitów przez HVPP.

## Własny wsad

Oba szkice przechowują program docelowy w tablicy `firmware[]` umieszczonej w pamięci programu Arduino. Każdy element tablicy jest 16-bitowym słowem kodu maszynowego AVR.

Aby wgrać własny program, zastąp zawartość tej tablicy własnym kodem maszynowym przeznaczonym dla AT90S1200, a następnie ponownie wgraj szkic programatora do Arduino.

- Maksymalny rozmiar wsadu: **512 słów / 1024 bajty**.
- Polecenie `W` w ISP kasuje Flash i EEPROM przed zapisem.
- Polecenie `W` w HVPP wymaga pustej pamięci Flash i nie wykonuje automatycznego kasowania.
- Wbudowane przykłady Blink wykorzystują PD6 (nóżka 11); nie zostały potwierdzone testem fizycznym.

Programatory nie wczytują bezpośrednio plików Intel HEX. Kod maszynowy należy umieścić w tablicy przed kompilacją szkicu.

## Bezpieczeństwo

> [!CAUTION]
> Napięcie 12 V podczas HVPP wolno podawać wyłącznie na RESET AT90S1200, zgodnie ze szczegółową instrukcją. Nigdy nie podłączaj 12 V do VCC, wyprowadzeń Arduino ani interfejsu ISP. Nie pozostawiaj 12 V na RESET po wyłączeniu VCC mikrokontrolera.

Przed zmianą połączeń wyłącz zasilanie. Odłącz pozostałe urządzenia od mikrokontrolera na czas programowania HVPP. Sprawdź polaryzację zasilania i wykonaj kopię danych przed kasowaniem układu. Zmiana fuse bitów może uniemożliwić dalsze programowanie przez ISP, a cofnięcie zabezpieczeń lock wymaga skasowania pamięci.

## Struktura repozytorium

```text
AT90_programmer/
├── Programator_AT90_ISP.ino     # Programator szeregowy ISP
├── Programator_ST90_HVPP.ino     # Programator wysokonapięciowy HVPP V2
├── README.md                   # Dokumentacja główna
├── README_ISP.md               # Instrukcja i schemat ISP
├── README_MVPP.md              # Instrukcja i schemat HVPP
└── LICENSE                     # Licencja MIT
```

## Status projektu

- **ISP:** podstawowa procedura programowania została sprawdzona na rzeczywistym AT90S1200 podczas wcześniejszego projektu emulatora PCF8574.
- **HVPP:** wcześniejsza wersja aktywująca RCEN została sprawdzona na sprzęcie; rozszerzona wersja V2 pozostaje eksperymentalna.
- **Przykładowe wsady Blink:** oczekują na test sprzętowy.

## Dokumentacja techniczna

- [Atmel AT90S1200 – Datasheet (0838H–AVR–03/02)](https://ww1.microchip.com/downloads/en/DeviceDoc/DOC0838.PDF) – w szczególności strony 37–43 dotyczące programowania pamięci.

## Licencja

Projekt udostępniony na licencji [MIT](LICENSE).

Copyright © 2026 Wojciech Giermanek.
