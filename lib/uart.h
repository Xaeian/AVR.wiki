// uart.h
// UART with interrupt-driven TX and ring buffer RX
// Single-instance driver for ATmega328P UART0

#ifndef UART_H_
#define UART_H_

#include <stdint.h>
#include <stdbool.h>

#ifndef UART_RX_BUFFER_SIZE
  // Receive ring buffer size in bytes (must be power of 2, max 128)
  #define UART_RX_BUFFER_SIZE 64
#endif

#if(UART_RX_BUFFER_SIZE & (UART_RX_BUFFER_SIZE - 1))
  #error "UART_RX_BUFFER_SIZE must be power of 2"
#endif

#if(UART_RX_BUFFER_SIZE > 128)
  #error "UART_RX_BUFFER_SIZE max 128 (uint8_t indices)"
#endif

//---------------------------------------------------------------------------------------------

typedef enum {
  UART_Parity_None = 0,
  UART_Parity_Even = 1,
  UART_Parity_Odd = 2,
} UART_Parity_t;

typedef enum {
  UART_StopBits_1 = 0,
  UART_StopBits_2 = 1,
} UART_StopBits_t;

/**
 * @brief UART with interrupt-driven TX and ring buffer RX.
 *   Single instance (ATmega328P UART0).
 * @param[in] baud Baudrate
 * @param[in] parity Parity configuration
 * @param[in] stop_bits Stop bits configuration
 * Internal:
 * @param _rx_buf Ring buffer (size must be power of 2)
 * @param _rx_head Write index (ISR)
 * @param _rx_tail Read index (main), volatile for ISR visibility
 * @param _tx_data Current TX pointer
 * @param _tx_len Remaining TX bytes
 * @param _tx_busy TX in progress (cleared after last byte leaves shift register)
 */
typedef struct {
  uint32_t baud;
  UART_Parity_t parity;
  UART_StopBits_t stop_bits;
  // internal
  volatile uint8_t _rx_buf[UART_RX_BUFFER_SIZE];
  volatile uint8_t _rx_head;
  volatile uint8_t _rx_tail;
  const uint8_t *volatile _tx_data;
  volatile uint16_t _tx_len;
  volatile bool _tx_busy;
} UART_t;

//----------------------------------------------------------------------------------------- API

/**
 * @brief Initialize UART0.
 * @param[in,out] uart Configured instance
 */
void UART_Init(UART_t *uart);

/**
 * @brief Non-blocking interrupt-driven send. Buffer must stay valid until done.
 * @param[in,out] uart Pointer to instance
 * @param[in] data Data buffer
 * @param[in] len Byte count
 * @return `true` if started, `false` if busy
 */
bool UART_Send(UART_t *uart, const uint8_t *data, uint16_t len);

/**
 * @brief Number of bytes available in RX buffer.
 * @param[in] uart Pointer to instance
 * @return Byte count
 */
uint8_t UART_Available(UART_t *uart);

/**
 * @brief Read one byte from RX buffer.
 * @param[in,out] uart Pointer to instance
 * @param[out] byte Destination
 * @return `true` if read, `false` if empty
 */
bool UART_ReadByte(UART_t *uart, uint8_t *byte);

/**
 * @brief Read up to `max_len` available bytes.
 * @param[in,out] uart Pointer to instance
 * @param[out] data Destination buffer
 * @param[in] max_len Destination buffer size
 * @return Bytes read
 */
uint8_t UART_Read(UART_t *uart, uint8_t *data, uint8_t max_len);

bool UART_IsBusy(UART_t *uart);
bool UART_IsFree(UART_t *uart);

//---------------------------------------------------------------------------------------------
#endif

// #include <avr/io.h>
// #include <avr/interrupt.h>
// #include "uart.h"

// UART_t uart = {
//   .baud = 9600,
//   .parity = UART_Parity_None,
//   .stop_bits = UART_StopBits_1,
// };

// int main(void)
// {
//   UART_Init(&uart);
//   sei();
//   const char hello[] = "Hello UART!\r\n";
//   UART_Send(&uart, (const uint8_t *)hello, sizeof(hello) - 1);
//   while(1) {
//     uint8_t byte;
//     if(UART_ReadByte(&uart, &byte)) {
//       // Echo
//       UART_Send(&uart, &byte, 1);
//     }
//   }
// }