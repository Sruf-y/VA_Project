#ifndef NVM_H
#define NVM_H
#include "memif.h"

#define NVM_MAX_BLOCKS 8

typedef struct {
    uint16_t blockId;
    uint16_t length;
    uint16_t deviceIndex;
    bool     useCrc;
    bool     redundant;
    uint8_t  ramMirror[FEE_BLOCK_PAYLOAD];
    uint16_t ramLength;
    bool     ramValid;
} NvM_Block;

void NvM_Init(const NvM_Block* blocks, uint16_t numBlocks);
Fls_ReturnType NvM_ReadBlock(uint16_t blockId, uint8_t* out);
Fls_ReturnType NvM_WriteBlock(uint16_t blockId, const uint8_t* data);
Fls_ReturnType NvM_ReadAll(void);
Fls_ReturnType NvM_WriteAll(void);
uint8_t* NvM_GetRamMirror(uint16_t blockId);
bool NvM_IsBlockValid(uint16_t blockId);
#endif