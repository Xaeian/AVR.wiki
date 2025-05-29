## ADC Converter

```c
#include <avr/io.h>
#include <util/delay.h>
#include <stdbool.h>

typedef enum {
  ADC_Ref_AREF = 0,
  ADC_Ref_AVCC = 1, // with external capacitor
  ADC_Ref_1V1 = 3   // with external capacitor
} ADC_Ref_t;

void ADC_Init(ADC_Ref_t ref, bool free_run)
{
  // Ustawienie możliwie wysokiej częstotliwości pracy dla przetwornika ADC
  if (F_CPU / 2 < 200000) ADCSRA = (1 << ADPS0); // Preskaler 2
  else if (F_CPU / 4 < 200000) ADCSRA = (1 << ADPS1); // Preskaler 4
  else if (F_CPU / 8 < 200000) ADCSRA = (1 << ADPS1) | (1 << ADPS0); // Preskaler 8
  else if (F_CPU / 16 < 200000) ADCSRA = (1 << ADPS2); // Preskaler 16
  else if (F_CPU / 32 < 200000) ADCSRA = (1 << ADPS2) | (1 << ADPS0); // Preskaler 32
  else if (F_CPU / 64 < 200000) ADCSRA = (1 << ADPS2) | (1 << ADPS1); // Preskaler 64
  else ADCSRA = (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0); // Preskaler 128
  // Ustawienie napięcia odniesienia (referencyjnego)
  // Wyczyszczenie rejestrów MUX
  ADMUX = (ref << 6);
  // Włącznie przetwornika ADC oraz opcji dla pomiaru ciągłego
  ADCSRA |= (free_run << ADATE) | (free_run << ADSC) | (free_run << ADIE) | (1 << ADEN);
}

typedef enum {
  ADC_CH0_PC0 = 0,
  ADC_CH1_PC1 = 1,
  ADC_CH2_PC2 = 2,
  ADC_CH3_PC3 = 3,
  ADC_CH4_PC4 = 4,
  ADC_CH5_PC5 = 5,
  ADC_CH6_PC6 = 6,
  ADC_CH7_PC7 = 7,
} ADC_CHx_t;

static void ADC_Mux(ADC_CHx_t channel)
{
  ADMUX = (ADMUX & 0xE0) | channel;
}

uint16_t ADC_Run(ADC_CHx_t channel)
{
  ADC_Mux(channel); // Ustawienie kanału
  ADCSRA |= (1 << ADSC); // Rozpoczęcie konwersji
  while(ADCSRA & (1 << ADSC)); // Oczekiwanie na zakończenie konwersji
  return ADC;
}

uint32_t ADC_RunOversample(ADC_CHx_t channel, uint16_t count)
{
  // TODO: ...
}

int main(void)
{
  ADC_Init(ADC_Ref_AVCC, false);
  // TODO...
}
```