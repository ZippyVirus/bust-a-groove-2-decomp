/*
 * attract_demo.c -- the attract demo (Main Executable 8001DFE8, 8001E484, 8001E64C, 8001E70C, 8001E7B4).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/attract_demo.py, randomized states). That is behaviour only; the
 * byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Left alone on the title screen, the game plays a CPU-against-CPU match with two random characters and a blinking caption,
 * until START is pressed or about a minute has passed. Global state 0xB runs Attract_Update each frame; the Game Flow
 * overlay with the match routines is loaded.
 *
 * Phases (g_FlowPhase):
 *   0  set up. g_FlowStep: 0 stop the sound, 1 load the shared archive and start loading the scene, 2 wait for the scene,
 *      3 bind the dancers and start the match.
 *   1  play.
 *   2  leave: START goes on to state 6, the time-out to state 0x1C, both through the overlay loader (state 0x21, mode 4).
 *
 * Characters. Player 1 is entry rand() % 10 of a table of ten. Player 2 must differ from player 2 of the previous demo, whose
 * index p was kept: draw n = rand() % 9 and add 1 if n >= p. That skips p and keeps the other nine equally likely.
 * Example with p = 4: n = 3 gives 3, n = 4 gives 5, n = 8 gives 9. Player 2's character is also the stage. Columbo (12)
 * shares Shorty's stage (5), so he counts as Shorty when the two are compared; a mirror match gets the other costume.
 *
 * Time is counted in vertical blanks: g_FrameStep says how many passed in this game frame. 0xE10 = 3600 of them are 60 s at
 * 60 Hz. The caption shows in the second half of every 60, so it blinks once a second.
 */

typedef unsigned char  u8;
typedef signed char    s8;
typedef unsigned short u16;
typedef short          s16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct PadState {               /* 8 bytes */
    u16 held, pressed, repeat, released;
} PadState;

typedef struct MatchSide {              /* 0x24 bytes; only the fields set here */
    u8 unk00[0x18];
    s16 unk18;                          /* +0x18 Unknown meaning: 0x6A */
    s16 unk1A;
    s32 unk1C;                          /* +0x1C Unknown meaning: 0xF8000000 */
    s16 unk20;                          /* +0x20 */
    s16 unk22;
} MatchSide;

extern u8 g_DemoCharacters[10];         /* 8004F76C */
extern u8 g_StageMixLevel[];            /* 800527C0 */
extern const char **g_TextSets[];       /* 80052B3C per language: -> the caption */
extern MatchSide g_MatchSides[2];       /* 8005E2E8 */
extern u32 g_DemoTicks;                 /* 8005E678 */
extern u32 g_DemoExitTicks;             /* 8005E67C */
extern u8 g_DemoEnd;                    /* 8005E680 1 = time-out, 2 = START */
extern s16 g_GameType;                  /* 8005E6A4 */
extern u8 g_TextSetIndex;               /* 8005E6A6 */
extern s32 g_DrawClearBackground;       /* 8005E6B4 */
extern s32 g_VSyncInterval;             /* 8005E6CC */
extern s32 g_GlobalState;               /* 8005E7B4 */
extern s32 g_FlowPhase;                 /* 8005E7B8 */
extern s32 g_FlowStep;                  /* 8005E7BC */
extern s32 g_FlowSubStep;               /* 8005E7C0 */
extern s32 g_XaWaitStart;               /* 8005F7C4 */
extern u8 g_MatchMusicStarted;          /* 8005F7C8 */
extern s8 g_DemoLastPick;               /* 8005F7CC */
extern u8 g_CpuLevel;                   /* 8005FB51 */
extern s16 g_StageId;                   /* 8005FB56 */
extern u8 g_PlayerCostume[2];           /* 8005FB58 */
extern u8 g_StagesCleared;              /* 8005FB61 */
extern s32 g_PlayerCharacter[2];        /* 8005FB90 */
extern s8 g_ActiveSide;                 /* 8005FBB8 */
extern u8 g_PlayerCommandMode[2];       /* 8005FBBC */
extern PadState g_Pad[2];               /* 8005FD60 */
extern s32 g_NextState;                 /* 80060CC0 */
extern u8 g_NextOverlayMode;            /* 80060CC4 */
extern u8 g_SideAnimCtrl[4][0x4C];      /* 80060CC8 */
extern u8 *g_DancerObjects[4];          /* 80060E30 */
extern s32 g_MatchTimer;                /* 8006EE78 */
extern s32 g_FrameStep;                 /* 8006EE8C */
extern u8 *g_StageObject;               /* 8008A2C8 */
extern void *g_StageHeapBase;           /* 8008A304 */
extern u8 g_SceneStageId;               /* 8008A308 */
extern void *g_SceneBufP1;              /* 8008A310 */
extern void *g_SceneBufP2;              /* 8008A314 */
extern u8 g_SceneCharP1;                /* 8008A318 character + 0x20 for the second costume */
extern u8 g_SceneCharP2;                /* 8008A319 */
extern u8 g_StageCameraData[];          /* 8009F3C0 */
extern u8 g_SharedArchiveBuf[];         /* 800DDF88 */
extern u8 g_SceneLoadBuf[];             /* 800DDF98 */
extern u8 g_P2ModelArea[];              /* 80155234 */

void Camera_InitMatch(void);            /* 80013E50 */
void Match_LoadSharedArchive(void *a, void *b);         /* 8001DFAC */
s32  Font_DrawText(s32 r, s32 g, s32 b, s16 x, s16 y, u16 palette, s32 semi, s16 font, const char *text);  /* 8001F970 */
s32  Font_TextWidth(const char *text, s32 font);        /* 8001FD40 */
void Actor_BindData(void *ctrl, u8 *actor);             /* 80029088 */
void Frame_Begin(void);                 /* 8002C7F0 */
void Frame_EndCleanup(void);            /* 8002C9CC */
void Frame_ResetGraphics(void);         /* 8002CA20 */
void Sound_CloseBanksFrom(s32 bank);    /* 8002CE88 */
void Sfx_StopAll(void);                 /* 8002CF88 */
void Sound_UpdateVoiceSlots(void);      /* 8002CFCC */
s32  Sound_SetReverb(s32 mode, s32 left, s32 right);    /* 8002D494 returns the mode, or -1; the result is ignored */
void Sound_SetMixLevel(s32 left, s32 right);            /* 8002D574 */
s32  Scene_LoadStep(s32 poll);          /* 80033324 */
void Xa_Stop(void);                     /* 800356F8 */
void Xa_StopNow(void);                  /* 800358C8 */
void Xa_ApplyCdMixVolume(s32 volume);   /* 800359A0 */
void Xa_RequestFade(s32 speed);         /* 80035A80 */
void Xa_Update(s32 wait);               /* 80035AA8 */
s32  rand(void);                        /* 8004B5DC */
void Hud_ResetMatchState(void);         /* 80093954 */
void LoopSfx_StartPair(void);           /* 800976E4 */
void LoopSfx_UpdateFade(void);          /* 80097834 */
void Match_ResetState(void);            /* 80099748 */
void Chart_Load(s32 stage);             /* 8009999C */
void Match_UpdateFrame(void);           /* 8009A058 */

#define DRAW_CAPTION(palette)                                                                                              \
    Font_DrawText(0x80, 0x80, 0x80, (0x200 - Font_TextWidth(*g_TextSets[g_TextSetIndex], 1)) >> 1, 100, palette, 0, 1,     \
                  *g_TextSets[g_TextSetIndex])

/* ------------------------------------------------------------------------ */
/* 8001DFE8  Attract_Setup                               Confirmed           */
void Attract_Setup(void)
{
    s32 n;

    if (g_FlowSubStep == 0) {
        u32 r = rand();

        g_PlayerCharacter[g_ActiveSide] = g_DemoCharacters[r % 10];
        g_PlayerCostume[g_ActiveSide] = 0;
        g_PlayerCommandMode[g_ActiveSide] = 0;
        if (g_DemoLastPick <= 0) {
            n = (u32)rand() % 10;
        } else {
            n = (u32)rand() % 9;
            if (n >= g_DemoLastPick)
                n++;
        }
        g_DemoLastPick = n;
        g_StageId = g_DemoCharacters[n];
        g_PlayerCharacter[(g_ActiveSide + 1) & 1] = g_StageId;
        n = g_PlayerCharacter[g_ActiveSide];
        if (n == 12)
            n = 5;
        if (n == g_StageId)
            g_PlayerCostume[(g_ActiveSide + 1) & 1] = (g_PlayerCostume[g_ActiveSide] + 1) & 1;
        else
            g_PlayerCostume[(g_ActiveSide + 1) & 1] = 0;
        g_PlayerCommandMode[(g_ActiveSide + 1) & 1] = 0;
        g_FlowSubStep = 1;
    }
    switch (g_FlowStep) {
    case 0:
        Hud_ResetMatchState();
        Xa_Stop();
        g_XaWaitStart = 1;
        Sfx_StopAll();
        g_FlowStep = 1;
        /* fall through */
    case 1:
        Frame_ResetGraphics();
        Match_LoadSharedArchive(g_SharedArchiveBuf, g_SceneLoadBuf);
        n = g_PlayerCharacter[0];
        if (g_PlayerCostume[0] == 1)
            n += 0x20;
        g_SceneCharP1 = n;
        n = g_PlayerCharacter[1];
        if (g_PlayerCostume[1] == 1)
            n += 0x20;
        g_SceneCharP2 = n;
        g_SceneBufP1 = g_SceneLoadBuf;
        g_SceneBufP2 = g_P2ModelArea;
        g_StageHeapBase = g_StageCameraData;
        g_SceneStageId = g_StageId;
        Scene_LoadStep(0);
        g_FlowStep = 2;
        /* fall through */
    case 2:
        if (Scene_LoadStep(1) == 0)
            g_FlowStep = 3;
        break;
    case 3:
        g_MatchTimer = 0;
        g_MatchMusicStarted = 0;
        g_VSyncInterval = 0;
        Camera_InitMatch();
        Actor_BindData(g_SideAnimCtrl[0], g_DancerObjects[0]);
        Actor_BindData(g_SideAnimCtrl[2], g_DancerObjects[2]);
        Actor_BindData(g_SideAnimCtrl[1], g_DancerObjects[1]);
        Actor_BindData(g_SideAnimCtrl[3], g_DancerObjects[3]);
        Chart_Load(g_StageObject[0]);
        g_MatchSides[0].unk18 = 0x6A;
        g_MatchSides[0].unk1C = 0xF8000000;
        g_MatchSides[0].unk20 = 0;
        g_MatchSides[1].unk18 = 0x6A;
        g_MatchSides[1].unk1C = 0xF8000000;
        g_MatchSides[1].unk20 = 0;
        Match_ResetState();
        Sound_SetMixLevel(g_StageMixLevel[g_StageId], g_StageMixLevel[g_StageId]);
        LoopSfx_StartPair();
        g_FlowPhase = 1;
        g_FlowStep = 0;
        g_FlowSubStep = 0;
        g_DemoTicks = 0;
        g_DemoExitTicks = 0;
        break;
    }
    DRAW_CAPTION(7);
}

/* ------------------------------------------------------------------------ */
/* 8001E484  Attract_Play                                Confirmed           */
/* The music fades on START or after 60 s; 8 blanks later the demo leaves.   */
void Attract_Play(void)
{
    u32 pressed;
    s32 blink;

    Match_UpdateFrame();
    if (g_MatchMusicStarted == 0)
        return;
    if (g_DemoEnd != 0) {
        g_DemoExitTicks += g_FrameStep;
        if (g_DemoExitTicks >= 8)
            g_FlowPhase = 2;
    }
    pressed = g_Pad[0].pressed | g_Pad[1].pressed;
    if (g_DemoEnd == 0) {
        if (pressed & 0x800) {
            Xa_RequestFade(7);
            g_DemoEnd = 2;
        }
        if (g_DemoEnd == 0 && g_DemoTicks >= 0xE10) {
            Xa_RequestFade(7);
            g_DemoEnd = 1;
        }
    }
    blink = g_DemoTicks % 60;
    if (blink >= 30)
        DRAW_CAPTION(20);
    g_DemoTicks += g_FrameStep;
}

/* ------------------------------------------------------------------------ */
/* 8001E64C  Attract_Exit                                Confirmed           */
void Attract_Exit(void)
{
    Frame_EndCleanup();
    Xa_ApplyCdMixVolume(0);
    Xa_StopNow();
    Sfx_StopAll();
    Sound_SetMixLevel(0, 0);
    Sound_CloseBanksFrom(2);
    g_DrawClearBackground = 1;
    if (g_DemoEnd != 2) {
        g_GlobalState = 0x21;
        g_NextOverlayMode = 4;
        g_NextState = 0x1C;
    } else {
        g_GlobalState = 0x21;
        g_NextOverlayMode = 4;
        g_NextState = 6;
    }
    g_FlowPhase = 0;
    g_FlowStep = 0;
    g_FlowSubStep = 0;
}

/* ------------------------------------------------------------------------ */
/* 8001E70C  Attract_Update                              Confirmed           */
void Attract_Update(void)
{
    Xa_Update(g_XaWaitStart);
    Sound_UpdateVoiceSlots();
    Frame_Begin();
    LoopSfx_UpdateFade();
    switch (g_FlowPhase) {
    case 0:
        Attract_Setup();
        break;
    case 1:
        Attract_Play();
        break;
    case 2:
        Attract_Exit();
        break;
    }
}

/* ------------------------------------------------------------------------ */
/* 8001E7B4  Attract_Start                               Confirmed           */
/* Enters state 0xB with fresh match settings.                               */
void Attract_Start(void)
{
    g_GameType = 0;
    g_VSyncInterval = 0;
    Sound_SetReverb(3, 0x20, 0x20);
    g_XaWaitStart = 0;
    g_MatchMusicStarted = 0;
    g_ActiveSide = 0;
    g_StagesCleared = 0;
    g_CpuLevel = 0x5A;
    g_FlowPhase = 0;
    g_FlowStep = 0;
    g_FlowSubStep = 0;
    g_DemoEnd = 0;
    g_GlobalState = 0xB;
}
