/*
 * timer.c -- the 32-bit profiling timer (Main Executable 80022758, 800227C4, 800227EC, 8002281C).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/timer.py, randomized states). That is behaviour only; the byte-match
 * score is in decomp/main_executable/byte_match.csv.
 *
 * The console's root counter 2 is a 16-bit counter that runs at 1/8 of the processor clock: 33.87 MHz / 8 = 4.23 million
 * counts a second, about 70,500 in one frame. It would overflow in the middle of a frame, so an interrupt handler
 * (Timer_OnOverflow) counts the overflows in g_TimerHigh, which makes up the upper 16 bits.
 * Example: 2 overflows and a counter of 0x1234 read as 0x21234.
 */

typedef int            s32;
typedef unsigned int   u32;

extern volatile s32 g_TimerHigh;        /* 8005FD30 overflows since Timer_Reset; written by the interrupt handler */

s32  OpenEvent(u32 desc, s32 spec, s32 mode, void (*handler)(void));    /* 8004B66C */
s32  EnableEvent(s32 event);            /* 8004B69C */
void EnterCriticalSection(void);        /* 8004B6DC */
void ExitCriticalSection(void);         /* 8004B6EC */
s32  SetRCnt(u32 counter, s32 target, s32 mode);        /* 8004B78C */
s32  GetRCnt(u32 counter);              /* 8004B828 */
s32  StartRCnt(u32 counter);            /* 8004B860 */
s32  ResetRCnt(u32 counter);            /* 8004B8C4 */
void Timer_OnOverflow(void);            /* 8002281C */

#define RCntCNT2   0xF2000002           /* PsyQ: root counter 2 */
#define RCntMdINTR 0x1000               /* interrupt when the target is reached */
#define EvSpINT    0x0002
#define EvMdINTR   0x1000               /* the event calls its handler */

/* ------------------------------------------------------------------------ */
/* 80022758  Timer_Init                                  Confirmed           */
void Timer_Init(void)
{
    EnterCriticalSection();
    EnableEvent(OpenEvent(RCntCNT2, EvSpINT, EvMdINTR, Timer_OnOverflow));
    ExitCriticalSection();
    SetRCnt(RCntCNT2, 0xFFFF, RCntMdINTR);
    StartRCnt(RCntCNT2);
}

/* ------------------------------------------------------------------------ */
/* 800227C4  Timer_Reset                                 Confirmed           */
void Timer_Reset(void)
{
    ResetRCnt(RCntCNT2);
    g_TimerHigh = 0;
}

/* ------------------------------------------------------------------------ */
/* 800227EC  Timer_Get32                                 Confirmed           */
s32 Timer_Get32(void)
{
    s32 low = GetRCnt(RCntCNT2);

    return (g_TimerHigh << 16) + low;
}

/* ------------------------------------------------------------------------ */
/* 8002281C  Timer_OnOverflow                            Confirmed           */
/* The interrupt handler: root counter 2 reached 0xFFFF.                     */
void Timer_OnOverflow(void)
{
    g_TimerHigh++;
}
