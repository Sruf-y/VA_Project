#ifndef FEE_H
#define FEE_H
#include "fls.h"

#define FEE_MAX_BLOCKS      16
#define FEE_BLOCK_PAYLOAD   56
#define FEE_SLOT_SIZE       (8 + FEE_BLOCK_PAYLOAD)   /* 64 */
#define FEE_SLOTS_PER_SECTOR (FLASH_SECTOR_SIZE / FEE_SLOT_SIZE) /* 64 */

typedef struct {
    uint16_t blockId;
    uint16_t length;
    uint16_t seqNum;   /* last written sequence number */
    uint16_t deviceIndex; /* MemIf device index (0 = Fee) */
} Fee_BlockConfig;

void Fee_Init(FlashHw* hw, const Fee_BlockConfig* blocks, uint16_t numBlocks);
Fls_ReturnType Fee_Write(uint16_t blockId, const uint8_t* data, uint16_t len);
Fls_ReturnType Fee_Read(uint16_t blockId, uint8_t* out, uint16_t len);
uint32_t Fee_GetEraseCount(uint32_t sector);
/* metrics */
uint32_t Fee_GetTotalGcCount(void);
uint32_t Fee_GetTotalWrites(void);
#endif