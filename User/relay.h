#ifndef RELAY_H
#define RELAY_H
#include <stdint.h>
void Relay_Init(void);
void Relay_Set(uint8_t id, uint8_t state); // id:1..5 state:0/1
#endif
