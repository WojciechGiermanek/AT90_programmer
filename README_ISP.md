# AT90S1200 – ISP Programmer

## Wymagania

- Arduino UNO (ATmega328P, 16 MHz)
- AT90S1200-12PC
- Aktywny wewnętrzny oscylator 1 MHz

## Schemat podłączenia ISP

| Arduino UNO | AT90S1200 | Funkcja |
|-------------|-----------|---------|
| D10         | 1         | RESET   |
| D11         | 17        | MOSI    |
| D12         | 18        | MISO    |
| D13         | 19        | SCK     |
| 5V          | 20        | VCC     |
| GND         | 10        | GND     |

## Pinout AT90S1200 (DIP-20)

```text
                    ┌─────∪─────┐
 Arduino D10 ───── 1│ RESET VCC │20 ─── Arduino 5V
                   2│ PD0   PB7 │19 ─── Arduino D13
                   3│ PD1   PB6 │18 ─── Arduino D12
                   4│ XTAL2 PB5 │17 ─── Arduino D11
                   5│ XTAL1 PB4 │16
                   6│ PD2   PB3 │15
                   7│ PD3   PB2 │14
                   8│ PD4   PB1 │13
                   9│ PD5   PB0 │12
 Arduino GND ─────10│ GND   PD6 │11 ─── LED (Blink)
                    └───────────┘
```

## Przykładowy układ – Blink

```text
AT90S1200

PD6 (11) ───[330 Ω]───|>|─── GND
                       LED

VCC (20) ─────────────────── +5V
GND (10) ─────────────────── GND
RESET (1) ──[10 kΩ]───────── +5V
```

Rezystor RESET jest zalecany podczas samodzielnej pracy
mikrokontrolera, bez podłączonego programatora.

## Programowanie

1. Umieść kod maszynowy AVR w tablicy `firmware[]`.
2. Wgraj szkic programatora do Arduino UNO.
3. Podłącz AT90S1200 zgodnie ze schematem ISP.
4. Otwórz monitor portu szeregowego (115200 baud).
5. Wyślij polecenie `T`, aby sprawdzić sygnaturę.
6. Wyślij polecenie `W`, aby zaprogramować mikrokontroler.

## Polecenia

| Polecenie | Działanie                          |
|-----------|------------------------------------|
| T         | Odczyt sygnatury mikrokontrolera   |
| W         | Kasowanie, zapis i weryfikacja     |
| R         | Reset mikrokontrolera              |
| S         | Rozmiar wsadu w bajtach            |

## Parametry mikrokontrolera

| Parametr             | Wartość       |
|----------------------|---------------|
| Model                | AT90S1200     |
| Sygnatura            | 0x1E 0x90 0x01|
| Architektura         | 8-bit AVR     |
| Pamięć Flash         | 1024 B        |
| Pamięć EEPROM        | 64 B          |
| Pamięć SRAM          | Brak          |
| Rejestry robocze     | 32 × 8 bitów  |
| Zasilanie układu     | 5 V           |
| Taktowanie układu    | 1 MHz         |

## Uwagi

- Programator jest dedykowany AT90S1200.
- Wsad jest przechowywany jako 16-bitowy kod maszynowy AVR.
- Programowanie obejmuje automatyczną weryfikację Flash.
- Polecenie W kasuje również zawartość EEPROM.
- Programator nie zmienia fuse bitów.
- Zewnętrzny kwarc nie jest wymagany, jeżeli aktywowano
  wewnętrzny oscylator.
- Nie podłączać napięcia 12 V podczas programowania ISP.
- Przykładowy wsad Blink wymaga weryfikacji na sprzęcie.
