/*
 * pad_irq_handlers.c -- 8004BD90 and 8004BDF8 (Main Executable): the interrupt handler pair that PsyQ_InstallHandlerPair
 * (8004BD18, hamm_stage_cull.c) puts into its four-word block 8008F408 and registers with SysEnqIntRP. Retail
 * decompilation, NEW 2026-12-10, read in a task-owned Ghidra (retail USA SLUS text
 * at 80010000) and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/pad_irq_handlers.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Retail: dead code. Nothing references 8004BD18, so the pair is never installed: the only references to 8004BD90 and
 * 8004BDF8 are the two lui/addiu pairs inside 8004BD18 (reference scan of every retail module: j/jal targets,
 * pointer words, lui pairs). PsyQ LIBAPI code, like its neighbours _patch_pad (8004BEB4) and InitPAD2 (8004BE3C); the
 * two words they read are LIBAPI's hardware pointers, 8005E204 = 1F801040 (the pad/memory-card serial port) and
 * 8005E208 = 1F801070 (I_STAT, I_MASK at +4).
 *   - 8004BDF8 is the pair's test: is the vertical-blank interrupt (bit 0) both enabled in I_MASK and pending in I_STAT?
 *   - 8004BD90 is its handler: clear the serial port's JOY_CTRL (1F80104A) and wait ten counts of a stack counter.
 * Static functions of LIBAPI's object PAD; the SDK does not give their names, so these are ours.
 */
typedef unsigned short u16;
typedef unsigned int u32;

extern volatile u16 *g_LibPadPort;                   /* 8005E204: 1F801040 */
extern volatile u32 *g_LibIrqRegs;                   /* 8005E208: 1F801070 (I_STAT), +1 word I_MASK */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 26 words, 36 bytes shorter;
 * PsyQ library: retail's bytes are those of LIBAPI.LIB, object PAD (library_ledger.csv). */
int PadIrq_ResetJoyCtrl(void)                        /* 8004BD90 */
{
    volatile int wait;

    g_LibPadPort[5] = 0;                             /* +0xA: JOY_CTRL */
    wait = 10;
    while (--wait != -1)
        ;
    return 0;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 8 of 16 words, 12 bytes shorter;
 * PsyQ library: retail's bytes are those of LIBAPI.LIB, object PAD (library_ledger.csv). */
int PadIrq_VblankPending(void)                       /* 8004BDF8 */
{
    if (!(g_LibIrqRegs[1] & 1))                      /* I_MASK: VBLANK not enabled */
        return 0;
    return g_LibIrqRegs[0] & 1;                      /* I_STAT: VBLANK pending */
}
