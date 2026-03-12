// uart.c

#include "uart.h"
#include <avr/io.h>
#include <avr/interrupt.h>

#define RX_MASK (UART_RX_BUFFER_SIZE - 1)

static UART_t *self;

//------------------------------------------------------------------------------------ Internal

static inline void wait_tx(UART_t *uart)
{
  while(uart->_tx_busy);
}

static inline void send_blocking(uint8_t byte)
{
  while(!(UCSR0A & (1 << UDRE0)));
  UDR0 = byte;
}

//----------------------------------------------------------------------------------------- API

void UART_Init(UART_t *uart)
{
  self = uart;
  self->_rx_head = 0;
  self->_rx_tail = 0;
  self->_tx_len = 0;
  self->_tx_busy = false;
  // Baud (U2X mode)
  uint16_t ubrr = (F_CPU / (8UL * self->baud)) - 1;
  UBRR0H = (uint8_t)(ubrr >> 8);
  UBRR0L = (uint8_t)(ubrr);
  UCSR0A = (1 << U2X0);
  // Frame format: 8-bit data
  uint8_t ucsr0c = (1 << UCSZ01) | (1 << UCSZ00);
  switch(self->parity) {
    case UART_Parity_None: break;
    case UART_Parity_Even: ucsr0c |= (1 << UPM01); break;
    case UART_Parity_Odd:  ucsr0c |= (1 << UPM01) | (1 << UPM00); break;
  }
  if(self->stop_bits == UART_StopBits_2) {
    ucsr0c |= (1 << USBS0);
  }
  UCSR0C = ucsr0c;
  UCSR0B = (1 << RXEN0) | (1 << TXEN0) | (1 << RXCIE0);
}

bool UART_Send(UART_t *uart, const uint8_t *data, uint16_t len)
{
  if(uart->_tx_busy || !len) return false;
  uart->_tx_data = data;
  uart->_tx_len = len;
  uart->_tx_busy = true;
  while(!(UCSR0A & (1 << UDRE0)));
  UDR0 = *uart->_tx_data++;
  uart->_tx_len--;
  if(uart->_tx_len) UCSR0B |= (1 << UDRIE0);
  else uart->_tx_busy = false;
  return true;
}

void UART_SendByte(UART_t *uart, uint8_t byte)
{
  wait_tx(uart);
  send_blocking(byte);
}

void UART_Print(UART_t *uart, const char *str)
{
  wait_tx(uart);
  while(*str) send_blocking(*str++);
}

uint8_t UART_Available(UART_t *uart)
{
  return (uart->_rx_head - uart->_rx_tail) & RX_MASK;
}

bool UART_ReadByte(UART_t *uart, uint8_t *byte)
{
  if(uart->_rx_head == uart->_rx_tail) return false;
  *byte = uart->_rx_buf[uart->_rx_tail];
  uart->_rx_tail = (uart->_rx_tail + 1) & RX_MASK;
  return true;
}

uint8_t UART_Read(UART_t *uart, uint8_t *data, uint8_t max_len)
{
  uint8_t n = 0;
  while(n < max_len && UART_ReadByte(uart, &data[n])) n++;
  return n;
}

bool UART_IsBusy(UART_t *uart) { return uart->_tx_busy; }
bool UART_IsFree(UART_t *uart) { return !uart->_tx_busy; }

//----------------------------------------------------------------------------------------- ISR

ISR(USART_RX_vect)
{
  if(!self) return;
  uint8_t status = UCSR0A;
  uint8_t byte = UDR0;
  if(status & ((1 << FE0) | (1 << UPE0) | (1 << DOR0))) return;
  uint8_t next = (self->_rx_head + 1) & RX_MASK;
  if(next != self->_rx_tail) {
    self->_rx_buf[self->_rx_head] = byte;
    self->_rx_head = next;
  }
}

ISR(USART_UDRE_vect)
{
  if(!self || !self->_tx_len) {
    UCSR0B &= ~(1 << UDRIE0);
    if(self) self->_tx_busy = false;
    return;
  }
  UDR0 = *self->_tx_data++;
  self->_tx_len--;
  if(!self->_tx_len) {
    UCSR0B &= ~(1 << UDRIE0);
    self->_tx_busy = false;
  }
}

//---------------------------------------------------------------------------------------------