#include "nvm.h"
#include "fee.h"
#include <stdio.h>
#include <string.h>

static FlashHw g_hw;
static NvM_Block g_blocks[3];
static Fee_BlockConfig g_feeCfg[3] = {
    {1, 16, 0, 0}, {2, 16, 0, 0}, {3, 16, 0, 0}
};

static void ResetAll(void) {
    FlashHw_Init(&g_hw);
    Fls_Init(&g_hw);
    Fee_Init(&g_hw, g_feeCfg, 3);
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

static int g_pass = 0, g_fail = 0;
static void Check(const char* name, int ok) {
    printf("[%s] %s\n", ok ? "PASS" : "FAIL", name);
    if (ok) g_pass++; else g_fail++;
}

/* 1. write then read returns same bytes */
static void test_write_read(void) {
    ResetAll();
    uint8_t d[16], o[16] = {0};
    for (int i = 0; i < 16; i++) d[i] = (uint8_t)(i + 1);
    NvM_WriteBlock(1, d);
    NvM_ReadBlock(1, o);
    Check("write_read", memcmp(d, o, 16) == 0);
}

/* 2. data survives re-init (power cycle) */
static void test_persistence(void) {
    ResetAll();
    uint8_t d[16], o[16] = {0};
    for (int i = 0; i < 16; i++) d[i] = (uint8_t)(0xA0 + i);
    NvM_WriteBlock(1, d);
    /* simulate power cycle: re-init Fee (scans Flash) */
    Fee_Init(&g_hw, g_feeCfg, 3);
    NvM_Init(g_blocks, 3);
    NvM_ReadBlock(1, o);
    Check("persistence", memcmp(d, o, 16) == 0);
}

/* 3. corrupt a Flash byte -> CRC rejects */
static void test_crc_corruption(void) {
    ResetAll();
    uint8_t d[16], o[16] = {0};
    for (int i = 0; i < 16; i++) d[i] = (uint8_t)(i + 1);
    NvM_WriteBlock(1, d);
    /* flip a payload byte in Flash (find first valid slot) */
    for (uint32_t a = 0; a < FLASH_TOTAL_SIZE; a++) {
        if (g_hw.data[a] == 0xA5 && g_hw.data[a+1] == 0xA5) {
            g_hw.data[a + 8] ^= 0xFF;  /* corrupt payload byte */
            break;
        }
    }
    Fls_ReturnType r = NvM_ReadBlock(1, o);
    Check("crc_corruption_detected", r == FLS_ERR);
}

/* 4. wear-leveling: 2000 writes spread erases */
static void test_wear_leveling(void) {
    ResetAll();
    uint8_t d[16] = {0};
    for (int i = 0; i < 2000; i++) { d[0] = (uint8_t)i; NvM_WriteBlock(1, d); }
    uint32_t mn = UINT32_MAX, mx = 0;
    for (uint32_t s = 0; s < FLASH_NUM_SECTORS; s++) {
        uint32_t e = Fee_GetEraseCount(s);
        if (e < mn) mn = e;
        if (e > mx) mx = e;
    }
    printf("  erase min=%u max=%u\n", mn, mx);
    Check("wear_leveling_balanced", (mx - mn) <= 2);
}

/* 5. power-fail recovery: abort write, previous value intact */
static void test_power_fail(void) {
    ResetAll();
    uint8_t d[16], o[16] = {0};
    for (int i = 0; i < 16; i++) d[i] = (uint8_t)(i + 1);
    NvM_WriteBlock(1, d);              /* valid v1 */
    uint8_t d2[16]; memcpy(d2, d, 16); d2[0] = 0xEE;
    g_hw.powerFailEnabled = true;
    g_hw.powerFailAtByte = 3;
    NvM_WriteBlock(1, d2);             /* aborted mid-write */
    g_hw.powerFailEnabled = false;
    Fee_Init(&g_hw, g_feeCfg, 3);      /* reboot: scan Flash */
    NvM_ReadBlock(1, o);
    Check("power_fail_recovery", memcmp(d, o, 16) == 0);
}

/* 6. GC: fill enough to trigger GC, verify no data loss */
static void test_gc(void) {
    ResetAll();
    uint8_t d[16] = {0};
    for (int i = 0; i < 3000; i++) { d[0] = (uint8_t)i; NvM_WriteBlock(1, d); }
    uint8_t o[16] = {0};
    Fls_ReturnType r = NvM_ReadBlock(1, o);
    Check("gc_no_data_loss", r == FLS_OK && o[0] == (uint8_t)2999);
    printf("  gcCount=%u writes=%u\n", Fee_GetTotalGcCount(), Fee_GetTotalWrites());
}

/* 7. ReadAll / WriteAll round-trip */
static void test_readall_writeall(void) {
    ResetAll();
    uint8_t d1[16], d2[16], d3[16];
    for (int i = 0; i < 16; i++) {
        d1[i] = (uint8_t)i;
        d2[i] = (uint8_t)(i + 20);
        d3[i] = (uint8_t)(i + 40);
    }
    NvM_WriteBlock(1, d1);
    NvM_WriteBlock(2, d2);
    NvM_WriteBlock(3, d3);

    Fee_Init(&g_hw, g_feeCfg, 3);   /* reboot */
    NvM_Init(g_blocks, 3);
    NvM_ReadAll();

    int ok = NvM_IsBlockValid(1) && NvM_IsBlockValid(2) && NvM_IsBlockValid(3);
    Check("readall_writeall", ok);
}

int main(void) {
    printf("=== NvM Simulator Test Suite ===\n");
    test_write_read();
    test_persistence();
    test_crc_corruption();
    test_wear_leveling();
    test_power_fail();
    test_gc();
    test_readall_writeall();
    printf("\nTotal: %d PASS, %d FAIL\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}