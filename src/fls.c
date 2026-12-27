#include "fls.h"

static FlashHw* g_hw;

void Fls_Init(FlashHw* hw) { g_hw = hw; }

Fls_ReturnType Fls_Read(uint32_t addr, uint8_t* out, uint32_t len) {
    FlashHw_Read(g_hw, addr, out, len);
    return FLS_OK;
}

Fls_ReturnType Fls_Write(uint32_t addr, const uint8_t* data, uint32_t len) {
    /* write in page-sized chunks */
    uint32_t off = 0;
    while (off < len) {
        uint32_t chunk = (len - off > FLASH_PAGE_SIZE) ? FLASH_PAGE_SIZE : (len - off);
        if (!FlashHw_WritePage(g_hw, addr + off, data + off, chunk)) return FLS_ERR;
        off += chunk;
    }
    return FLS_OK;
}

Fls_ReturnType Fls_Erase(uint32_t sector) {
    return FlashHw_EraseSector(g_hw, sector) ? FLS_OK : FLS_ERR;
}