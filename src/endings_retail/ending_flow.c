/* Retail USA endings (BUST2.BIN entry 3): the init, the outro step and the exit back to Title. */
#include "bag2_select_externals.h"

void Match_LoadSharedArchive(u8 *index, u8 *scratch);   /* 8001DFAC */
void Display_SetSize(int w, int h);                     /* 8001ED78 */
int Scene_LoadStep(int step);                           /* 80033324 */
void Ending_Init(void);                                 /* 80092450 */
void Ending_RunOutro(s32 *state);                       /* 80091980 */
void Ending_ExitToTitle(void);                          /* 80095258 */
void Frame_EndCleanup(void);                            /* 8002C9CC */
void Xa_StopNow(void);                                  /* 800358C8 */

/* Main executable */
extern s32 g_FlowPhase;                 /* 8005E7B8 */
extern s32 g_FlowStep;                  /* 8005E7BC */
extern s32 g_FlowSubStep;               /* 8005E7C0 */
extern s32 g_UnknownE6B4;               /* 8005E6B4 */
extern u32 g_SaveScoreThreshold;        /* 8004F6CC */
extern u32 g_TotalScore;                /* 8005FBA4 */
extern u8 *g_StageHeapBase;             /* 8008A304 */
extern u8 g_SceneStage;                 /* 8008A308 */
extern u8 *g_SceneBufP1;                /* 8008A310 */
extern u8 *g_SceneBufP2;                /* 8008A314 */
extern u8 g_PackedPlayerP1;             /* 8008A318: costume << 5 | character */
extern u8 g_PackedPlayerP2;             /* 8008A319 */

/* The overlay's own data and the buffers behind it */
typedef s32 (*OutroStep)(void);
extern OutroStep g_OutroStep[];         /* 80099AA8 */
extern u8 g_EndingCast[];               /* 800996DC */
extern u8 g_SharedArchiveIndex[];       /* 8009C798 */
extern u8 g_LoadBuffer[];               /* 8009C7A8 */
extern u8 g_StageDataBuffer[];          /* 80113A44 */
extern u8 g_SceneArenaBuffer[];         /* 8018ACE0 */

typedef struct { s32 end, position, type; } DisplaySlot;
extern s32 g_EffectRead[3];             /* 801C9D68 */
extern s32 g_EffectWrite[3];            /* 801C9D78 */
extern u8 g_EndingFlag0;                /* 801C9D84 */
extern u8 g_EndingFlag1;                /* 801C9D85 */
extern u8 *g_MusicScript;               /* 801C9D88 */
extern s32 g_MusicTime;                 /* 801C9D8C */
extern u8 *g_VibrationScript;           /* 801C9D90 */
extern u8 *g_CameraScript;              /* 801C9D94 */
extern u8 *g_DisplayScript;             /* 801C9D98 */
extern DisplaySlot g_DisplaySlots[16];  /* 801C9DA8: end -1 = free */
extern u8 *g_EffectScript;              /* 801C9E6C */
extern u8 *g_DirectorScript;            /* 801C9E70 */
extern u8 *g_SoundScript;               /* 801C9E74 */
extern u8 *g_EndingScript78;            /* 801C9E78 */
extern u8 *g_EndingScript7C;            /* 801C9E7C */
extern u8 *g_EndingScript80;            /* 801C9E80 */
extern u8 *g_EndingScript84;            /* 801C9E84 */
extern s32 g_EndingOutroState;          /* 801C9E8C */
extern u8 g_EndingFlag90;               /* 801C9E90 */
extern u8 g_EndingFlag91;               /* 801C9E91 */
extern u8 g_EndingFlag92;               /* 801C9E92 */
extern s8 g_EndingXaTrack;              /* 801C9E93: the last one played */
extern s32 g_EndingFade;                /* 801C9E94 */
extern s32 g_EndingFadeStep;            /* 801C9E98 */
extern s32 g_EndingOutroCounter;        /* 801C9E9C */
extern s32 g_ScriptClock;               /* 801C9EA0 */

/* Each script exists twice: in the stage-12 overlay for winner 6 (Pander) and in the host overlay for the others. */
extern u8 g_PanderMusic[];              /* 801E5A78 */
extern u8 g_HostMusic[];                /* 801D915C */
extern u8 g_PanderVibration[];          /* 801E5A88 */
extern u8 g_HostVibration[];            /* 801D916C */
extern u8 g_PanderCamera[];             /* 801E5A90 */
extern u8 g_HostCamera[];               /* 801D9174 */
extern u8 g_PanderDisplay[];            /* 801E5ACC */
extern u8 g_HostDisplay[];              /* 801D918C */
extern u8 g_PanderEffects[];            /* 801E5ADC */
extern u8 g_HostEffects[];              /* 801D919C */
extern u8 g_PanderDirector[];           /* 801E5B24 */
extern u8 g_HostDirector[];             /* 801D9214 */
extern u8 g_PanderSound[];              /* 801E5B94 */
extern u8 g_HostSound[];                /* 801D929C */
extern u8 g_PanderScript78[];           /* 801E5B9C */
extern u8 g_HostScript78[];             /* 801D92A4 */
extern u8 g_PanderScript7C[];           /* 801E5BA4 */
extern u8 g_HostScript7C[];             /* 801D92AC */
extern u8 g_PanderScript80[];           /* 801E5BAC */
extern u8 g_HostScript80[];             /* 801D92B4 */

#define SCRIPT(global, pander, host)                                                     \
    if (winner == 6)                                                                     \
        global = pander;                                                                 \
    else                                                                                 \
        global = host

void Ending_Init(void)
{
    s32 winner;
    s32 player;
    int i;

    g_GameType = 5;
    g_UnknownE6CC = 2;
    Frame_ResetGraphics();
    Display_SetSize(0x200, 0xF0);
    Xa_Stop();
    Match_LoadSharedArchive(g_SharedArchiveIndex, g_LoadBuffer);
    if (g_ActiveSide == 0) {
        winner = g_PlayerCharacter[0];
        player = winner + (g_PlayerCostume[0] == 1 ? 0x20 : 0);
    } else {
        winner = g_PlayerCharacter[1];
        player = winner + (g_PlayerCostume[1] == 1 ? 0x20 : 0);
    }
    g_PackedPlayerP1 = player;
    g_PackedPlayerP2 = 0x12;                              /* the TV-studio host */
    g_SceneStage = 12;                                   /* the TV studio */
    g_SceneBufP1 = g_LoadBuffer;
    g_SceneBufP2 = g_StageDataBuffer;
    g_StageHeapBase = g_SceneArenaBuffer;
    Scene_LoadStep(0);

    g_ScriptClock = 0;
    g_EndingFlag0 = 0;
    g_EndingFlag1 = 0;
    SCRIPT(g_MusicScript, g_PanderMusic, g_HostMusic);
    g_MusicTime = 0;
    SCRIPT(g_VibrationScript, g_PanderVibration, g_HostVibration);
    SCRIPT(g_CameraScript, g_PanderCamera, g_HostCamera);
    SCRIPT(g_DisplayScript, g_PanderDisplay, g_HostDisplay);
    for (i = 0; i < 16; i++)
        g_DisplaySlots[i].end = -1;
    SCRIPT(g_EffectScript, g_PanderEffects, g_HostEffects);
    g_EffectRead[0] = 0;
    g_EffectWrite[0] = 0;
    g_EffectWrite[1] = 0;
    g_EffectRead[1] = 0;
    g_EffectWrite[2] = 0;
    g_EffectRead[2] = 0;
    SCRIPT(g_DirectorScript, g_PanderDirector, g_HostDirector);
    if (winner == 6) {
        g_EndingScript78 = g_PanderScript78;
        g_EndingScript7C = g_PanderScript7C;
        g_EndingScript80 = g_PanderScript80;
    } else {
        g_EndingScript78 = g_HostScript78;
        g_EndingScript7C = g_HostScript7C;
        g_EndingScript80 = g_HostScript80;
    }
    SCRIPT(g_SoundScript, g_PanderSound, g_HostSound);
    g_EndingScript84 = g_EndingCast;
    g_EndingFlag90 = 0;
    g_EndingOutroState = 0;
    g_EndingFlag91 = 0;
    g_EndingFlag92 = 1;
    g_EndingXaTrack = -1;
    g_EndingFade = 0;
    g_EndingFadeStep = 0;
    g_FlowPhase = 0;
    g_FlowStep = 0;
    g_FlowSubStep = 0;
    g_GlobalState = 27;
}

void Ending_RunOutro(s32 *state)
{
    s32 step = *state;

    g_EndingOutroCounter++;
    *state = g_OutroStep[step]();
}

void Ending_ExitToTitle(void)
{
    Frame_EndCleanup();
    g_UnknownE6B4 = 1;
    Xa_StopNow();
    Sound_SetMixLevel(0, 0);
    Sound_CloseBanksFrom(2);
    g_GlobalState = 33;
    g_NextOverlayMode = 4;                               /* Title and Options */
    if (g_SaveScoreThreshold < g_TotalScore)
        g_NextState = 30;                                /* name entry */
    else
        g_NextState = 6;                                 /* title */
}
