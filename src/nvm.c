#include "nvm.h"
#include "crc.h"
#include <string.h>
#include <stddef.h>

static NvM_Block g_blocks[NVM_MAX_BLOCKS];
static uint16_t  g_numBlocksCfg;

void NvM_Init(const NvM_Block* blocks, uint16_t numBlocks) {
    memset(g_blocks, 0, sizeof(g_blocks));
    if (numBlocks > NVM_MAX_BLOCKS) numBlocks = NVM_MAX_BLOCKS;
    for (uint16_t i = 0; i < numBlocks; i++) {
        g_blocks[i] = blocks[i];
        g_blocks[i].ramValid = false;
        g_blocks[i].ramLength = 0;
        memset(g_blocks[i].ramMirror, 0, sizeof(g_blocks[i].ramMirror));
    }
    g_numBlocksCfg = numBlocks;
}

static int FindBlock(uint16_t blockId) {
    for (uint16_t i = 0; i < g_numBlocksCfg; i++) {
        if (g_blocks[i].blockId == blockId) return (int)i;
    }
    return -1;
}

Fls_ReturnType NvM_ReadBlock(uint16_t blockId, uint8_t* out) {
    int idx = FindBlock(blockId);
    if (idx < 0) return FLS_ERR;

    NvM_Block* b = &g_blocks[idx];
    Fls_ReturnType r = MemIf_Read(b->deviceIndex, blockId, out, b->length);
    if (r == FLS_OK) {
        memcpy(b->ramMirror, out, b->length);
        b->ramLength = b->length;
        b->ramValid  = true;
    }
    return r;
}

Fls_ReturnType NvM_WriteBlock(uint16_t blockId, const uint8_t* data) {
    int idx = FindBlock(blockId);
    if (idx < 0) return FLS_ERR;

    NvM_Block* b = &g_blocks[idx];
    Fls_ReturnType r = MemIf_Write(b->deviceIndex, blockId, data, b->length);
    if (r == FLS_OK) {
        memcpy(b->ramMirror, data, b->length);
        b->ramLength = b->length;
        b->ramValid  = true;
    }
    return r;
}

Fls_ReturnType NvM_ReadAll(void) {
    Fls_ReturnType overall = FLS_OK;
    for (uint16_t i = 0; i < g_numBlocksCfg; i++) {
        Fls_ReturnType r = NvM_ReadBlock(g_blocks[i].blockId, g_blocks[i].ramMirror);
        if (r != FLS_OK) overall = FLS_ERR;
    }
    return overall;
}

Fls_ReturnType NvM_WriteAll(void) {
    Fls_ReturnType overall = FLS_OK;
    for (uint16_t i = 0; i < g_numBlocksCfg; i++) {
        if (!g_blocks[i].ramValid) continue;
        Fls_ReturnType r = NvM_WriteBlock(g_blocks[i].blockId, g_blocks[i].ramMirror);
        if (r != FLS_OK) overall = FLS_ERR;
    }
    return overall;
}

uint8_t* NvM_GetRamMirror(uint16_t blockId) {
    int idx = FindBlock(blockId);
    return (idx >= 0) ? g_blocks[idx].ramMirror : NULL;
}

bool NvM_IsBlockValid(uint16_t blockId) {
    int idx = FindBlock(blockId);
    return (idx >= 0) ? g_blocks[idx].ramValid : false;
}