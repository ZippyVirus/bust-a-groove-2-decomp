/*
 * system_helpers.c -- small memory-card and sound helpers (Main Executable 80023720, 800237BC, 8002D518,
 * 8002D614).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/system_helpers.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Memory card: the BIOS reports the end of a card operation through four events, opened at start-up and
 * kept at 800608F0..800608FC (PsyQ order: I/O done, error, timeout, new card). MemCard_Probe calls these.
 * Sound: reverb depth (mono option aware) and CD-audio reverb, through libsnd / libspu.
 */

typedef short          s16;
typedef int            s32;
typedef unsigned int   u32;
typedef unsigned char  u8;

/* PsyQ's order (Likely) */
extern s32 g_CardEventDone;             /* 800608F0  I/O done */
extern s32 g_CardEventError;            /* 800608F4 */
extern s32 g_CardEventTimeout;          /* 800608F8 */
extern s32 g_CardEventNew;              /* 800608FC  new card */
extern u8  g_SoundMode;                 /* 8005E6B8  1 = mono */

s32  TestEvent(s32 event);                              /* 8004B68C */
void SsUtSetReverbDepth(s16 left, s16 right);           /* 8003C13C */
void SpuSetCommonAttr(void *attr);                      /* 8003915C */

/* ------------------------------------------------------------------------ */
/* 80023720  MemCard_WaitHwEvent                           Confirmed           */
/* Polls the four card events until one has fired; returns its index.       */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 10 of 39 words, 20 bytes shorter. */
s32 MemCard_WaitHwEvent(void)
{
    for (;;) {
        if (TestEvent(g_CardEventDone) == 1)
            return 0;
        if (TestEvent(g_CardEventError) == 1)
            return 1;
        if (TestEvent(g_CardEventTimeout) == 1)
            return 2;
        if (TestEvent(g_CardEventNew) == 1)
            return 3;
    }
}

/* ------------------------------------------------------------------------ */
/* 800237BC  MemCard_ClearHwEvents                         Confirmed           */
/* Testing an event also clears it: drops any stale result before a new
 * card operation.                                                           */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 22 words, 8 bytes shorter. */
void MemCard_ClearHwEvents(void)
{
    TestEvent(g_CardEventDone);
    TestEvent(g_CardEventError);
    TestEvent(g_CardEventTimeout);
    TestEvent(g_CardEventNew);
}

/* ------------------------------------------------------------------------ */
/* 8002D518  Sound_SetReverbDepth                        Confirmed           */
/* In mono both channels get the larger of the two depths.                   */
void Sound_SetReverbDepth(s32 left, s32 right)
{
    s16 l = left, r = right;

    if (g_SoundMode == 1) {
        r = (r < l) ? l : r;
        l = r;
    }
    SsUtSetReverbDepth(l, r);
}

/* ------------------------------------------------------------------------ */
/* 8002D614  Sound_SetCdReverb                           Confirmed           */
/* SpuSetCommonAttr with only SPU_COMMON_CDREV (0x100) set: CD audio goes
 * through the reverb when on == 1.                                          */
typedef struct {
    u32 mask;                           /* +0x00 */
    s16 mvol_l, mvol_r;                 /* +0x04 */
    s16 mvolmode_l, mvolmode_r;         /* +0x08 */
    s16 mvolx_l, mvolx_r;               /* +0x0C */
    s16 cd_vol_l, cd_vol_r;             /* +0x10 */
    s32 cd_reverb;                      /* +0x14 */
    s32 cd_mix;                         /* +0x18 */
    s16 ext_vol_l, ext_vol_r;           /* +0x1C */
    s32 ext_reverb;                     /* +0x20 */
    s32 ext_mix;                        /* +0x24 */
} SpuCommonAttr;

#define SPU_COMMON_CDREV 0x100

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 15 words, 8 bytes shorter. */
void Sound_SetCdReverb(s32 on)
{
    SpuCommonAttr attr;

    if (on == 1)
        attr.cd_reverb = on;
    else
        attr.cd_reverb = 0;
    attr.mask = SPU_COMMON_CDREV;
    SpuSetCommonAttr(&attr);
}
