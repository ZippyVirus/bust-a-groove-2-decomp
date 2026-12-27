/*
 * hamm_stage_cull.c -- PsyQ_InstallHandlerPair at 8004BD18 (main executable).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/hamm_stage_cull.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Retail: nothing in the game calls it (its two callers, FUN_8004BBC8 and FUN_8004BC58, are unreferenced library code
 * too). In a critical section it installs a pair of handlers (PadIrq_ResetJoyCtrl 8004BD90, PadIrq_VblankPending 8004BDF8, pad_irq_handlers.c) into a four-word block at 8008F408
 * (+0 and +0xC cleared), registers the block with FUN_8004BE7C(1, block) and FUN_8004BE6C(1, block), and returns 1.
 * Name Speculative (PsyQ_InstallHandlerPair); the callees are unnamed library routines.
 */
typedef unsigned int u32;

void EnterCriticalSection(void);                     /* 8004B6DC */
void ExitCriticalSection(void);                      /* 8004B6EC */
void FUN_8004BE7C(int mode, u32 *block);             /* 8004BE7C */
void FUN_8004BE6C(int mode, u32 *block);             /* 8004BE6C */
int PadIrq_ResetJoyCtrl(void);                       /* 8004BD90 (pad_irq_handlers.c) */
int PadIrq_VblankPending(void);                      /* 8004BDF8 (pad_irq_handlers.c) */
extern u32 g_LibHandlerBlock[4];                     /* 8008F408 */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 8 of 30 words, 12 bytes shorter;
 * reads as PsyQ library or hand-written assembly, not as output of this compiler. */
int Exe_8004BD18(void)
{
    EnterCriticalSection();
    g_LibHandlerBlock[1] = (u32)PadIrq_ResetJoyCtrl;
    g_LibHandlerBlock[2] = (u32)PadIrq_VblankPending;
    g_LibHandlerBlock[0] = 0;
    g_LibHandlerBlock[3] = 0;
    FUN_8004BE7C(1, g_LibHandlerBlock);
    FUN_8004BE6C(1, g_LibHandlerBlock);
    ExitCriticalSection();
    return 1;
}
