/*
 * ending_director_command.c -- the commands an ending's director script gives (BUST2.BIN entry 3, 8008F6C0).
 * Retail reconstruction, 2026-12-29.
 *
 *   8009218C  Ending_DirectorCommand   record kind 3: 26 commands through the table at 8008F72C
 *
 * The script is a list of {time, kind, argument}; kind 3 records come here. The commands load sound banks, start the
 * staff roll, fade the screen, hide a dancer, set a blend time and start the end of the show. Example from the common
 * list: at time 0 the commands 4 (roll on), 14 and 15 (blend times) and 22 (the host at 15/16 of his size) run, and
 * at 10320 (172 s of 60 frames) command 25 starts the end.
 */
#include "bag2_select_externals.h"

typedef struct {                        /* the part of a dancer's actor used here */
    u8 shown;
    u8 unknown01[3];
    u8 character;                       /* +0004 */
    u8 unknown05[0x14FF];
    s32 scale[3];                       /* +1504: 0x1000 = 1.0 */
} EndingActor;

typedef struct {                        /* 0x4C bytes, one per actor */
    u8 unknown00[0x38];
    s32 value38;                        /* +38: 0xF0, doubled from step to step up to 0x780; meaning not proven */
    u8 unknown3C[0x10];
} ActorController;

int EndingBank_Prepare(u8 character, u8 bank, s32 command);     /* 80091E24 */  /* 0 while it is still busy */
void EndingBank_Load(u8 character, u8 bank);                    /* 80091F50 */
void Ending_RunOutro(s32 *state);                               /* 80091980 */
void Ending_DirectorCommand(s32 command);                       /* 8009218C */
void Stage12_CreditsReset(void);                                /* 801E0EAC */

extern EndingActor *g_EndingActors[4];  /* 80060E30: winner, the winner's companion, host, the host's companion */
extern ActorController g_ActorControllers[4];                   /* 80060CC8 */
extern s16 g_EndingFadeMode;            /* 800998FC */
extern s32 g_EndingOutroState;          /* 801C9E8C */
extern u8 g_EndingFlag90;               /* 801C9E90: the staff roll runs */
extern u8 g_EndingFlag91;               /* 801C9E91: the next bank to prepare */
extern u8 g_EndingFlag92;               /* 801C9E92: the next bank to load */
extern s32 g_EndingFade;                /* 801C9E94: 0..0xFF000 */
extern s32 g_EndingFadeStep;            /* 801C9E98: added per frame */

void Ending_DirectorCommand(s32 command)                                /* 8009218C */
{
    switch (command) {
    case 0:
    case 1:
        while (!EndingBank_Prepare(g_EndingActors[0]->character, g_EndingFlag91++, command)) {}
        break;
    case 2:
        EndingBank_Prepare(g_EndingActors[0]->character, 0, command);
        EndingBank_Prepare(g_EndingActors[0]->character, 1, command);
        break;
    case 3:
        EndingBank_Load(g_EndingActors[0]->character, g_EndingFlag92++);
        break;
    case 4:
        Stage12_CreditsReset();
        g_EndingFlag90 = 1;
        break;
    case 5:
        g_EndingFadeStep = 0xAA00;
        g_EndingFadeMode = 4;
        g_EndingFade = 0;
        break;
    case 6:
        g_EndingFadeStep = -0xA9FF;
        g_EndingFade = 0xFF000;
        g_EndingFadeMode = 4;
        break;
    case 7:
        g_EndingFadeStep = 0x2200;
        g_EndingFadeMode = 3;
        g_EndingFade = 0;
        break;
    case 8:
        g_EndingFadeStep = -0x2200;
        g_EndingFadeMode = 3;
        g_EndingFade = 0xFF000;
        break;
    case 9:
        g_EndingFadeStep = 0x1100;
        g_EndingFadeMode = 3;
        g_EndingFade = 0;
        break;
    case 10:
        g_EndingFadeStep = -0x1100;
        g_EndingFadeMode = 3;
        g_EndingFade = 0xFF000;
        break;
    case 11: g_EndingActors[0]->shown = 0; break;
    case 12: g_EndingActors[2]->shown = 0; break;
    case 13: if (g_EndingActors[1]) g_EndingActors[1]->shown = 0; break;
    case 14: g_ActorControllers[0].value38 = 0xF0; break;
    case 15: g_ActorControllers[1].value38 = 0xF0; break;
    case 16: g_ActorControllers[0].value38 = 0x1E0; break;
    case 17: g_ActorControllers[1].value38 = 0x1E0; break;
    case 18: g_ActorControllers[0].value38 = 0x3C0; break;
    case 19: g_ActorControllers[1].value38 = 0x3C0; break;
    case 20: g_ActorControllers[0].value38 = 0x780; break;
    case 21: g_ActorControllers[1].value38 = 0x780; break;
    case 22: g_EndingActors[2]->scale[0] = g_EndingActors[2]->scale[1] = g_EndingActors[2]->scale[2] = 0xF00; break;
    case 23: g_EndingActors[2]->scale[0] = g_EndingActors[2]->scale[1] = g_EndingActors[2]->scale[2] = 0x1000; break;
    case 24: Xa_RequestFade(60); break;
    case 25: Ending_RunOutro(&g_EndingOutroState); break;
    }
}
