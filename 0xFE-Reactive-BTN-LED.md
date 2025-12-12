```c
#include <avr/io.h>
#include <util/delay.h>
#include <stdbool.h>

int main(void)
{
  DDRD |= (1 << PD5);
  DDRB &= ~(1 << PB2);
  PORTB |= (1 << PB2);
  int16_t led_i = 0;
  bool led_en = false;
  int16_t btn_i = 50;
  while(1)
  {
    // Button
    if(!(PINB & (1 << PB2))) {
      btn_i--;
      if(!btn_i) {
        led_en = !led_en;
        // led_en ^= 1; worse!
        btn_i = 5000;
        PORTD &= ~(1 << PD5);
      }
    }
    else {
      btn_i = 50;
    }
    // Diode LED
    if(led_en) {
      led_i++;
      if(led_i >= 100) {
        PORTD ^= (1 << PD5);
        led_i = 0;
      }
    }
    _delay_ms(1);
  }
}
```