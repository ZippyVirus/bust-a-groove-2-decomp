/*
 * libapi_pad_patch.c -- 8004BEB4 and 8004BF2C (Main Executable).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/libapi_pad_patch.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Two PsyQ 4.7 LIBAPI routines of the old pad library (psyq_symbols_USA.csv, Confirmed by signature): _patch_pad
 * 8004BEB4 and _remove_ChgclrPAD 8004BF2C. BAG2 drives its pads with LIBPAD (PadInitDirect), so InitPAD / StartPAD
 * and these two are dead code; both patch the BIOS's B0 kernel table entry 0x5B (GetB0Table = B(57h)) inside a
 * critical section, saving ra in a library global.
 */
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned int u32;

int  EnterCriticalSection(void);                        /* 8004B6DC LIBAPI syscall(1) */
int  ExitCriticalSection(void);                         /* 8004B6EC LIBAPI syscall(2) */
int  FlushCache(void);                                  /* 8004B60C LIBAPI */
extern u32 g_PatchPadRa;                                /* 8008F418 LIBAPI: ra kept across the BIOS calls */
extern u32 g_PadHandlerA;                               /* 8008F420 */
extern u32 g_PadHandlerB;                               /* 8008F424 */
extern u32 g_RemoveChgclrRa;                            /* 8008F428 */

static u8 *GetB0Table(void)                             /* B(57h): t1 = 0x57, call 0xB0 */
{
    u8 *table;
    __asm__ volatile("li $t1, 0x57\n\tli $t2, 0xB0\n\tjalr $t2\n\tnop\n\tmove %0, $v0"
                     : "=r"(table) : : "t1", "t2", "v0", "v1", "a0", "a1", "a2", "a3", "t0", "t3", "t4", "t5",
                       "t6", "t7", "t8", "t9", "ra", "memory");
    return table;
}

/* 8004BEB4 _patch_pad (PsyQ LIBAPI PATCH) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 28 words, 4 bytes shorter;
 * PsyQ library: retail's bytes are those of LIBAPI.LIB, object PATCH (library_ledger.csv). */
void _patch_pad(void)
{
    u32 *p;
    int k;
    g_PatchPadRa = (u32)__builtin_return_address(0);
    EnterCriticalSection();
    p = *(u32 **)(GetB0Table() + 0x16C);
    g_PadHandlerA = (u32)p + 0x884;
    g_PadHandlerB = (u32)p + 0x894;
    for (k = 11; k; k--, p++)
        p[0x594 / 4] = 0;
    FlushCache();
}

/* 8004BF2C _remove_ChgclrPAD (PsyQ LIBAPI CHCLRPAD) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 26 words, 8 bytes shorter;
 * PsyQ library: retail's bytes are those of LIBAPI.LIB, object PATCH (library_ledger.csv). */
void _remove_ChgclrPAD(void)
{
    u32 *p;
    int k;
    g_RemoveChgclrRa = (u32)__builtin_return_address(0);
    EnterCriticalSection();
    p = (u32 *)(*(u8 **)(GetB0Table() + 0x16C) + 0x62C);
    for (k = 9; k; k--)
        *p++ = 0;
    FlushCache();
    ExitCriticalSection();
}
