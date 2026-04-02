**UART Serial Communication**

UART _(Universal Asynchronous Receiver-Transmitter)_ to interfejs komunikacji szeregowej, w którym dane przesyłane są bit po bicie po jednym przewodzie w każdym kierunku: **TX** _(nadawanie)_ i **RX** _(odbiór)_. Komunikacja jest **full-duplex**: obie strony mogą nadawać i odbierać jednocześnie.

![dev](img/uart-dev.png)

Stan spoczynkowy linii to **1** _(IDLE)_. Transmisja zaczyna się bitem **startu** _(przejście na 0)_, po którym nadawane jest 5-9 bitów danych _(LSB first)_, opcjonalny bit kontroli parzystości i 1-2 bity **stopu** _(powrót do 1)_. Najpopularniejsza konfiguracja to **8N1**: 8 bitów danych i brak parzystości i 1 bit stopu.

![frame](img/uart-frame.png)

Urządzenia nie dzielą wspólnego zegara: synchronizacja opiera się na umówionej prędkości transmisji **baudrate**/**baud**/**bps** _(liczba bitów na sekundę)_. Czas trwania jednego bitu wynosi $T_{bit} = 1 / baud$. Popularne prędkości to: 9600bps i 19200bps i 38400bps i 57600bps i 115200bps. Dla **9600bps** jeden bit trwa ~104µs, a cała ramka 8N1 _(10 bitów)_ ~1.04ms.
Odbiornik po wykryciu bitu startu próbkuje linię w środku każdego kolejnego bitu. Jeśli zegary nadajnika i odbiornika różnią się częstotliwością: momenty próbkowania przesuwają się względem środków bitów. Przy zbyt dużej różnicy próbkowanie wypada w okolicach granicy bitów i odczytane dane są błędne.

![sync](img/uart-sync.png)

**ATmega328P** posiada jeden moduł **UART**. Prędkość transmisji konfiguruje się przez wpisanie wartości dzielnika do rejestru `UBRR0H:L`:

$$UBRR = \frac{F_{CPU}}{16 \cdot BAUD} - 1$$

Przy niefortunnym doborze kwarcu wynik dzielenia nie jest liczbą całkowitą i zaokrąglenie wprowadza błąd częstotliwości. Arduino UNO wykorzystuje kwarc **16MHz**, który nie dzieli się idealnie przez popularne baudrate _(np. dla 9600bps błąd wynosi ~0.2%)_. Dlatego należy ograniczać długość ramek: im więcej bitów w ramce, tym bardziej akumuluje się przesunięcie próbkowania.
W profesjonalnych zastosowaniach stosuje się rezonatory dobrane pod UART takich jak 11.0592MHz, 14.7456MHz i **18.432MHz**, dla których dzielnik wychodzi dokładnie.

Najprostszy sposób obsługi UART to **polling**: sprawdzanie flag statusu w pętli głównej.
Gdy flaga `RXC0` jest ustawiona: w rejestrze `UDR0` czeka odebrany bajt. Odczyt `UDR0` automatycznie czyści flagę.
Przed wysłaniem bajtu należy sprawdzić flagę `UDRE0` _(bufor nadajnika pusty)_. Wysłanie polega na wpisaniu wartości do `UDR0`.

Przykład konfiguracji UART w najprostszym wydaniu. Program czeka na odebrany bajt i odsyła go z powrotem _(echo)_. Jeśli odebrano `'1'` to zapala diodę, a jeśli `'0'` to ją gasi.
Echo sprawia, że **PuTTY** _(albo inny terminal)_ wyświetla wpisywane znaki na bieżąco: pisanie przypomina pracę w konsoli SSH lub edytorze tekstowym.

```c
#include <avr/io.h>

#define UART_BAUD 9600
#define UART_UBRR ((F_CPU / (16UL * UART_BAUD)) - 1)

int main(void)
{
  // Konfiguracja UART
  UBRR0H = (uint8_t)(UART_UBRR >> 8); // Baudrate MSB
  UBRR0L = (uint8_t)(UART_UBRR); // Baudrate LSB
  UCSR0B = (1 << RXEN0) | (1 << TXEN0); // Włącz nadajnik (TX) i odbiornik (RX)
  UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); // Konfiguracja 8N1: 8 bitów, brak parzystości, 1 stop
  // LED na PB3 jako wskaźnik
  DDRD |= (1 << PB3);
  while(1) {
    // Czekaj na odebrany bajt (blokuje)
    while(!(UCSR0A & (1 << RXC0)));
    uint8_t byte = UDR0;
    // Reakcja na specjalne znaki: '1' i '0' w ASCII
    if(byte == '1') PORTD |= (1 << PB3); // Włącz diodę LED
    else if(byte == '0') PORTD &= ~(1 << PB3); // Wyłącz diodę LED
    // Echo: odesłanie bajtu
    while(!(UCSR0A & (1 << UDRE0))); // Czekaj aż bufor TX będzie pusty (gotowy)
    UDR0 = byte; // Wyślij!
  }
}
```

**Zadania**

- 0️⃣ Uruchom powyższy kod i przetestuj w terminalu **PuTTY**. Wyślij `'1'` i `'0'`: dioda LED powinna reagować, a znaki wracać jako echo.
- 1️⃣ Dodaj obsługę znaku `'^'`, który **przełącza** _(toggle)_ stan diody na przeciwny.
- 2️⃣ Zamień echo na **szyfr Cezara**: odsyłany znak przesunięty o wartość zdefiniowaną w `#define`.
- 3️⃣ Dodaj drugą diodę, która miga w sposób ciągły. Wymusi to przebudowę programu na podejście **reaktywne** _(bez blokującego oczekiwania na `RXC0`)_.
- 4️⃣ Napisz program, który w pętli wysyła wszystkie widoczne znaki ASCII z małym opóźnieniem. Po dojściu do końca zakresu: wyślij `'\n'` i odczekaj dłuższą chwilę.
- 5️⃣ Stwórz `void uart_init(uint32_t baud, uint8_t parity, uint8_t stop_bits)` z konfigurowalnymi parametrami. Przetestuj z prędkością **115200bps** i konfiguracją **8E2**.
- 6️⃣ Napisz funkcję `void uart_byte(uint8_t byte)`, która czeka na gotowość bufora TX i wysyła bajt. Wynieś logikę wysyłania z pętli głównej do tej funkcji.
- 7️⃣ Napisz funkcję `void uart_string(const char *str)`, która wysyła cały string znak po znaku za pomocą `uart_byte`.
- 8️⃣ Zmodyfikuj `uart_string` tak, żeby tylko ustawiała wskaźnik na dane do wysłania. Stwórz `void uart_loop(void)`, która wysyła co najwyżej jeden bajt na wywołanie _(jeśli bufor TX gotowy)_. Program nie blokuje się na wysyłaniu.
- 9️⃣ Buforuj odebrane bajty w `char buf[]` do momentu `'\n'`, a następnie odeślij całą linię przez `uart_string`. Zabezpiecz przed przepełnieniem bufora.
- 🔟 Przenieś implementację UART do osobnych plików `uart.c` i `uart.h`, tworząc bibliotekę.