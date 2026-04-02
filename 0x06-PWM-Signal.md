## UART — Komunikacja szeregowa

UART _(Universal Asynchronous Receiver-Transmitter)_ to interfejs komunikacji szeregowej, w którym dane przesyłane są bit po bicie po jednym przewodzie w każdym kierunku: **TX** _(nadawanie)_ i **RX** _(odbiór)_. Urządzenia nie dzielą wspólnego zegara — synchronizacja odbywa się na podstawie umówionej prędkości transmisji **baudrate** _(liczba bitów na sekundę)_.

```
     Urządzenie A                    Urządzenie B
    ┌────────────┐                  ┌────────────┐
    │         TX ├──────────────────┤ RX         │
    │            │                  │            │
    │         RX ├──────────────────┤ TX         │
    │            │                  │            │
    │        GND ├──────────────────┤ GND        │
    └────────────┘                  └────────────┘
```

Pojedyncza ramka UART wygląda następująco:

```
       IDLE    START   D0   D1   D2   D3   D4   D5   D6   D7   STOP   IDLE
         ──────┐    ┌────┬────┬────┬────┬────┬────┬────┬────┐    ┌──────────
  1            │    │    │    │    │    │    │    │    │    │    │
               │    │    │    │    │    │    │    │    │    │    │
  0            └────┘    │    │    │    │    │    │    │    └────┘
                    ▲    │◄──────── 8 bitów danych ────────►│    ▲
                    │                                            │
                 bit startu                                   bit stopu
               (zawsze 0)                                   (zawsze 1)
```

Stan spoczynkowy linii to **1** _(IDLE)_. Transmisja zaczyna się **bitem startu** _(przejście na 0)_, po którym nadawane jest 8 bitów danych _(LSB first)_, zakończone **bitem stopu** _(powrót do 1)_. Najpopularniejsza konfiguracja to **8N1**: 8 bitów danych, brak parzystości, 1 bit stopu.

Czas trwania jednego bitu wynika z baudrate: przy **9600 baud** jeden bit trwa **~104 µs**, cała ramka _(10 bitów)_ trwa **~1.04 ms**.

### Rejestry USART w ATmega328P

ATmega328P posiada jeden moduł **USART0**. Kluczowe rejestry:

| Rejestr | Funkcja |
|---|---|
| `UDR0` | Bufor danych — zapis = wysyłka, odczyt = odbiór |
| `UCSR0A` | Flagi: `RXC0` _(bajt odebrany)_, `UDRE0` _(bufor TX pusty)_, `TXC0` _(TX zakończone)_ |
| `UCSR0B` | Sterowanie: `RXEN0` _(włącz RX)_, `TXEN0` _(włącz TX)_, flagi przerwań |
| `UCSR0C` | Format ramki: bity danych, parzystość, bity stopu |
| `UBRR0H:L` | Baudrate — 12-bitowy dzielnik zegara |

Wzór na wartość rejestru `UBRR0`:

```
UBRR = F_CPU / (16 × BAUD) - 1
```

Dla `F_CPU = 16 MHz` i `BAUD = 9600`: `UBRR = 16000000 / (16 × 9600) - 1 = 103`

### Ćwiczenie 1 — Polling

Najprostszy sposób obsługi UART to **polling** — aktywne czekanie na flagi statusu. Wysyłamy bajt gdy `UDRE0 = 1` _(bufor TX gotowy)_, odbieramy gdy `RXC0 = 1` _(bajt odebrany)_.

#### `uart.h`

```c
#ifndef UART_H_
#define UART_H_

#include <stdint.h>

#define BAUD 9600

void uart_init(void);
void uart_send(uint8_t byte);
void uart_print(const char *str);
uint8_t uart_recv(void);

#endif
```

#### `uart.c`

```c
#include "uart.h"
#include <avr/io.h>

#define UBRR_VAL ((F_CPU / (16UL * BAUD)) - 1)

void uart_init(void)
{
  UBRR0H = (uint8_t)(UBRR_VAL >> 8);
  UBRR0L = (uint8_t)(UBRR_VAL);
  UCSR0B = (1 << RXEN0) | (1 << TXEN0);
  UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); // 8N1
}

void uart_send(uint8_t byte)
{
  while(!(UCSR0A & (1 << UDRE0))); // czekaj aż bufor TX pusty
  UDR0 = byte;
}

void uart_print(const char *str)
{
  while(*str) uart_send(*str++);
}

uint8_t uart_recv(void)
{
  while(!(UCSR0A & (1 << RXC0))); // czekaj aż bajt odebrany
  return UDR0;
}
```

#### `main.c`

```c
#include <avr/io.h>
#include "uart.h"

int main(void)
{
  uart_init();
  uart_print("Hello UART\r\n");

  while(1) {
    uint8_t byte = uart_recv();
    uart_send(byte);
  }
}
```

> **Uwaga:** `uart_recv()` blokuje program do momentu odebrania bajtu. Jeśli nikt nic nie wyśle — program stoi. To główna wada pollingu, którą rozwiążemy w następnym ćwiczeniu przerwaniami.

### Zadania

- 1️⃣ Uruchom powyższy kod i przetestuj echo w terminalu szeregowym _(np. PuTTY, minicom, screen)_. Sprawdź, czy wysłane znaki wracają poprawnie.
- 2️⃣ Napisz program, który po odebraniu `'1'` zaświeca LED na `PB5`, po `'0'` gasi, a po innych znakach odsyła `"?\r\n"`.
- 3️⃣ Napisz funkcję `uart_recv_timeout` zwracającą `int16_t`: odebrany bajt _(0–255)_ lub `-1` po upływie czasu. Użyj `_delay_ms(1)` w pętli z licznikiem prób.
- 4️⃣ Zmodyfikuj program tak, żeby buforował odebrane bajty do momentu `'\n'`, a potem odesłał całą linię. Potrzebujesz tablicy `char buf[64]` i indeksu.
- 5️⃣ Stwórz `uart_init_full(uint32_t baud, uint8_t parity, uint8_t stop_bits)` z konfigurowalnymi parametrami zamiast stałych `#define`. Przetestuj z terminalem w trybie **8E1** _(8 bitów, even parity, 1 stop)_.
- 6️⃣ Zmierz oscyloskopem _(lub analizatorem logicznym)_ czas trwania bitu przy 9600 baud. Porównaj z wartością teoretyczną **104.17 µs**. Zbadaj błąd baudrate dla prędkości: 9600, 19200, 57600, 115200.