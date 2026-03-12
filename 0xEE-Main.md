**UART**




```c
#include <avr/io.h>
#include <avr/interrupt.h>
#include "uart.h"
 
static UART_t uart = {
  .baud = 115200,
  .parity = UART_Parity_None,
  .stop_bits = UART_StopBits_1,
};
 
int main(void)
{
  UART_Init(&uart);
  sei();
 
  uint8_t buf[32];
  while(1) {
    uint8_t len = UART_Read(&uart, buf, sizeof(buf));
    if(len) UART_Send(&uart, buf, len);
  }
}
 
 
```