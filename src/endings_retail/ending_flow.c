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

#define g_GlobalState        RAM(s32, 0x8005E7B4)
#define g_FlowPhase_         RAM(s32, 0x8005E7B8)
#define g_FlowStep_          RAM(s32, 0x8005E7BC)
#define g_FlowSubStep_       RAM(s32, 0x8005E7C0)
#define g_GameType_          RAM(s16, 0x8005E6A4)
#define g_EndingOutroState   RAM(s32, 0x801C9E8C)
#define g_EndingOutroCounter RAM(s32, 0x801C9E9C)
#define g_DisplaySlots       ((s32 *)0x801C9DA8)         /* 16 x {end, x/y, type}; -1 = free */
typedef s32 (*OutroStep)(void);
#define g_OutroStep          ((OutroStep *)0x80099AA8)
/* winner 6 takes its scripts from the stage-12 overlay, everyone else from the host overlay */
#define SCRIPT(global, pander, other) RAM(u32, global) = winner == 6 ? (pander) : (other)

/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 214 words, 28 bytes longer. */
void Ending_Init(void)
{
    s32 winner;
    u8 costume;
    int i;

    g_GameType_ = 5;
    Frame_ResetGraphics();
    RAM(s32, 0x8005E6CC) = 2;
    Display_SetSize(0x200, 0xF0);
    Xa_Stop();
    Match_LoadSharedArchive((u8 *)0x8009C798, (u8 *)0x8009C7A8);
    if (RAM(s8, 0x8005FBB8) == 0) {
        winner = RAM(s32, 0x8005FB90);
        costume = RAM(u8, 0x8005FB58);
    } else {
        winner = RAM(s32, 0x8005FB94);
        costume = RAM(u8, 0x8005FB59);
    }
    RAM(u8, 0x8008A318) = winner + (costume == 1 ? 0x20 : 0);
    RAM(u8, 0x8008A319) = 0x12;                          /* the TV-studio host */
    RAM(u8, 0x8008A308) = 12;                            /* stage 12, the TV studio */
    RAM(u32, 0x8008A310) = 0x8009C7A8;
    RAM(u32, 0x8008A314) = 0x80113A44;
    RAM(u32, 0x8008A304) = 0x8018ACE0;
    Scene_LoadStep(0);

    RAM(s32, 0x801C9EA0) = 0;                            /* script clock */
    RAM(u8, 0x801C9D84) = 0;
    RAM(u8, 0x801C9D85) = 0;
    SCRIPT(0x801C9D88, 0x801E5A78, 0x801D915C);          /* music */
    RAM(s32, 0x801C9D8C) = 0;
    SCRIPT(0x801C9D90, 0x801E5A88, 0x801D916C);          /* vibration */
    SCRIPT(0x801C9D94, 0x801E5A90, 0x801D9174);          /* camera */
    SCRIPT(0x801C9D98, 0x801E5ACC, 0x801D918C);          /* display */
    for (i = 15; i >= 0; i--)
        g_DisplaySlots[i * 3] = -1;
    SCRIPT(0x801C9E6C, 0x801E5ADC, 0x801D919C);          /* effects */
    for (i = 0; i < 3; i++) {
        ((s32 *)0x801C9D68)[i] = 0;                      /* effect ring read and write cursors */
        ((s32 *)0x801C9D78)[i] = 0;
    }
    SCRIPT(0x801C9E70, 0x801E5B24, 0x801D9214);          /* director */
    SCRIPT(0x801C9E78, 0x801E5B9C, 0x801D92A4);
    SCRIPT(0x801C9E7C, 0x801E5BA4, 0x801D92AC);
    SCRIPT(0x801C9E80, 0x801E5BAC, 0x801D92B4);
    SCRIPT(0x801C9E74, 0x801E5B94, 0x801D929C);          /* sound */
    RAM(u32, 0x801C9E84) = 0x800996DC;
    RAM(u8, 0x801C9E90) = 0;
    g_EndingOutroState = 0;
    RAM(u8, 0x801C9E92) = 1;
    RAM(u8, 0x801C9E91) = 0;
    RAM(s8, 0x801C9E93) = -1;                            /* last XA track */
    RAM(s32, 0x801C9E94) = 0;                            /* fade level and step */
    RAM(s32, 0x801C9E98) = 0;
    g_FlowPhase_ = 0;
    g_FlowStep_ = 0;
    g_FlowSubStep_ = 0;
    g_GlobalState = 27;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 23 words, 12 bytes longer. */
void Ending_RunOutro(s32 *state)
{
    g_EndingOutroCounter++;
    *state = g_OutroStep[*state]();
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 35 words, 8 bytes shorter. */
void Ending_ExitToTitle(void)
{
    Frame_EndCleanup();
    Xa_StopNow();
    RAM(s32, 0x8005E6B4) = 1;
    Sound_SetMixLevel(0, 0);
    Sound_CloseBanksFrom(2);
    g_GlobalState = 33;
    RAM(u8, 0x80060CC4) = 4;                             /* next overlay: Title and Options */
    RAM(s32, 0x80060CC0) = RAM(u32, 0x8004F6CC) < RAM(u32, 0x8005FBA4) ? 30 : 6;   /* name entry or title */
}
