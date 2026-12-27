#ifndef MEMIF_H
#define MEMIF_H
#include "fee.h"

#define MEMIF_DEVICE_FEE 0
#define MEMIF_DEVICE_EA  1

Fls_ReturnType MemIf_Read(uint16_t deviceIndex, uint16_t blockId, uint8_t* out, uint16_t len);
Fls_ReturnType MemIf_Write(uint16_t deviceIndex, uint16_t blockId, const uint8_t* data, uint16_t len);
#endif