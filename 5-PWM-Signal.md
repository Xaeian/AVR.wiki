## PWM Signal

```c
#include <avr/io.h>
#include <util/delay.h>

typedef enum {
  PWM1_PS_1 = 1,
  PWM1_PS_8 = 2,
  PWM1_PS_64 = 3,
  PWM1_PS_256 = 4,
  PWM1_PS_1024 = 5
} PWM1_PS_t;

typedef enum {
  PWM_Mode_PhaseFreqCorrect = 0,
  PWM_Mode_PhaseCorrect = 1,
  PWM_Mode_Fast = 2
} PWM_Mode_e;

#define PWM1_ENABLE_A 1
#define PWM1_ENABLE_B 0
#define PWM1_NEGATION_A 0
#define PWM1_NEGATION_B 0

uint16_t PWM1Autoreload;

void PWM1_Init(PWM_Mode_e mode, PWM1_PS_t prescaler, uint16_t autoreload)
{
  PWM1Autoreload = autoreload;
  ICR1 = autoreload;
  DDRB |= (PWM1_ENABLE_B << 2) |(PWM1_ENABLE_A << 1);
  TCCR1A =
    (PWM1_ENABLE_A << 7) |
    ((PWM1_ENABLE_A & PWM1_NEGATION_A) << 6) |
    (PWM1_ENABLE_B << 5) |
    ((PWM1_ENABLE_B & PWM1_NEGATION_B) << 4);
  if(PWM1_ENABLE_A) {
    if(PWM1_NEGATION_A) OCR1A = autoreload;
    else OCR1A = 0;
  }
  if(PWM1_ENABLE_B) {
    if(PWM1_NEGATION_B) OCR1B = autoreload;
    else OCR1B = 0;
  }
  switch(mode) {
    case PWM_Mode_PhaseFreqCorrect: TCCR1B = (1 << WGM13); break;
    case PWM_Mode_PhaseCorrect: TCCR1B = (1 << WGM13); TCCR1A |= (1 << WGM11); break;
    case PWM_Mode_Fast: TCCR1B = (1 << WGM13) | (1 << WGM12); TCCR1A |= (1 << WGM11); break;
  }
  switch(prescaler) {
    case PWM1_PS_1: TCCR1B |= 1; break;
    case PWM1_PS_8: TCCR1B |= 2; break;
    case PWM1_PS_64: TCCR1B |= 3; break;
    case PWM1_PS_256: TCCR1B |= 4; break;
    case PWM1_PS_1024: TCCR1B |= 5; break;
  }
}

void PWM1_SetValue_A(float percent)
{
  OCR1A = (uint16_t)(percent * PWM1Autoreload / 100);
}

void PWM1_SetValue_B(float percent)
{
  OCR1A = (uint16_t)(percent * PWM1Autoreload / 100);
}

int main(void)
{
  PWM1_Init(PWM_Mode_Fast, PWM1_PS_8, 1023);
  // TODO...
}
```
