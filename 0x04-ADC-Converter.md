**ADC Converter**

Przetwornik analogowo-cyfrowy **ADC** zamienia napięcie podane na wybraną nóżkę mikrokontrolera w wartość liczbową zapisaną w rejestrze. Mikrokontroler ATmega posiada **10-bit**owy ADC, co daje zakres wartości od `0` do `1023`. Zakres pomiarowy odpowiada napięciu referencyjnemu.

```
                  ADMUX[3:0]
                      │
PC0 ─────┐            ▼
PC1 ─────┤        ┌───────┐
PC2 ─────┤  MUX   │  ADC  │      ┌─────────┐
PC3 ─────┼───────►│       │─────►│ 0..1023 │
PC4 ─────┤        │ 10bit │      └─────────┘
PC5 ─────┘        └───────┘           │
                      ▲               ▼
                      │            rejestr 
                   AVCC(5V)          ADC
```

Poniższy fragment kodu inicjalizuje przetwornik i wykonuje pomiar w pętli głównej.

```c
#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>

int main(void)
{
  // Inicjalizacja ADC (dla F_CPU = 16MHz)
  // Napięcie referencyjne: AVCC (zwykle 5V)
  ADMUX = (1 << REFS0);
  // Preskaler 128: 16MHz / 128 = 125kHz (zalecane 50-200kHz)
  // Włączenie ADC
  ADCSRA = (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0) | (1 << ADEN);
  while(1) {
    // Wybór kanału (bity MUX3:0), zachowanie REFS
    ADMUX = (ADMUX & 0xF0) | 4; // Odczyt z PC4
    // Start konwersji
    ADCSRA |= (1 << ADSC);
    // Czekaj na zakończenie
    while(ADCSRA & (1 << ADSC));
    uint16_t raw_value = ADC; // 0-1023 (10-bit)
    // TODO: użyj wartości
  }
}
```

**Zadania**

- 1️⃣ Wyświetl zmierzoną wartość `raw_value` za pomocą dowolnego interfejsu: UART, wyświetlacz 7-segmentowy lub linia diod LED. Przetestuj różne źródła sygnału: potencjometr, fototranzystor, mikrofon.
- 2️⃣ Przelicz wartość `raw_value` na napięcie w woltach i wyświetl wynik.
- 3️⃣ Stwórz funkcję `void ADC_Init(void)` do inicjalizacji przetwornika oraz `uint16_t ADC_SingleMeasure(uint8_t channel)` do pomiaru na wybranym kanale.
- 4️⃣ Wykorzystując `ADC_SingleMeasure`, stwórz funkcję `uint16_t ADC_Measure(uint8_t channel, uint8_t oversampling)`, która wykona `oversampling` pomiarów i zwróci wynik.  **Oversampling** polega na wielokrotnym pomiarze tej samej wartości. Szum ADC jest losowy, przy wielu próbkach błędy dodatnie i ujemne znoszą się, dając stabilniejszy odczyt. **4×** więcej próbek to **+1** bit efektywnej rozdzielczości _(np. 16 próbek → 12-bit z 10-bit ADC)_._
- 5️⃣ Wykonaj pomiar z dużym oversamplingiem i ponownie przelicz wartość na napięcie w woltach.
- 6️⃣ Zastąp parametr `uint8_t channel` odpowiednim typem `enum`, definiującym dostępne kanały ADC _(np. `ADC_CH0`, `ADC_CH1`, ...)_.
- 7️⃣ Przenieś implementację przetwornika analogowo-cyfrowy do osobnych plików `adc.c` i `adc.h`, tworząc bibliotekę.
- 8️⃣ Wykalibruj _(wyskaluj/przelicz)_ pomiar z potencjometru _(najlepiej z joysticka)_ tak, żeby pokazywał wychylenie w procentach: **0%** w środku, **-100%** w lewo, **100%** w prawo.


<!-- ```
V_IN ────────────┐
                     │    Komparator
                     ▼        │
                   ┌─────┐    │   V_IN > V_DAC ?
    V_REF ────────►│ DAC ├────┼──────┐
                   └──▲──┘    │      │ TAK: bit=1
                      │       ▼      │ NIE: bit=0
                      │    ┌─────┐   │
                      └────┤ SAR │◄──┘
                           └──┬──┘
                              ▼
                        b9 b8 b7 b6 b5 b4 b3 b2 b1 b0


    Przykład: V_IN = 3.2V, V_REF = 5V

    Krok   Test      V_DAC    V_IN>V_DAC?   Bit    Wynik
    ─────────────────────────────────────────────────────
     1     b9=1      2.500V      TAK        1      1_________
     2     b8=1      3.750V      NIE        0      10________
     3     b7=1      3.125V      TAK        1      101_______
     4     b6=1      3.437V      NIE        0      1010______
     5     b5=1      3.281V      NIE        0      10100_____
     6     b4=1      3.203V      NIE        0      101000____
     7     b3=1      3.164V      TAK        1      1010001___
     8     b2=1      3.183V      TAK        1      10100011__
     9     b1=1      3.193V      TAK        1      101000111_
    10     b0=1      3.198V      TAK        1      1010001111
    ─────────────────────────────────────────────────────
                                           = 655 → ~3.20V
```

```
V
  5.0V ┤
       │
  3.75 ┤· · · · · · · · ·┬──────  b8=1? NIE→0
       │                 │
  3.2V ┤─ ─ ─ ─ ─ ─ ─ ─ ─│─ ─ ─ ─ ─ ─ ─ V_IN
       │                 │    ┌──────
 3.125 ┤· · · · · · · · ·│· · ┴· · · ·  b7=1? TAK→1
       │        ┌────────┘
  2.5V ┤· · · · ┴ · · · · · · · · · · ·  b9=1? TAK→1
       │        │
     0 ┼────────┴─────────────────────►
       0   1    2    3    4    5   krok
``` -->