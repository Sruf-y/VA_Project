#ifndef FLS_H
#define FLS_H
#include "flash_hw.h"

typedef enum { FLS_OK = 0, FLS_ERR } Fls_ReturnType;

void Fls_Init(FlashHw* hw);
Fls_ReturnType Fls_Read(uint32_t addr, uint8_t* out, uint32_t len);
Fls_ReturnType Fls_Write(uint32_t addr, const uint8_t* data, uint32_t len);
Fls_ReturnType Fls_Erase(uint32_t sector);
#endif