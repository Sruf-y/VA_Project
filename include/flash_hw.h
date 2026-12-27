#ifndef FLASH_HW_H
#define FLASH_HW_H

#include <stdint.h>
#include <stdbool.h>

#define FLASH_NUM_SECTORS     8
#define FLASH_SECTOR_SIZE     4096
#define FLASH_PAGE_SIZE       8
#define FLASH_MAX_ERASE_CYCLES 10000
#define FLASH_TOTAL_SIZE      (FLASH_NUM_SECTORS * FLASH_SECTOR_SIZE)

typedef struct {
    uint8_t  data[FLASH_TOTAL_SIZE];
    uint32_t eraseCount[FLASH_NUM_SECTORS];
    bool     sectorErased[FLASH_NUM_SECTORS]; /* true after erase, until written */
    /* Power-fail injection */
    bool     powerFailEnabled;
    uint32_t powerFailAtByte;   /* abort write after this many bytes */
    uint32_t bytesWrittenThisOp;
} FlashHw;

void     FlashHw_Init(FlashHw* hw);
bool     FlashHw_EraseSector(FlashHw* hw, uint32_t sector);
bool     FlashHw_WritePage(FlashHw* hw, uint32_t addr, const uint8_t* data, uint32_t len);
void     FlashHw_Read(FlashHw* hw, uint32_t addr, uint8_t* out, uint32_t len);
uint32_t FlashHw_GetEraseCount(FlashHw* hw, uint32_t sector);

#endif