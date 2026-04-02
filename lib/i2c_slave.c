// i2c_slave.c

#include "i2c_slave.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/twi.h>

static I2C_Slave_t *self;

static inline void ack(void) {
  TWCR = (1 << TWINT) | (1 << TWEA) | (1 << TWEN) | (1 << TWIE);
}

static inline void nack(void) {
  TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWIE);
}

//------------------------------------------------------------------------------------------------- API

void I2C_Slave_Init(I2C_Slave_t *slave)
{
  self = slave;
  if(!self) {
    TWCR = 0;
    return;
  }
  self->_reg_ptr = 0;
  self->_reg_start = 0;
  self->_write_count = 0;
  self->_ptr_set = false;
  TWAR = (self->address << 1) | (self->general_call ? 1 : 0);
  TWAMR = 0x00;
  ack();
}

bool I2C_Slave_Set(I2C_Slave_t *slave, uint8_t reg, uint8_t value)
{
  if(!slave || reg >= I2C_SLAVE_REGMAP_SIZE) return false;
  slave->_regmap[reg] = value;
  return true;
}

uint8_t I2C_Slave_Get(I2C_Slave_t *slave, uint8_t reg, uint8_t default_value)
{
  if(!slave || reg >= I2C_SLAVE_REGMAP_SIZE) return default_value;
  return slave->_regmap[reg];
}

//------------------------------------------------------------------------------------------------- ISR

ISR(TWI_vect)
{
  if(!self) { nack(); return; }
  switch(TW_STATUS) {
    // Addressed as slave receiver (own address or general call)
    case TW_SR_SLA_ACK:
    case TW_SR_GCALL_ACK:
    case TW_SR_ARB_LOST_SLA_ACK:
    case TW_SR_ARB_LOST_GCALL_ACK:
      self->_ptr_set = false;
      self->_write_count = 0;
      ack();
      break;
    // Data received
    case TW_SR_DATA_ACK:
    case TW_SR_GCALL_DATA_ACK:
      if(!self->_ptr_set) {
        // First byte = register pointer
        self->_reg_ptr = TWDR;
        if(self->_reg_ptr >= I2C_SLAVE_REGMAP_SIZE) {
          self->_reg_ptr = I2C_SLAVE_REGMAP_SIZE - 1;
        }
        self->_reg_start = self->_reg_ptr;
        self->_ptr_set = true;
        ack();
      }
      else if(self->_reg_ptr < I2C_SLAVE_REGMAP_SIZE) {
        // Subsequent bytes = write to regmap with auto-increment
        self->_regmap[self->_reg_ptr++] = TWDR;
        self->_write_count++;
        ack();
      }
      else {
        // Past regmap end — accept byte but discard
        (void)TWDR;
        nack();
      }
      break;
    // Stop or repeated start after write
    case TW_SR_STOP:
      if(self->OnWrite && self->_write_count) {
        self->OnWrite(self->_reg_start, self->_write_count);
      }
      ack();
      break;
    // Addressed as slave transmitter
    case TW_ST_SLA_ACK:
    case TW_ST_ARB_LOST_SLA_ACK:
      if(self->OnRead) self->OnRead();
      // fall through to send first byte
    case TW_ST_DATA_ACK:
      if(self->_reg_ptr < I2C_SLAVE_REGMAP_SIZE) {
        TWDR = self->_regmap[self->_reg_ptr++];
      }
      else {
        TWDR = 0xFF;
      }
      ack();
      break;
    // Master NACK'd — done reading
    case TW_ST_DATA_NACK:
    case TW_ST_LAST_DATA:
      ack();
      break;
    // Bus error — reset TWI
    case TW_BUS_ERROR:
      TWCR = 0;
      ack();
      break;
    default:
      ack();
      break;
  }
}