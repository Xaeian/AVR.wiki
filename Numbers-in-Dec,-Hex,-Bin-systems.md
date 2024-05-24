```c
#include <stdio.h>
#include <stdint.h>

#define bin "\e[90m0b\e[36m%c%c%c%c\e[34m%c%c%c%c\e[39m"
#define byte2bin(byte)           \
  ((byte)&0x80 ? '1' : '0'),     \
      ((byte)&0x40 ? '1' : '0'), \
      ((byte)&0x20 ? '1' : '0'), \
      ((byte)&0x10 ? '1' : '0'), \
      ((byte)&0x08 ? '1' : '0'), \
      ((byte)&0x04 ? '1' : '0'), \
      ((byte)&0x02 ? '1' : '0'), \
      ((byte)&0x01 ? '1' : '0')

#define hex "\e[90m0x\e[32m%02X\e[39m"
#define pattern bin " " hex " \e[31m%d\e[39m"
#define _disp(byte) byte2bin(byte), byte, byte

void disp(uint32_t nbr32)
{
  static uint32_t n;
  uint8_t nbr8 = (uint8_t)nbr32;
  printf("%d: " pattern "\n", n, _disp(nbr8));
  n++;
}

int main(int argc, char **argv[])
{
  disp(0x23);
  disp(0b00011110);
  disp(199);
}
```