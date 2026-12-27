#include "memif.h"

Fls_ReturnType MemIf_Read(uint16_t deviceIndex, uint16_t blockId, uint8_t* out, uint16_t len) {
    if (deviceIndex == MEMIF_DEVICE_FEE) return Fee_Read(blockId, out, len);
    return FLS_ERR; /* just FLS, no Ea */
}

Fls_ReturnType MemIf_Write(uint16_t deviceIndex, uint16_t blockId, const uint8_t* data, uint16_t len) {
    if (deviceIndex == MEMIF_DEVICE_FEE) return Fee_Write(blockId, data, len);
    return FLS_ERR;
}