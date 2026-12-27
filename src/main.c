#include "nvm.h"
#include "fee.h"
#include <stdio.h>
#include <string.h>

static FlashHw g_hw;
static NvM_Block g_blocks[3];

static void InitAll(void) {
    FlashHw_Init(&g_hw);
    Fls_Init(&g_hw);

    Fee_BlockConfig feeBlocks[3] = {
        { .blockId = 1, .length = 16, .seqNum = 0, .deviceIndex = 0 },
        { .blockId = 2, .length = 16, .seqNum = 0, .deviceIndex = 0 },
        { .blockId = 3, .length = 16, .seqNum = 0, .deviceIndex = 0 },
    };
    Fee_Init(&g_hw, feeBlocks, 3);

    memset(g_blocks, 0, sizeof(g_blocks));
    for (int i = 0; i < 3; i++) {
        g_blocks[i].blockId = i + 1;
        g_blocks[i].length = 16;
        g_blocks[i].deviceIndex = 0;
        g_blocks[i].useCrc = true;
        g_blocks[i].redundant = false;
    }
    NvM_Init(g_blocks, 3);
}

static void PrintWearStats(void) {
    printf("Erase cycles per sector: ");
    for (uint32_t s = 0; s < FLASH_NUM_SECTORS; s++)
        printf("%u ", Fee_GetEraseCount(s));
    printf("\nGC count: %u, Writes: %u\n", Fee_GetTotalGcCount(), Fee_GetTotalWrites());
}

int main(void) {
    InitAll();

    /* Demo: write blocks, read back */
    uint8_t data[16];
    for (int i = 0; i < 16; i++) data[i] = (uint8_t)(i + 1);

    printf("=== Write block 1 ===\n");
    NvM_WriteBlock(1, data);

    uint8_t out[16] = {0};
    printf("=== Read block 1 ===\n");
    NvM_ReadBlock(1, out);
    printf("Read: ");
    for (int i = 0; i < 16; i++) printf("%02X ", out[i]);
    printf("\n");

    printf("=== Wear-leveling test: 2000 writes ===\n");
    for (int i = 0; i < 2000; i++) {
        data[0] = (uint8_t)i;
        NvM_WriteBlock(1, data);
    }
    PrintWearStats();

    /* Power-fail test */
    printf("=== Power-fail injection ===\n");
    g_hw.powerFailEnabled = true;
    g_hw.powerFailAtByte = 3;
    data[0] = 0xAA;
    NvM_WriteBlock(1, data); /* should fail mid-write */
    g_hw.powerFailEnabled = false;

    /* Reboot: re-init Fee (recovers from Flash) */
    Fee_Init(&g_hw, (Fee_BlockConfig[]){
        {1,16,0,0},{2,16,0,0},{3,16,0,0}
    }, 3);
    NvM_ReadBlock(1, out);
    printf("After power-fail recovery, block 1 read: ");
    for (int i = 0; i < 16; i++) printf("%02X ", out[i]);
    printf("\n");

    return 0;
}