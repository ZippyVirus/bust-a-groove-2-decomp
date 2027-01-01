/*
 * vsync.c -- libetc VSync (8004010C, 0x178 bytes) and its wait helper v_wait (80040284, 0x98 bytes), Main Executable.
 *
 * Retail decompilation (PsyQ library code), 2026-12-27, from the retail listing; needed because a match frame that ends
 * just after a vertical blank loses a whole one here.
 *
 * How the wait works: g_Vcount counts vertical blanks (the interrupt adds one). VSync(n), n > 1, first waits until
 * n - 1 blanks have passed since the last call that waited, then ALWAYS for one more. Game_Main calls VSync(2) in a match
 * (30 pictures a second). Work that ends after 1.9 blanks waits 0.1; work that ends after 2.01 waits 0.99, because the
 * blank it was aiming for has gone. That frame lasts three blanks (20 pictures a second) for being 1% late.
 *
 * Modes: < 0 returns g_Vcount; 1 returns the scan lines since the last call that waited, without waiting; 0 waits for the
 * next blank; n > 1 as above. All but < 0 return those lines (16 bits). Only a call that waited moves the two marks.
 *
 * PsyQ library: retail's bytes are those of LIBETC.LIB 4.7, object VSYNC (library_ledger.csv). This C is for reading.
 * NONMATCHING (tools/psyq_match.py --cc 2.7.2; the library is GCC 2.7.2 code, not the game's 2.95.2): VSync has retail's
 * size, 94 instructions; the target sum of the first wait is built in v1 (retail v0), with its constant added in another
 * order. VSync_Wait is the same code but for one delay slot. The last instruction pair of VSync and that slot depend on the
 * assembler version (retail's filled jr ra and split a la across the call).
 */
typedef unsigned int u32;

extern volatile u32 *D_80057658;        /* 80057658 -> 1F801814 GPUSTAT */
extern volatile u32 *D_8005765C;        /* 8005765C -> 1F801110 root counter 1 (horizontal blanks) */
extern volatile int D_80057660;                 /* 80057660: counter 1 at the end of the last wait */
extern volatile int D_80057664;                 /* 80057664: g_Vcount at the end of the last wait */
extern volatile int g_Vcount;           /* 80058790 */
extern const char D_80010F50[];         /* 80010F50 "VSync: timeout\n" */

void puts(const char *s);       /* 8004B534 */
void ChangeClearPAD(int a);               /* 8004B76C */
void ChangeClearRCnt(int a, int b);        /* 8004B77C */
void VSync_Wait(int target, int blanks);     /* 80040284 */

/* 8004010C */
int VSync(int mode)
{
    volatile int line;
    u32 stat = *D_80057658;
    int lines;

    do {
        line = *D_8005765C;
    } while (line != *D_8005765C);      /* the counter runs on another clock: read until two reads agree */
    lines = (line - D_80057660) & 0xFFFF;
    if (mode < 0)
        return g_Vcount;
    if (mode == 1)
        return lines;
    VSync_Wait(mode > 0 ? D_80057664 - 1 + mode : D_80057664, mode > 0 ? mode - 1 : 0);
    stat = *D_80057658;
    VSync_Wait(g_Vcount + 1, 1);
    if (stat & 0x400000) {              /* interlaced: also wait until the drawn field changes (bit 31) */
        if ((int)(stat ^ *D_80057658) >= 0)
            do {
            } while (((stat ^ *D_80057658) & 0x80000000) == 0);
    }
    D_80057664 = g_Vcount;
    do {
        D_80057660 = *D_8005765C;
    } while (D_80057660 != *D_8005765C);
    return lines;
}

/* 80040284 v_wait: until g_Vcount reaches target; gives up (message, interrupt handlers reset) after blanks << 15 polls */
void VSync_Wait(int target, int blanks)
{
    volatile int left = blanks << 15;

    while (g_Vcount < target) {
        if (left-- == 0) {
            puts(D_80010F50);
            ChangeClearPAD(0);
            ChangeClearRCnt(3, 0);
            return;
        }
    }
}
