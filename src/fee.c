#include "fee.h"
#include "crc.h"
#include <string.h>
#include <stdio.h>

typedef struct Fee_Slot {
    uint16_t magic;
    uint16_t blockId;
    uint16_t seqNum;
    uint16_t crc;
    uint8_t  payload[FEE_BLOCK_PAYLOAD];
} Fee_Slot;

static FlashHw* g_hw;
static Fee_BlockConfig g_cfg[FEE_MAX_BLOCKS];
static uint16_t g_numBlocks;
static uint16_t g_nextSeq[FEE_MAX_BLOCKS];
static uint32_t g_gcCount;
static uint32_t g_writeCount;

/* Slot addressing */
static uint32_t SlotAddr(uint32_t sector, uint32_t slotIdx) {
    return sector * FLASH_SECTOR_SIZE + slotIdx * FEE_SLOT_SIZE;
}

static bool SlotIsValid(const Fee_Slot* s) {
    return s->magic == 0xA5A5;
}

static bool SlotCrcOk(const Fee_Slot* s) {
    return Crc16Ccitt(s->payload, FEE_BLOCK_PAYLOAD) == s->crc;
}

/* Find the live (highest seqNum, valid CRC) slot for a block */
static bool FindLiveSlot(uint16_t blockId, uint32_t* outSector, uint32_t* outSlot, Fee_Slot* outData) {
    bool found = false;
    uint16_t bestSeq = 0;
    for (uint32_t sec = 0; sec < FLASH_NUM_SECTORS; sec++) {
        for (uint32_t sl = 0; sl < FEE_SLOTS_PER_SECTOR; sl++) {
            Fee_Slot s;
            Fls_Read(SlotAddr(sec, sl), (uint8_t*)&s, sizeof(s));
            if (!SlotIsValid(&s)) continue;
            if (s.blockId != blockId) continue;
            if (!SlotCrcOk(&s)) continue; /* corrupt -> skip */
            if (!found || s.seqNum > bestSeq) {
                found = true;
                bestSeq = s.seqNum;
                *outSector = sec;
                *outSlot = sl;
                *outData = s;
            }
        }
    }
    return found;
}

/* Pick least-erased sector with a free slot */
static bool AllocateSlot(uint32_t* outSector, uint32_t* outSlot) {
    int bestSec = -1;
    uint32_t bestErase = UINT32_MAX;
    uint32_t bestSlot = 0;

    for (uint32_t sec = 0; sec < FLASH_NUM_SECTORS; sec++) {
        /* find first free slot in this sector */
        uint32_t freeSlot = FEE_SLOTS_PER_SECTOR; /* sentinel: none */
        for (uint32_t sl = 0; sl < FEE_SLOTS_PER_SECTOR; sl++) {
            Fee_Slot s;
            Fls_Read(SlotAddr(sec, sl), (uint8_t*)&s, sizeof(s));
            if (s.magic != 0xA5A5) { freeSlot = sl; break; }
        }
        if (freeSlot == FEE_SLOTS_PER_SECTOR) continue; /* full */

        uint32_t ec = FlashHw_GetEraseCount(g_hw, sec);
        if (bestSec == -1 || ec < bestErase) {
            bestErase = ec;
            bestSec = (int)sec;
            bestSlot = freeSlot;
        }
    }
    if (bestSec < 0) return false;
    *outSector = (uint32_t)bestSec;
    *outSlot = bestSlot;
    return true;
}

/* Garbage collection: erase the sector with the fewest live blocks */
static void RunGc(void) {
    int victim = -1;
    uint32_t minErase = UINT32_MAX;

    for (uint32_t sec = 0; sec < FLASH_NUM_SECTORS; sec++) {
        uint32_t live = 0, obsolete = 0;
        for (uint32_t sl = 0; sl < FEE_SLOTS_PER_SECTOR; sl++) {
            Fee_Slot s;
            Fls_Read(SlotAddr(sec, sl), (uint8_t*)&s, sizeof(s));
            if (SlotIsValid(&s) && SlotCrcOk(&s)) {
                uint32_t ls, lsl; Fee_Slot liveSlot;
                if (FindLiveSlot(s.blockId, &ls, &lsl, &liveSlot) &&
                    ls == sec && lsl == sl) live++;
                else obsolete++;
            }
        }
        if (obsolete == 0) continue;

        uint32_t ec = FlashHw_GetEraseCount(g_hw, sec);
        if (live == 0) {
            /* safe to erase directly; prefer least-erased to balance wear */
            if (victim == -1 || ec < minErase) {
                minErase = ec;
                victim = (int)sec;
            }
        }
    }

    /* fallback: relocate live slots from a sector with obsolete */
    if (victim < 0) {
        for (uint32_t sec = 0; sec < FLASH_NUM_SECTORS; sec++) {
            uint32_t obsolete = 0;
            for (uint32_t sl = 0; sl < FEE_SLOTS_PER_SECTOR; sl++) {
                Fee_Slot s;
                Fls_Read(SlotAddr(sec, sl), (uint8_t*)&s, sizeof(s));
                if (SlotIsValid(&s) && SlotCrcOk(&s)) {
                    uint32_t ls, lsl; Fee_Slot liveSlot;
                    if (!FindLiveSlot(s.blockId, &ls, &lsl, &liveSlot) ||
                        ls != sec || lsl != sl) obsolete++;
                }
            }
            if (obsolete == 0) continue;
            uint32_t ec = FlashHw_GetEraseCount(g_hw, sec);
            if (victim == -1 || ec < minErase) {
                minErase = ec;
                victim = (int)sec;
            }
        }
        if (victim < 0) return;

        bool allRelocated = true;
        for (uint32_t sl = 0; sl < FEE_SLOTS_PER_SECTOR; sl++) {
            Fee_Slot s;
            Fls_Read(SlotAddr(victim, sl), (uint8_t*)&s, sizeof(s));
            if (!SlotIsValid(&s) || !SlotCrcOk(&s)) continue;
            uint32_t ls, lsl; Fee_Slot liveSlot;
            if (!FindLiveSlot(s.blockId, &ls, &lsl, &liveSlot)) continue;
            if (ls != (uint32_t)victim || lsl != sl) continue;

            uint32_t newSec, newSlot;
            if (!AllocateSlot(&newSec, &newSlot) || newSec == (uint32_t)victim) {
                allRelocated = false;
                break;
            }
            s.seqNum = g_nextSeq[s.blockId % FEE_MAX_BLOCKS]++;
            s.crc = Crc16Ccitt(s.payload, FEE_BLOCK_PAYLOAD);
            Fls_Write(SlotAddr(newSec, newSlot), (uint8_t*)&s, sizeof(s));
        }
        if (!allRelocated) return;
    }

    Fls_Erase((uint32_t)victim);
    g_gcCount++;
}

void Fee_Init(FlashHw* hw, const Fee_BlockConfig* blocks, uint16_t numBlocks) {
    g_hw = hw;
    g_numBlocks = numBlocks;
    memcpy(g_cfg, blocks, numBlocks * sizeof(Fee_BlockConfig));
    memset(g_nextSeq, 0, sizeof(g_nextSeq));
    g_gcCount = 0;
    g_writeCount = 0;

    /* recover sequence numbers from existing Flash (power-fail recovery) */
    for (uint16_t b = 0; b < numBlocks; b++) {
        uint32_t sec, slot; Fee_Slot s;
        if (FindLiveSlot(blocks[b].blockId, &sec, &slot, &s)) {
            g_nextSeq[b] = s.seqNum + 1;
        }
    }
}

Fls_ReturnType Fee_Write(uint16_t blockId, const uint8_t* data, uint16_t len) {
    if (len > FEE_BLOCK_PAYLOAD) return FLS_ERR;

    uint32_t sec, slot;
    if (!AllocateSlot(&sec, &slot)) {
        RunGc();
        if (!AllocateSlot(&sec, &slot)) return FLS_ERR;
    }

    Fee_Slot s;
    memset(&s, 0, sizeof(s));
    s.magic = 0xA5A5;
    s.blockId = blockId;
    /* find seq index for this block */
    uint16_t idx = 0;
    for (uint16_t i = 0; i < g_numBlocks; i++) {
        if (g_cfg[i].blockId == blockId) { idx = i; break; }
    }
    s.seqNum = g_nextSeq[idx]++;
    memset(s.payload, 0, FEE_BLOCK_PAYLOAD);
    memcpy(s.payload, data, len);
    s.crc = Crc16Ccitt(s.payload, FEE_BLOCK_PAYLOAD);

    Fls_ReturnType r = Fls_Write(SlotAddr(sec, slot), (uint8_t*)&s, sizeof(s));
    if (r == FLS_OK) g_writeCount++;
    return r;
}

Fls_ReturnType Fee_Read(uint16_t blockId, uint8_t* out, uint16_t len) {
    uint32_t sec, slot; Fee_Slot s;
    if (!FindLiveSlot(blockId, &sec, &slot, &s)) return FLS_ERR;
    if (len > FEE_BLOCK_PAYLOAD) len = FEE_BLOCK_PAYLOAD;
    memcpy(out, s.payload, len);
    return FLS_OK;
}

uint32_t Fee_GetEraseCount(uint32_t sector) { return FlashHw_GetEraseCount(g_hw, sector); }
uint32_t Fee_GetTotalGcCount(void) { return g_gcCount; }
uint32_t Fee_GetTotalWrites(void) { return g_writeCount; }