**SPI Serial**

Poniższy fragment kodu pozwala na włączenie magistrali SPI i inicjalizację komunikacji. Komunikacja będzie odbywać się w przerwaniu, więc nie będzie wymagać cyklicznej obsługi z poziomu programu głównego _(funkcji `main`)_.

Zmienne `LEDS`, `BTNS`, `SEG7[]` są niestandardowymi rejestrami, które przechowują stany urządzeń peryferyjnych. Program będzie cyklicznie:

- Ustawiać diody LED zgodnie z wartością `LEDS`,
- Aktualizować wyświetlacz 7-segmentowy na podstawie wartości w `SEG7[]`,
- Odczytywać stan przycisków i zapisywać go w rejestrze `BTNS`.

Aby rozpocząć komunikację, wystarczy wywołać funkcję `SPI_Init` w funkcji `main` podczas inicjalizacji.

```c
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdint.h>
#include <stdbool.h>

// Custom "registers"
volatile uint8_t LEDS; // LED diodes state register
volatile uint8_t BTNS; // Buttons state register
volatile uint8_t SEG7[4]; // 7-segment display state registers

#define	SPI_CS (1 << PB2)
#define SPI_MOSI (1 << PB3)
#define SPI_MISO (1 << PB4)
#define	SPI_SCK (1 << PB5)

void SPI_Init()
{
  PORTB |= SPI_CS; // chip select disable
  DDRB |= SPI_SCK | SPI_MOSI | SPI_CS; // Sets SCK, MOSI, CS as outputs
  DDRB &= ~SPI_MISO; // Sets MISO as input
  SPCR |= (1 << MSTR); // Sets the device as SPI master.
  SPCR |= (1 << SPR1) | (1 << SPR0); // Sets a slower SPI clock speed (divides system clock by 128).
  SPCR |= (1 << SPIE); // Enables SPI interrupt.
  SPCR |= (1 << SPE); // Enables the SPI module.
  sei(); // Enable global interrupts
  PORTB &= ~SPI_CS; // chip select to enable communication
  SPDR = LEDS; // Loads 'LEDS' into the SPI Data Register to start transmission over SPI.
}

static uint8_t spi_state;

ISR(SPI_STC_vect)
{
  switch(spi_state)
  {
    case 0: BTNS = SPDR;
    case 1: case 2: case 3: SPDR = SEG7[spi_state]; break;
    case 4: PORTB |= SPI_CS; SPDR = LEDS; break;
    case 5: PORTB &= ~SPI_CS; SPDR = LEDS; break;
  }
  spi_state++;
  if(spi_state > 5) { spi_state = 0; }
}

int main(void)
{
  SPI_Init();
  // TODO...
}
```

### Zadania

- 1️⃣ Spraw, aby diody w migały na przemian w układzie ☀️⚫️☀️⚫️☀️⚫️☀️⚫️, a następnie ⚫️☀️⚫️☀️⚫️☀️⚫️☀️.
- 2️⃣ Ustaw na wyświetlaczu wartości `1`, `2`, `3`, `4`.
- 3️⃣ Dodaj funkcję `void SEG7_Sign(char sign, uint8_t pos, bool dot)`, która pozwoli wyświetlić określoną wartość `sign` na wyświetlaczu w pozycji `pos`. Gdy `dot == true` zapal kropkę. Wyświetl `1`, `2`, `3`, `4` za pomocą własnej funkcji.
- 4️⃣ Zaprogramuj licznik sylwestrowy, który odlicza ostatnie **10s** do nowego roku, wyświetlając kolejno: `9999`, `8888`, ..., `1111`, `0000`.
- 5️⃣ Zmodyfikuj funkcję, aby dawało możliwość wyświetlania liczb **hex**adecymalmych oraz akceptowała wartość `sign` jako kod **ASCII**. Wyświetl `F`, `A`, `4`, `b`.
- 6️⃣ Dodaj funkcję `SEG7_Dec(int16_t value)`, która potraktuje wszystkie wyświetlacze jako całość, umożliwiając wyświetlenie 4-cyfrowej liczby `value`.
- 7️⃣ Napisz program, który odlicza milisekundy od **0** do **9999**. Zweryfikuj błędy z poprzedniego zadania.
- 8️⃣ Dodaj możliwość obsługi liczb ujemnych do funkcji `SEG7_Dec`. Rozpocznij odliczanie od **-999**.
- 9️⃣ Wyświetl wartość `Erro` na wyświetlaczu w przypadku liczby poza zakresem możliwym do wyświetlenia.
- 🔟 Przenieś implementację wyświetlacza do osobnego pliku `.c` i utwórz plik nagłówkowy `.h`, tworząc z nich bibliotekę.
