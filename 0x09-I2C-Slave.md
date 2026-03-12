**I2C Slave**


[i2c_slave.c](i2c_slave.c)

```c
#include <avr/io.h>
#include <avr/interrupt.h>
#include "i2c_slave.h"

#define REG_STATUS  0
#define REG_CONFIG  1
#define REG_VALUE_L 2
#define REG_VALUE_H 3

static volatile bool config_changed;

static void on_write(uint8_t reg, uint8_t len);
static void on_read(void);

static I2C_Slave_t i2c = {
  .address = 0x12,
  .OnWrite = on_write,
  .OnRead = on_read,
};

static void on_write(uint8_t reg, uint8_t len)
{
  if(reg <= REG_CONFIG && reg + len > REG_CONFIG) {
    config_changed = true;
  }
}

static void on_read(void)
{
  uint16_t adc = 512; // placeholder
  I2C_Slave_Set(&i2c, REG_VALUE_L, adc & 0xFF);
  I2C_Slave_Set(&i2c, REG_VALUE_H, adc >> 8);
}

int main(void)
{
  I2C_Slave_Set(&i2c, REG_STATUS, 0x01);
  I2C_Slave_Init(&i2c);
  sei();
  while(1) {
    if(config_changed) {
      config_changed = false;
      uint8_t cfg = I2C_Slave_Get(&i2c, REG_CONFIG, 0);
      (void)cfg; // apply config
    }
  }
}
```