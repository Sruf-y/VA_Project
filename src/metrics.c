/* dumps erase-count CSV after N writes */
#include "nvm.h"
#include "fee.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h> 

static FlashHw g_hw;
static NvM_Block g_blocks[3];
static Fee_BlockConfig g_feeCfg[3] = { {1,16,0,0},{2,16,0,0},{3,16,0,0} };

static void Setup(void) {
    FlashHw_Init(&g_hw);
    Fls_Init(&g_hw);
    Fee_Init(&g_hw, g_feeCfg, 3);
    memset(g_blocks, 0, sizeof(g_blocks));
    for (int i = 0; i < 3; i++) {
        g_blocks[i].blockId = i + 1;
        g_blocks[i].length = 16;
        g_blocks[i].deviceIndex = 0;
        g_blocks[i].useCrc = true;
    }
    NvM_Init(g_blocks, 3);
}

int main(int argc, char** argv) {
    int nWrites = (argc > 1) ? atoi(argv[1]) : 2000; // nr of writes to test
    const char* csv = (argc > 2) ? argv[2] : "wear.csv"; // output

    Setup();
    uint8_t d[16] = {0};
    for (int i = 0; i < nWrites; i++) { d[0] = (uint8_t)i; NvM_WriteBlock(1, d); }

    FILE* f = fopen(csv, "w");
    fprintf(f, "sector,erase_count\n");
    for (uint32_t s = 0; s < FLASH_NUM_SECTORS; s++)
        fprintf(f, "%u,%u\n", s, Fee_GetEraseCount(s));
    fclose(f);
    printf("Wrote %s after %d writes\n", csv, nWrites);
    return 0;
}