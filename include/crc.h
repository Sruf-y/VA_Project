#ifndef CRC_H
#define CRC_H
#include <stdint.h>
uint16_t Crc16Ccitt(const uint8_t* data, uint32_t len);
#endif