/*
 * display_boot.c -- the boot state, the two frame callbacks and the double-buffered display (Main Executable 8001EBE8,
 * 8001ED0C, 8001ED54, 8001ED78, 8001EDAC, 8001EEAC).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/display_boot.py, randomized states). That is behaviour only; the byte-match
 * score is in decomp/main_executable/byte_match.csv.
 *
 * Double buffering. The picture is 512 x 240. While the TV shows one buffer, the GPU draws into the other one, 256 lines
 * further down in video memory; Game_Main swaps them every frame:
 *     buffer 0: shows lines 0..239,   draws into lines 256..495
 *     buffer 1: shows lines 256..495, draws into lines 0..239
 */

typedef unsigned char  u8;
typedef unsigned short u16;
typedef short          s16;
typedef signed char    s8;
typedef int            s32;
typedef unsigned int   u32;

typedef struct { s16 x, y, w, h; } RECT;
typedef struct { RECT disp, screen; u8 isinter, isrgb24, pad0, pad1; } DISPENV;     /* PsyQ libgpu, 0x14 bytes */
typedef struct {                        /* PsyQ libgpu, 0x5C bytes */
    RECT clip;                          /* +0x00 */
    s16 ofs[2];                         /* +0x08 */
    RECT tw;                            /* +0x0C */
    u16 tpage;                          /* +0x14 */
    u8 dtd, dfe;                        /* +0x16 dithering, drawing into the shown area */
    s32 isbg_rgb;                       /* +0x18 clear the background (byte 0) to this colour (bytes 1..3) */
    u8 rest[0x40];
} DRAWENV;

extern s32 g_FrameCount;                /* 8005E6C4 */
extern volatile s32 g_VblankCount;               /* 8005E7B0  +1 per vertical blank; Game_Main clears it every frame */
extern s32 g_VSyncInterval;             /* 8005E6CC  Game_Main's argument to VSync */
extern s32 g_VBlanksPerFrame;           /* 8005E6BC */
extern s32 g_VBlankLast;                /* 8005E6C8 */
extern s32 g_DrawClearBackground;       /* 8005E6B4  both draw buffers' isbg_rgb: 1 = clear to black */
extern u8  g_SoundMode;                 /* 8005E6B8  1 = mono */
extern u8  g_8005E6C0;                  /* 8005E6C0  Unknown: cleared here */
extern u8  g_TextSetIndex;              /* 8005E6A6 */
extern s16 g_GameType;                  /* 8005E6A4 */
extern u32 *g_DrawOTHead[2];            /* 8005E7D0 */
extern u32 *g_DrawTopHead[2];           /* 8005E698 */
extern s8  g_DemoLastPick;              /* 8005F7CC  -1 = no attract demo yet */
extern s32 g_GlobalState;               /* 8005E7B4 */
extern s32 g_FlowPhase;                 /* 8005E7B8 */
extern volatile s32 g_XaClock;                   /* 8008A354  60 per second */
extern u32 g_DrawDoneTime;              /* 8005E7CC  Timer_Get32 when the GPU finished the frame */
extern DISPENV g_DispEnv[2];            /* 8005E788 */
extern DRAWENV g_DrawEnv[2];            /* 8005E6D0 */
extern u8  g_PadMatch[];                /* 80060700  the match's pad records (pad_read.c) */
extern u8  g_LoadBuffer[];              /* 8009D7B0  a load buffer in the Game Flow area */

void Sound_CloseBanksFrom(s32 bank);    /* 8002CE88 */
s32  Archive_LoadEntry(s32 entry, void *dst);           /* 8001F6C0 */
s32  IsDfsMagic(void *data);            /* 8001F86C */
u32  Archive_GetChild(u8 *archive, s32 index, u8 **child);      /* 8001F8CC */
s32  Sound_OpenBankGroup(u8 *group, s32 n);             /* 8002CDF4 */
void Frame_ResetGraphics(void);         /* 8002CA20 */
void Pad_Read(void *records);           /* 80022940 */
void PadHistory_Record(void);           /* 800229FC */
u32  Timer_Get32(void);                 /* 800227EC */
DISPENV *SetDefDispEnv(DISPENV *env, s32 x, s32 y, s32 w, s32 h);       /* 8004ACBC */
DRAWENV *SetDefDrawEnv(DRAWENV *env, s32 x, s32 y, s32 w, s32 h);       /* 8004ABFC */
DISPENV *PutDispEnv(DISPENV *env);      /* 800487B8 */
DRAWENV *PutDrawEnv(DRAWENV *env);      /* 800485EC */
void SetDispMask(s32 on);               /* 80047EF0 */
s32  ClearImage(RECT *rect, u8 r, u8 g, u8 b);          /* 8004810C */
s32  DrawSync(s32 mode);                /* 80047F88 */

/* ------------------------------------------------------------------------ */
/* 8001EBE8  Game_ResetToBoot                            Confirmed           */
/* g_StateHandlers[0]. Clears the session's variables and loads the sound
 * banks that stay in memory: archive entry 1, a package whose children 0
 * and 1 are bank groups, read again until its magic is right. Then state 1. */
void Game_ResetToBoot(void)
{
    u8 *group;

    g_FrameCount = 0;
    g_VblankCount = 0;
    g_VSyncInterval = 0;
    g_VBlankLast = 0;
    g_VBlanksPerFrame = 0;
    g_DrawClearBackground = 1;
    g_SoundMode = 0;
    g_8005E6C0 = 0;
    g_TextSetIndex = 0;
    g_GameType = 0;
    g_DemoLastPick = -1;
    g_DrawOTHead[0] = 0;
    g_DrawOTHead[1] = 0;
    g_DrawTopHead[0] = 0;
    g_DrawTopHead[1] = 0;
    Sound_CloseBanksFrom(0);
    do {
        Archive_LoadEntry(1, g_LoadBuffer);
    } while (IsDfsMagic(g_LoadBuffer) == 0);
    Archive_GetChild(g_LoadBuffer, 0, &group);
    Sound_OpenBankGroup(group, 0);
    Archive_GetChild(g_LoadBuffer, 1, &group);
    Sound_OpenBankGroup(group, 0);
    g_GlobalState = 1;
    g_FlowPhase = 0;
    Frame_ResetGraphics();
}

/* ------------------------------------------------------------------------ */
/* 8001ED0C  Game_VSyncCallback                          Confirmed           */
/* Runs at every vertical blank (Game_Main installs it with VSyncCallback):
 * the pads are read 60 times a second, whatever the game's frame rate is.   */
void Game_VSyncCallback(void)
{
    Pad_Read(g_PadMatch);
    PadHistory_Record();
    g_VblankCount++;
    g_XaClock++;
}

/* ------------------------------------------------------------------------ */
/* 8001ED54  Game_DrawSyncCallback                       Confirmed           */
/* Runs when the GPU has finished drawing (DrawSyncCallback).                */
void Game_DrawSyncCallback(void)
{
    g_DrawDoneTime = Timer_Get32();
}

/* ------------------------------------------------------------------------ */
/* 8001ED78  Display_SetSize                             Confirmed           */
void Display_SetSize(s32 w, s32 h)
{
    g_DispEnv[0].disp.w = w;
    g_DispEnv[0].disp.h = h;
    g_DispEnv[1].disp.w = w;
    g_DispEnv[1].disp.h = h;
    g_DrawEnv[0].clip.w = w;
    g_DrawEnv[0].clip.h = h;
    g_DrawEnv[1].clip.w = w;
    g_DrawEnv[1].clip.h = h;
}

/* ------------------------------------------------------------------------ */
/* 8001EDAC  Display_Init                                Confirmed           */
/* The two buffers described at the top. Drawing into the shown area is allowed
 * (dfe), the rest is as the library sets it; then buffer 0 is shown.
 * `on` is used once: a second use would keep the 1 in a saved register.     */
void Display_Init(void)
{
    DISPENV *disp;
    DRAWENV *draw;
    u8 on = 1;

    SetDefDispEnv(&g_DispEnv[0], 0, 0, 512, 240);
    g_DispEnv[0].isrgb24 = 0;
    g_DispEnv[0].isinter = 0;
    SetDefDrawEnv(&g_DrawEnv[0], 0, 256, 512, 240);
    g_DrawEnv[0].dfe = on;
    disp = &g_DispEnv[1];
    SetDefDispEnv(disp, 0, 256, 512, 240);
    disp->isrgb24 = 0;
    disp->isinter = 0;
    draw = &g_DrawEnv[1];
    SetDefDrawEnv(draw, 0, 0, 512, 240);
    draw->dfe = 1;
    g_DrawEnv[0].isbg_rgb = g_DrawClearBackground;
    g_DrawEnv[1].isbg_rgb = g_DrawClearBackground;
    PutDispEnv(&g_DispEnv[0]);
    PutDrawEnv(&g_DrawEnv[0]);
    SetDispMask(1);
}

/* ------------------------------------------------------------------------ */
/* 8001EEAC  Vram_ClearAll                               Confirmed           */
/* Clears all of the 1024 x 512 video memory to black and waits for it.      */
void Vram_ClearAll(void)
{
    RECT rect;

    rect.x = 0;
    rect.y = 0;
    rect.w = 1024;
    rect.h = 512;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
}
