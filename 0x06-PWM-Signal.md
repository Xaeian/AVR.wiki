**PWM Signal**

PWM _(Pulse Width Modulation)_ to technika generowania sygnału prostokątnego o stałej częstotliwości, ale zmiennym czasie trwania stanu wysokiego. Stosunek czasu stanu wysokiego do całego okresu nazywamy wypełnieniem **duty cycle**. PWM pozwala sterować średnią wartością napięcia w czasie. Dla odbiorników z inercją _(silnik, żarówka)_ lub gdy częstotliwość przekracza percepcję oka _(dioda LED)_, efekt jest podobny do płynnej regulacji napięcia.

```
5V ──┌─────┐           ┌─────┐           ┌─────┐
     │     │           │     │           │     │
     │     │           │     │           │     │
0V ──┘     └───────────┘     └───────────┘     └──────
     ▲     ▲           ▲
     │     │           │
T_ON │◄───►│◄─ T_OFF ─►│
     │   OCR1x         │
     │◄──── OKRES ────►│ T_PWM
                      ARR
```

Poniższy kod inicjalizuje **Timer 1** w trybie PWM Phase Correct z `ICR1` jako rejestr **autoreload** _(ARR)_. Sygnał generowany jest na kanale **A** _(pin **PB1**)_ i skokowo zmienia wypełnienie między 10% a 50%.

```c
#include <avr/io.h>
#include <util/delay.h>

// Timer 1 PWM: Phase Correct, ICR1 jako ARR
// F_PWM = F_CPU / (2 × PS × ARR) = 16MHz / (2 × 64 × 2500) = 50Hz
// T_PWM = 1 / F_PWM
int main(void)
{
  // Wyjścia PWM
  DDRB |= (1 << PB1) | (1 << PB2);  // OC1A = PB1, OC1B = PB2
  // ARR = 2500 → 50Hz (100Hz dla fast PWM)
  ICR1 = 2500;
  // Tryb 8: Phase Correct PWM, ARR = ICR1
  // WGM13:10 = 1000
  TCCR1A = (1 << COM1A1) | (1 << COM1B1); // OC1A, OC1B non-inverting
  TCCR1B = (1 << WGM13);  // Phase Correct, ICR1 jako ARR
  // Preskaler 64 → start timera
  TCCR1B |= (1 << CS11) | (1 << CS10);
  // Wypełnienie: OCR1A / ICR1 × 100%
  // OCR1A = 1250 → 50%
  // OCR1A = 250 → 10%
  while(1) {
    OCR1A = 250; // 10%
    _delay_ms(1000);
    OCR1A = 1250;// 50%
    _delay_ms(1000);
  }
}
```

**Zadania**

- 1️⃣ Przetestuj kod na różnych układach wykonawczych: dioda LED, buzzer, silnik DC, serwomechanizm.
- 2️⃣ Połącz **ADC** z PWM. Przekieruj wynik pomiaru na rejestr `OCR1x` z odpowiednim skalowaniem. Manipulacja potencjometrem powinna bezpośrednio wpływać na zachowanie układu wykonawczego.
- 3️⃣ Podłącz PWM do diody LED i zrealizuj efekt płynnie pulsującego światła _(breathing effect)_.
- 4️⃣ Stwórz funkcję `PWM_Init` do inicjalizacji oraz `PWM_SetDuty`, która ustawi wypełnienie w procentach **%** `float` na wybranym kanale _(**A** lub **B**)_.
- 5️⃣ Użyj skalibrowanego odczytu z potencjometru/joysticka _(wychylenie w procentach: **0%** środek, **-100%** lewo, **+100%** prawo)_ do sterowania dwoma kanałami PWM. W zakresie **±5%** obowiązuje martwa strefa _(oba kanały PWM wyłączone)_. Poza martwą strefą przepisz wartość wychylenia na właściwy kanał zależnie od znaku: ujemne `-` → kanał **A**, dodatnie `+` → kanał **B**. Dodaj opcje konfiguracji `#define INVERT_CHANNELS` do odwracania mapowania kanałów oraz `#define DEADZONE_PERCENT` do zmiany szerokości strefy martwej.
- 6️⃣ Stwórz funkcję `PWM_SetFreq`, która ustawi częstotliwość **Hz** `float` sygnału przez modyfikację rejestru `ICR1`. Podczas zmiany **autoreload**:
  - Licznik `TCNT1` może znaleźć się poza nową wartością **autoreload** - wyzeruj go: `TCNT1 = 0;`
  - Rejestry porównania nie mogą być większe niż **autoreload**: `if(OCR1x > ICR1) OCR1x = ICR1;`
- 7️⃣ Zmodyfikuj `PWM_SetFreq`, aby po zmianie częstotliwości zachować dotychczasową wartość wypełnienia _(nie wartość `OCR1x`, lecz procent **%**)_.
- 8️⃣ Przenieś implementację PWM do osobnych plików `pwm.c` i `pwm.h`, tworząc bibliotekę.
- 9️⃣ Stwórz program, który zagra gamę poprzez zmianę częstotliwości za pomocą `PWM_SetFreq`.
