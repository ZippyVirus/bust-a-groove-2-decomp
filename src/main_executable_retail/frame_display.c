/*
 * frame_display.c -- the main loop and its per-frame display/draw hand-off (Main Executable): Game_Main 8001E840.
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/frame_display.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 * The camera view matrix (Camera_BuildView) is in camera_view.c and the billboard sprites (Sprite3D_DrawFT4 and its
 * siblings) in sprite3d.c. Frame_Begin and the other frame bookkeeping are in frame_core.c.
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef short s16;
typedef int s32;

typedef struct { s16 x, y, w, h; } RECT;
typedef struct { RECT disp, screen; u8 isinter, isrgb24, pad0, pad1; } DISPENV;   /* 20 bytes */
typedef struct { u8 opaque[0x18]; u32 isbg_rgb; u8 rest[0x40]; } DRAWENV;        /* libgpu, 0x5C here */

/* ---- globals ---- */
extern s32 g_FrameParity;               /* 8005E7C8: buffer index 0/1, toggled each frame */
extern u32 *g_DrawOTHead[2];            /* 8005E7D0: OT head handed to DrawOTagEnv (OT + 0x3FFC) */
extern u32 *g_DrawTopHead[2];           /* 8005E698: top table entry 3, linked after OT[-1] */
extern DISPENV g_DispEnv[2];            /* 8005E788: {0,0,512,240} / {0,256,512,240}, screen 0 */
extern DRAWENV g_DrawEnv[2];            /* 8005E6D0: draws into the other buffer */
extern void (*g_StateHandlers[])(void); /* 8004F778: per g_GlobalState (0 boot 8001EBE8, Game Flow states, ...) */
extern s32 g_GlobalState;               /* 8005E7B4 */
extern s32 g_FlowPhase;                 /* 8005E7B8 */
extern s32 g_FlowStep;                  /* 8005E7BC */
extern s32 g_FlowSubStep;               /* 8005E7C0 */
extern s32 g_NoDisplay;                 /* 8005E6A0: set = update without drawing (loads); name Likely */
extern u8 g_Pad[];                      /* 8005FD60 */
extern s32 g_VSyncMode;                 /* 8005E6CC (g_UnknownE6CC): VSync's argument */
extern u32 g_TimeUpdateStart;           /* 8005E690: Timer_Get32 before the state update */
extern u32 g_TimeUpdate;                /* 8005E6B0: the update's duration (the built-in frame timers) */
extern u32 g_TimeFrameStart;            /* 8005E68C */
extern u32 g_TimeFrame;                 /* 8005E6A8 */
extern s32 g_VBlankCount;               /* 8005E7B0 (written by a VSync callback) */
extern s32 g_VBlankLast;                /* 8005E6C8 */
extern s32 g_VBlanksPerFrame;           /* 8005E6BC */
extern s32 g_FrameCount;                /* 8005E6C4 */
extern u32 g_ClearColour;               /* 8005E6B4 (g_UnknownE6B4): DRAWENV isbg | rgb0 word; 1 at boot */
extern u32 *g_ClearColourSlot;          /* 8005E688: &g_DrawEnv[parity].isbg_rgb */
extern s32 g_RandomSeedTail;            /* 8005E7CC -> 8005E6AC each frame (names Speculative) */
extern s32 g_RandomSeedCopy;            /* 8005E6AC */
extern char s_Bust2Bin[];               /* 800102A8 "BUST2.BIN" */

/* PsyQ library and boot helpers (names of the FUN_ ones Speculative: the order is PsyQ's usual boot) */
void FUN_80038268(void);                /* 80038268 */
void FUN_80047C0C(s32 mode);            /* 80047C0C ResetGraph? */
void SetDispMask(s32 on);               /* 80047EF0 */
void FUN_80047D80(s32 level);           /* 80047D80 SetGraphDebug? */
void FUN_80045254(void);                /* 80045254 InitGeom? */
void FUN_8001EEAC(void);                /* 8001EEAC */
void FUN_8004031C(void);                /* 8004031C ResetCallback? */
void FUN_800403AC(void (*cb)(void));    /* 800403AC VSyncCallback? */
void FUN_80047E90(void (*cb)(void));    /* 80047E90 DrawSyncCallback? */
void Callback_8001ED0C(void);           /* 8001ED0C */
void Callback_8001ED54(void);           /* 8001ED54 */
void Timer_Init(void);                  /* 80022758 */
void FUN_80023EE4(void);                /* 80023EE4 */
void Pad_Init(void);                    /* 80022838 Confirmed (pad_vibration.c) */
void FUN_8002CA9C(void);                /* 8002CA9C */
void Xa_Init(void);                     /* 8003564C */
void FUN_8002CACC(void);                /* 8002CACC */
void FUN_8001EDAC(void);                /* 8001EDAC */
void Archive_OpenToc(const char *name); /* 8001F454 */
void FUN_8001F8F0(void);                /* 8001F8F0 */
void Pad_Read(u8 *pad);                 /* 80022940 */
u32 Timer_Get32(void);                  /* 800227EC */
void VSync(s32 mode);                   /* 8004010C */
void Pad_SetVibration(s32 a, s32 b, s32 c);   /* 80022BE4 */
void Timer_Reset(void);                 /* 800227C4 */
void PutDispEnv(const DISPENV *env);    /* 800487B8: libgpu (debug string) */
void DrawOTagEnv(u32 *ot, DRAWENV *env);/* 800486AC: libgpu (debug string) */
void PutDrawEnv(DRAWENV *env);          /* 800485EC: libgpu (debug string) */
s32 rand(void);                         /* 8004B5DC */
s32 FUN_80047F88(s32 mode);             /* 80047F88: > 0 while the GPU is still busy (DrawSync(1)?) */

/* 8001E840 Game_Main (frame 0x38; never returns). Boot: the PsyQ graphics/geometry/callback set-up, timers, the
 * sound and XA set-up, BUST2.BIN's table of contents. Then per frame (parity p toggled first):
 *   no display (g_NoDisplay): pad, the state update, its time, both heads of p cleared, VSync;
 *   display: link the OT just finished (buffer p ^ 1) to its top table (OT[-1] -> top entry 3), stop the rumble,
 *     VSync, frame bookkeeping, show buffer p (PutDispEnv) and draw p ^ 1's OT into it (DrawOTagEnv, or just
 *     PutDrawEnv when there is none), clear p's heads, pad, the state update (which builds buffer p's OT), the
 *     update and frame times, then rand() until the GPU is idle (the random stream advances with the wait). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 120 of 234 words, 8 bytes shorter. */
void Game_Main(void)
{
    FUN_80038268();
    FUN_80047C0C(0);
    SetDispMask(0);
    FUN_80047D80(0);
    FUN_80045254();
    FUN_8001EEAC();
    FUN_8004031C();
    FUN_800403AC(Callback_8001ED0C);
    FUN_80047E90(Callback_8001ED54);
    Timer_Init();
    FUN_80023EE4();
    Pad_Init();
    FUN_8002CA9C();
    Xa_Init();
    FUN_8002CACC();
    FUN_8001EDAC();
    Archive_OpenToc(s_Bust2Bin);
    FUN_8001F8F0();
    g_FlowPhase = 0;
    g_FrameParity = 0;
    g_GlobalState = 0;
    g_FlowStep = 0;
    g_FlowSubStep = 0;
    for (;;) {
        s32 p = (g_FrameParity + 1) & 1;

        g_FrameParity = p;
        if (g_NoDisplay != 0) {                                     /* 8001E968 */
            s32 mode, q;

            Pad_Read(g_Pad);
            g_TimeUpdateStart = Timer_Get32();
            g_StateHandlers[g_GlobalState]();
            g_TimeUpdate = Timer_Get32() - g_TimeUpdateStart;
            mode = g_VSyncMode;
            q = g_FrameParity;
            g_DrawOTHead[q] = 0;
            g_DrawTopHead[q] = 0;
            VSync(mode);
            continue;
        }
        {                                                           /* 8001E9E4: link the finished OT's top table */
            s32 q = p ^ 1;
            u32 *top = g_DrawTopHead[q];

            if (top != 0 && g_DrawOTHead[q] != 0)
                g_DrawOTHead[q][-0x1000] = (u32)top & 0xFFFFFF;
        }
        Pad_SetVibration(0, 0, 0);
        VSync(g_VSyncMode);
        Timer_Reset();
        {
            s32 now = g_VBlankCount, last = g_VBlankLast, count = g_FrameCount;

            g_VBlanksPerFrame = now - last;
            g_VBlankLast = g_VBlankCount;
            g_FrameCount = count + 1;
        }
        g_TimeFrameStart = Timer_Get32();
        {
            s32 par = g_FrameParity;
            u32 *slot = &g_DrawEnv[par].isbg_rgb;

            g_ClearColourSlot = slot;
            *slot = g_ClearColour;
            PutDispEnv(&g_DispEnv[par]);                            /* 8001EAC8 */
        }
        {
            s32 par = g_FrameParity;
            u32 *ot = g_DrawOTHead[(par + 1) & 1];

            if (ot != 0)
                DrawOTagEnv(ot, &g_DrawEnv[par]);
            else
                PutDrawEnv(&g_DrawEnv[par]);
        }
        {
            s32 par = g_FrameParity;

            g_DrawOTHead[par] = 0;
            g_DrawTopHead[par] = 0;
        }
        Pad_Read(g_Pad);
        g_TimeUpdateStart = Timer_Get32();
        g_StateHandlers[g_GlobalState]();
        g_TimeUpdate = Timer_Get32() - g_TimeUpdateStart;
        g_TimeFrame = Timer_Get32() - g_TimeFrameStart;
        do
            rand();
        while (FUN_80047F88(1) > 0);
        g_RandomSeedCopy = g_RandomSeedTail;
    }
}
