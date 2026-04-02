## UART: Komunikacja szeregowa

UART _(Universal Asynchronous Receiver-Transmitter)_ to interfejs komunikacji szeregowej, w którym dane przesyłane są bit po bicie po jednym przewodzie w każdym kierunku: **TX** _(nadawanie)_ i **RX** _(odbiór)_. Urządzenia nie dzielą wspólnego zegara: synchronizacja odbywa się na podstawie umówionej prędkości transmisji **baudrate** _(liczba bitów na sekundę)_.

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
  1 ──────┐    ┌────┬────┬────┬────┬────┬────┬────┬────┐    ┌──────────
          │    │    │    │    │    │    │    │    │    │    │
          │    │    │    │    │    │    │    │    │    │    │
  0       └────┘    │    │    │    │    │    │    │    └────┘
                    ▲    │◄──────── 8 bitów danych ────────►│    ▲
                    │                                            │
                 bit startu                                   bit stopu
                 (zawsze 0)                                  (zawsze 1)
```

Stan spoczynkowy linii to **1** _(IDLE)_. Transmisja zaczyna się **bitem startu** _(przejście na 0)_, po którym nadawane jest 8 bitów danych _(LSB first)_, zakończone **bitem stopu** _(powrót do 1)_. Najpopularniejsza konfiguracja to **8N1**: 8 bitów danych, brak parzystości, 1 bit stopu.

Czas trwania jednego bitu wynika z baudrate: przy **9600 baud** jeden bit trwa **~104 µs**, cała ramka _(10 bitów)_ trwa **~1.04 ms**.

### Rejestry USART w ATmega328P

ATmega328P posiada jeden moduł **USART0**. Kluczowe rejestry:

| Rejestr    | Funkcja                                                                               |
| ---------- | ------------------------------------------------------------------------------------- |
| `UDR0`     | Bufor danych: zapis = wysyłka, odczyt = odbiór                                        |
| `UCSR0A`   | Flagi: `RXC0` _(bajt odebrany)_, `UDRE0` _(bufor TX pusty)_, `TXC0` _(TX zakończone)_ |
| `UCSR0B`   | Sterowanie: `RXEN0` _(włącz RX)_, `TXEN0` _(włącz TX)_, flagi przerwań                |
| `UCSR0C`   | Format ramki: bity danych, parzystość, bity stopu                                     |
| `UBRR0H:L` | Baudrate: 12-bitowy dzielnik zegara                                                   |

Wzór na wartość rejestru `UBRR0`:

```
UBRR = F_CPU / (16 × BAUD) - 1
```

Dla `F_CPU = 16 MHz` i `BAUD = 9600`: `UBRR = 16000000 / (16 × 9600) - 1 = 103`

### Ćwiczenie 1: Polling

Najprostszy sposób obsługi UART to **polling**: sprawdzanie flag statusu w pętli głównej. Wysyłamy bajt gdy `UDRE0 = 1` _(bufor TX gotowy)_, sprawdzamy odbiór flagą `RXC0 = 1` _(bajt odebrany)_. Poniższy kod nie blokuje pętli głównej: reaguje na bajt tylko gdy jest dostępny.

```c
#include <avr/io.h>

#define BAUD 9600
#define UBRR_VAL ((F_CPU / (16UL * BAUD)) - 1)

int main(void)
{
  // Konfiguracja UART
  UBRR0H = (uint8_t)(UBRR_VAL >> 8); // baudrate MSB
  UBRR0L = (uint8_t)(UBRR_VAL);      // baudrate LSB
  UCSR0B = (1 << RXEN0) | (1 << TXEN0); // włącz nadajnik i odbiornik
  UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); // 8N1: 8 bitów, brak parzystości, 1 stop

  // LED na PB5 jako wskaźnik
  DDRB |= (1 << PB5);

  while(1) {
    // Sprawdź czy przyszedł bajt (nie blokuje!)
    if(UCSR0A & (1 << RXC0)) {
      uint8_t byte = UDR0;

      // Reakcja na specjalne znaki
      if(byte == '1') PORTB |= (1 << PB5);  // LED ON
      else if(byte == '0') PORTB &= ~(1 << PB5); // LED OFF

      // Echo: odesłanie bajtu
      while(!(UCSR0A & (1 << UDRE0))); // czekaj aż bufor TX pusty
      UDR0 = byte;
    }

    // Inne rzeczy...
  }
}
```

> **Uwaga:** Odbiór jest nieblokujący: sprawdzamy flagę `RXC0` i reagujemy tylko gdy bajt czeka. Nadawanie wciąż blokuje na `UDRE0`, ale przy niskich baudrate to mikrosekundy. W następnym ćwiczeniu przeniesiemy odbiór do przerwania z buforem kołowym.

### Zadania

- 1️⃣ Uruchom powyższy kod i przetestuj w terminalu szeregowym _(np. PuTTY, minicom, screen)_. Wyślij `'1'` i `'0'`: LED powinien reagować, a znaki wracać jako echo.
- 2️⃣ Napisz funkcję `void uart_send(uint8_t byte)` która czeka na `UDRE0` i wpisuje bajt do `UDR0`. Wynieś logikę wysyłki z main loop do tej funkcji.
- 3️⃣ Napisz funkcję `void uart_print(const char *str)` która wysyła cały string znak po znaku używając `uart_send`.
- 4️⃣ Dodaj blokującą wersję odbioru: `uint8_t uart_recv(void)` która czeka na `RXC0` i zwraca bajt. Porównaj zachowanie programu z wersją nieblokującą.
- 5️⃣ Zmodyfikuj program tak, żeby buforował odebrane bajty do momentu `'\n'`, a potem odesłał całą linię. Potrzebujesz tablicy `char buf[64]` i indeksu.
- 6️⃣ Stwórz `void uart_init(uint32_t baud, uint8_t parity, uint8_t stop_bits)` z konfigurowalnymi parametrami. Przetestuj z terminalem w trybie **8E1** _(8 bitów, even parity, 1 stop)_.
- 7️⃣ Zmierz oscyloskopem _(lub analizatorem logicznym)_ czas trwania bitu przy 9600 baud. Porównaj z wartością teoretyczną **104.17 µs**. Zbadaj błąd baudrate dla prędkości: 9600, 19200, 57600, 115200.