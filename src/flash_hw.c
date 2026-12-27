#include "flash_hw.h"
#include <string.h>
#include <stdlib.h>

void FlashHw_Init(FlashHw* hw) {
    memset(hw, 0, sizeof(*hw));
    memset(hw->data, 0xFF, FLASH_TOTAL_SIZE); /* erased state = 0xFF */
    for (int i = 0; i < FLASH_NUM_SECTORS; i++) {
        hw->eraseCount[i] = 0;
        hw->sectorErased[i] = true;
    }
}

bool FlashHw_EraseSector(FlashHw* hw, uint32_t sector) {
    if (sector >= FLASH_NUM_SECTORS) return false;
    if (hw->eraseCount[sector] >= FLASH_MAX_ERASE_CYCLES) {
        return false; /* sector worn out */
    }
    memset(&hw->data[sector * FLASH_SECTOR_SIZE], 0xFF, FLASH_SECTOR_SIZE);
    hw->eraseCount[sector]++;
    hw->sectorErased[sector] = true;
    return true;
}

bool FlashHw_WritePage(FlashHw* hw, uint32_t addr, const uint8_t* data, uint32_t len) {
    if (addr + len > FLASH_TOTAL_SIZE) return false;
    uint32_t sector = addr / FLASH_SECTOR_SIZE;
    if (!hw->sectorErased[sector]) return false; /* must erase first */
    if (addr % FLASH_PAGE_SIZE != 0) return false; /* page aligned */

    hw->bytesWrittenThisOp = 0;
    for (uint32_t i = 0; i < len; i++) {
        if (hw->powerFailEnabled && hw->bytesWrittenThisOp >= hw->powerFailAtByte) {
            /* Simulate power loss: stop writing, leave rest as 0xFF */
            return false;
        }
        hw->data[addr + i] = data[i];
        hw->bytesWrittenThisOp++;
    }
    return true;
}

void FlashHw_Read(FlashHw* hw, uint32_t addr, uint8_t* out, uint32_t len) {
    if (addr + len > FLASH_TOTAL_SIZE) return;
    memcpy(out, &hw->data[addr], len);
}

uint32_t FlashHw_GetEraseCount(FlashHw* hw, uint32_t sector) {
    return (sector < FLASH_NUM_SECTORS) ? hw->eraseCount[sector] : 0;
}