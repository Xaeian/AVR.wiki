// i2c_slave.h

#ifndef I2C_SLAVE_H_
#define I2C_SLAVE_H_

#include <stdint.h>
#include <stdbool.h>

#ifndef I2C_SLAVE_REGMAP_SIZE
  // Maximum register map size in bytes
  #define I2C_SLAVE_REGMAP_SIZE 32
#endif

/**
 * @brief I2C slave with register map, auto-increment pointer, and optional callbacks.
 *   Single instance only (AVR has one TWI peripheral).
 *   Callbacks are called from ISR context — keep them short.
 * @param[in] address 7-bit slave address
 * @param[in] general_call Accept general call address (`true` = enabled)
 * @param[in] OnWrite Called after master write completes. `reg` = first written register, `len` = bytes written.
 * @param[in] OnRead Called before master read starts. Use to refresh regmap.
 * Internal:
 * @param _regmap Register map buffer
 * @param _reg_ptr Current register pointer (auto-incremented)
 * @param _reg_start First register written in current transaction
 * @param _write_count Bytes written in current transaction
 * @param _ptr_set First RX byte (register address) received flag
 */
typedef struct {
  uint8_t address;
  bool general_call;
  void (*OnWrite)(uint8_t reg, uint8_t len);
  void (*OnRead)(void);
  // internal
  uint8_t _regmap[I2C_SLAVE_REGMAP_SIZE];
  volatile uint8_t _reg_ptr;
  volatile uint8_t _reg_start;
  volatile uint8_t _write_count;
  volatile bool _ptr_set;
} I2C_Slave_t;

//------------------------------------------------------------------------------------------------- API

/**
 * @brief Initialize TWI peripheral in slave mode.
 * @param[in,out] slave Configured instance. `NULL` disables slave.
 */
void I2C_Slave_Init(I2C_Slave_t *slave);

/**
 * @brief Write value to register map.
 * @param[in,out] slave Pointer to instance
 * @param[in] reg Register address
 * @param[in] value Value to write
 * @return `true` on success, `false` if `reg` out of range
 */
bool I2C_Slave_Set(I2C_Slave_t *slave, uint8_t reg, uint8_t value);

/**
 * @brief Read value from register map.
 * @param[in] slave Pointer to instance
 * @param[in] reg Register address
 * @param[in] default_value Returned if `reg` out of range
 * @return Register value or `default_value`
 */
uint8_t I2C_Slave_Get(I2C_Slave_t *slave, uint8_t reg, uint8_t default_value);

#endif