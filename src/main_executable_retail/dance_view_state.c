/*
 * dance_view_state.c -- Dance View as one of the game's global states: DanceViewState_Update 80034FC8 (state 25) and
 * DanceViewState_Enter 800354EC (state 24). Names Likely.
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/dance_view_state.py, randomized states).
 *
 * In Dance View the player watches one dancer without a match. The scene itself is the Dance View overlay
 * (src/dance_view_retail); this file loads what it needs, keeps it running, and draws the pause menu over it. Loading is spread
 * over many frames, one step a frame, so that the "now loading" picture keeps moving:
 *
 *   step 1: Scene_LoadStep until it returns 0 (dancer and stage)
 *   step 2: Fever_LoadStep until it returns 0 (the Fever Time moves), then DanceView_Start
 *   step 0: the scene runs; START opens the menu, QUIT goes back to the menus
 *
 * The pause menu is the same drawing as RetryMenu_Draw in a match, with CANCEL in place of RETRY.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;

typedef struct Pad { u16 held, pressed, unk_04, unk_06; } Pad;
typedef struct { u8 unk_00[14], u, v, unk_10[4]; u16 clut, tpage; u8 unk_18[24]; } TimSprite;       /* 0x30 */

void Frame_Begin(void);                                 /* 8002C7F0 */
void Frame_ResetGraphics(void);                         /* 8002CA20 */
void Frame_EndCleanup(void);                            /* 8002C9CC */
void Display_SetSize(int width, int height);            /* 8001ED78 */
void Sound_UpdateVoiceSlots(void);                      /* 8002CFCC */
void Sound_CloseBanksFrom(int bank);                    /* 8002CE88 */
int  Sfx_Play(int id, int volL, int volR, int pitch);   /* 8002D230 */
void Xa_Stop(void);                                     /* 800356F8 */
void Xa_StopNow(void);                                  /* 800358C8 */
int  Scene_LoadStep(int step);                          /* 80033324: 0 = finished */
int  Fever_LoadStep(int step);                          /* 800313EC: 0 = finished */
int  Pad_ReadPressedCheckConnected(u32 *pressed);       /* 80035554: 0 = a controller is missing */
int  Font_TextWidth(const char *text, int font);        /* 8001FD40 */
int  Font_DrawText(int r, int g, int b, int x, int y, int style, int a6, int font, const char *text);  /* 8001F970 */
void PolyFT4_DrawScaledCentered_Exe(int r, int g, int b, int cx, int cy, u8 u, u8 v, u16 clut, int w, int h, u16 tpage, int scale, int semi, u32 *ot);   /* 8002D68C */
void DanceView_UpdateScene(void);                       /* 8008FAC4 Dance View overlay */
void DanceView_Init(void);                              /* 80091C30 Dance View overlay */
void DanceView_Start(void);                             /* 80091D5C Dance View overlay */

extern u8  g_DanceViewLoad;             /* 8008A320: 1, 2 loading, 0 running */
extern u8  g_PauseMenuChoice;           /* 8008A321: 0 CANCEL, 1 QUIT */
extern u8  g_PauseMenuOpen;             /* 8008A322: 0 closed, 1 open, 2 leave */
extern u8  g_FeverMode;                 /* 8005FBB0: 1 or 2 */
extern s8  g_ActiveSide;                /* 8005FBB8 */
extern u8 *g_Actors[2][2];              /* 80060E30: {dancer, companion} per side */
extern u8 *g_DancerEnd[2];              /* 80060E40: first free byte behind each side's dancer */
extern u8 *g_FeverActor;                /* 8008A31C: Fever_LoadStep gives the moves to this dancer ... */
extern u8 *g_SceneCursor;               /* 8008A30C: ... and loads them to this place */
extern Pad g_Pad[2];                    /* 8005FD60 */
extern u8  g_PauseMenuStyles[2];        /* 80056B74: text style of the chosen line and of the other one */
extern TimSprite g_HudSprites[];        /* 80055FCC */
extern u32 *g_OrderingTableTop;         /* 8006EE74 */
extern int g_GlobalState;               /* 8005E7B4 */
extern int g_UnknownE6B4;               /* 8005E6B4 */
extern int g_VSyncInterval;             /* 8005E6CC: 2 = 30 pictures a second */
extern int g_NextState;                 /* 80060CC0 */
extern u8  g_NextOverlayMode;           /* 80060CC4 */
extern u8  g_StageFreeze;               /* 8005FC07 */
extern const char g_TextCancel[];       /* 80010DDC "CANCEL" */
extern const char g_TextQuit[];         /* 80010DE4 "QUIT" */
extern const char g_TextController[];   /* 80010DEC "CONTROLLER" */
extern const char g_TextRemoved[];      /* 80010DF8 "REMOVED" */

#define PAD_START  0x0800
#define PAD_CROSS  0x0040
#define PAD_UP     0x1000
#define PAD_DOWN   0x4000
#define DRAW_CENTRED(text, y, style)                                                                            \
    Font_DrawText(0x80, 0x80, 0x80, (s16)((0x200 - Font_TextWidth(text, 1)) / 2), y, style, 0, 1, text)
/* the plate behind the menu: a picture of 88 x 32 texels, tinted and half transparent */
#define DRAW_PLATE(r, g, b, y, scale)                                                                           \
    PolyFT4_DrawScaledCentered_Exe(r, g, b, 0x100, y, g_HudSprites[0].u, g_HudSprites[0].v + 0xC0,              \
                                   g_HudSprites[4].clut + 0x80, 88, 32, g_HudSprites[0].tpage, scale, 1,        \
                                   g_OrderingTableTop + 1)

/* 80034FC8, Likely */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 324 of 329 words, same size;
 * open: v0 and v1 are swapped where g_PauseMenuOpen is read (five instructions). */
void DanceViewState_Update(void)
{
    u16 pressed;
    u32 unused[4];              /* retail keeps 16 bytes of stack here that nothing uses */
    u32 both;
    int connected;
    u8 before;

    Frame_Begin();
    Sound_UpdateVoiceSlots();
    switch (g_DanceViewLoad) {
    case 1:
        if (Scene_LoadStep(1))
            return;
        g_FeverMode = 1;
        g_FeverActor = g_Actors[g_ActiveSide][0];
        g_SceneCursor = g_DancerEnd[(s8)(g_ActiveSide ^ 1)];
        Fever_LoadStep(0);
        g_DanceViewLoad = 2;
        return;
    case 2:
        if (Fever_LoadStep(1))
            return;
        DanceView_Start();
        g_DanceViewLoad = 0;
        return;
    }

    DanceView_UpdateScene();
    if (g_PauseMenuOpen == 1) {
        pressed = g_Pad[g_ActiveSide].pressed;
        before = g_PauseMenuChoice;
        if ((pressed & (PAD_UP | PAD_DOWN)) != (PAD_UP | PAD_DOWN)) {
            if (pressed & PAD_UP)
                g_PauseMenuChoice = 0;
            else if (pressed & PAD_DOWN)
                g_PauseMenuChoice = 1;
        }
        if (before != g_PauseMenuChoice)
            Sfx_Play(0x18, -1, -1, -1);
        connected = Pad_ReadPressedCheckConnected(&both);
        DRAW_CENTRED(g_TextCancel, 107, g_PauseMenuStyles[g_PauseMenuChoice ^ 1]);
        DRAW_CENTRED(g_TextQuit, 123, g_PauseMenuStyles[g_PauseMenuChoice]);
        if (connected == 0) {
            DRAW_CENTRED(g_TextController, 142, 6);
            DRAW_CENTRED(g_TextRemoved, 154, 6);
            DRAW_PLATE(0, 20, 143, 135, 0x2300);
        } else {
            DRAW_PLATE(0, 168, 175, 120, 0x1400);
        }
        if (pressed & (PAD_START | PAD_CROSS)) {
            if (g_PauseMenuChoice == 0) {
                Sfx_Play(0x17, -1, -1, -1);
                g_PauseMenuOpen = 0;
            } else {
                g_PauseMenuOpen = 2;
            }
        }
    } else if (g_PauseMenuOpen == 0) {
        if (g_Pad[g_ActiveSide].pressed & PAD_START) {
            Sfx_Play(0x10B, -1, -1, -1);
            g_PauseMenuChoice = 0;
            g_PauseMenuOpen = 1;
        }
    }
    if (g_PauseMenuOpen >= 2) {                 /* QUIT: load the menus' overlay (state 33), then state 6 */
        Xa_StopNow();
        Sound_CloseBanksFrom(2);
        Sfx_Play(0x17, -1, -1, -1);
        g_UnknownE6B4 = 1;
        g_GlobalState = 33;
        g_NextOverlayMode = 4;
        g_NextState = 6;
        Frame_EndCleanup();
    }
}

/* 800354EC, Likely */
void DanceViewState_Enter(void)
{
    g_VSyncInterval = 2;
    Frame_ResetGraphics();
    Display_SetSize(0x200, 0xF0);
    Xa_Stop();
    DanceView_Init();
    g_DanceViewLoad = 1;
    g_GlobalState = 25;
    g_PauseMenuOpen = 0;
    g_StageFreeze = 0;
}
