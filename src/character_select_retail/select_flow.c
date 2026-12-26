/* Retail USA Character Select (BUST2.BIN entry 5): screen entry, update and the state machine. */
#include "bag2_select_externals.h"

typedef struct { short v[4]; } SelectInitArgs;
extern const SelectInitArgs CharacterSelect_InitArgs; /* 8008F6CC */
extern int   IconGroup_OriginX[3];                /* 800960BC: P1 alone, P2 alone, versus */
extern short PanelSlot_X_BySide[4];               /* 800960C8 */
extern s8    Stage_RingSlotById[16];              /* 80096108 */
extern TimSprite SelectUiSprites[11];             /* 80096820 */
extern SelectIconUV Retail_Icon_UV[18];           /* 80096A30 */
extern int (*SelectStateHandlers[7])(void);       /* 80096A78 */

#define GRID_Y 46
#define STAGE_RING_RANDOM_SLOT 12

void CharacterSelect_Init(void)
{
    SelectInitArgs args = CharacterSelect_InitArgs;
    int other;
    SelectIcon *ic = g_SelectIconGroup.icon;

    g_SelectFrameCounter = 0;
    Frame_ResetGraphics();
    g_UnknownE6CC = 0;
    memset(&g_SelectScreen, 0, sizeof(SelectScreenState));
    g_SelectScreen.decide_time[0] = 0x7FFFFFFF;
    g_SelectScreen.decide_time[1] = 0x7FFFFFFF;

    SelectAssets_Load();
    SelectMusic_Start();
    CharacterSelect_LoadUnlocks();

    IconGrid_Initialize(&g_SelectIconGroup.icon[0], &args, Retail_Icon_UV,
                            SelectUiSprites[0].tpage, SelectUiSprites[0].clut,
                            0x80 , 0 );

    memset(&g_SelectCursor[0], 0, sizeof(SelectCursor));
    memset(&g_SelectCursor[1], 0, sizeof(SelectCursor));
    memset(&g_StageCursor, 0, sizeof(SelectCursor));

    if (g_GameType == 2) {
        g_PanelSlot[0].y = 0;
        g_PanelSlot[1].y = 0;
        g_PanelSlot[0].x = PanelSlot_X_BySide[0];
        g_PanelSlot[1].x = PanelSlot_X_BySide[2];

        IconGroup_SetPosition(&g_SelectIconGroup.origin, IconGroup_OriginX[2], GRID_Y);
        IconGroup_SetPosition(&g_SelectIconGroup.origin, IconGroup_OriginX[2], GRID_Y);
    } else {
        g_PanelSlot[g_ActiveSide].x = PanelSlot_X_BySide[g_ActiveSide * 2];
        g_PanelSlot[g_ActiveSide].y = 0;
        other = (s8)(g_ActiveSide ^ 1);
        g_PanelSlot[other].x = -152;
        if (other == 1)
            g_PanelSlot[1].x = 512;
        g_PanelSlot[other].y = 0;

        IconGroup_SetPosition(&g_SelectIconGroup.origin, IconGroup_OriginX[g_ActiveSide], 46);
    }
    g_SelectScreen.state = SELECT_STATE_SETUP_CURSORS;
    g_GlobalState = 13;
}

int CharacterSelect_Update(void)
{
    int side;
    SelectCursor *c;

    Frame_Begin();
    Sound_UpdateVoiceSlots();
    g_SelectFrameCounter += g_FrameStep;
    Xa_Update(0);

    if (((PAD_PRESSED(0) & PAD_TRIANGLE) && g_SelectCursor[0].state == CURSOR_CHOOSING) ||
        ((PAD_PRESSED(1) & PAD_TRIANGLE) && g_SelectCursor[1].state == CURSOR_CHOOSING) ||
        g_XaTrackPlaying == -1) {

        if (!g_SelectScreen.exiting && !g_ChallengerFlag) {
            Xa_RequestFade(15);
            g_SelectScreen.exiting = 1;
            g_SelectScreen.fade_timer = 0;
            g_SelectScreen.exit_state = 6;
            g_SelectScreen.exit_mode = 4;
        }

        if (g_XaTrackPlaying == -1 && g_ChallengerFlag) {
            for (side = 0, c = g_SelectCursor; side < 2; side++, c++) {
                if (c->state == CURSOR_CHOOSING) {
                    Sfx_Play(0x201, -1, -1, -1);
                    c->command_mode = 0;
                    c->costume = 0;
                    c->anim_timer = 0;
                    c->state = CURSOR_DECIDED;
                    g_SelectScreen.decide_time[side] = g_SelectFrameCounter;
                }
            }
        }
    }
    ScreenFade_UpdateExit(33, g_SelectScreen.exit_mode, g_SelectScreen.exit_state);
    return SelectStateHandlers[g_SelectScreen.state]();
}

int ScreenFade_UpdateExit(int next_global_state, int exit_mode, int exit_state)
{
    if (g_SelectScreen.exiting) {
        g_SelectScreen.fade_timer++;
        if (g_SelectScreen.fade_timer >= 16) {
            Tile_Draw(255, 255, 255, 0, 0, 512, 240, 3, g_OrderingTableTop);
            if (g_SelectScreen.fade_timer > 18) {
                g_GlobalState = next_global_state;
                g_NextOverlayMode = exit_mode;
                g_NextState = exit_state;
                Sound_SetMixLevel(0, 0);
                Sound_CloseBanksFrom(g_SelectScreen.sound_handle);
                Frame_ResetGraphics();
            }
        } else {
            Tile_Draw(g_SelectScreen.fade_timer << 4, g_SelectScreen.fade_timer << 4, g_SelectScreen.fade_timer << 4,
                      0, 0, 512, 240, 3, g_OrderingTableTop);
        }
    }
    return 1;
}

int SelectState_Setup(void)
{
    SelectCursors_Setup();
    return 1;
}

/* 28 rows of the aligned listing differ. Retail keeps a second copy of the high half of &g_ActiveSide (move s8,s7)
 * and rebuilds &g_SelectScreen for decide_time; this C uses one register for the first and keeps the second in s8. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 59 of 244 words, 8 bytes shorter. */
int SelectCursors_Setup(void)
{
    int other = (s8)(g_ActiveSide ^ 1);
    g_SelectScreen.state = SELECT_STATE_CHOOSING;
    if (g_GameType == 2) {
        if (g_ChallengerFlag) {
            CharacterCursor_Init(&g_SelectCursor[g_ActiveSide], g_PlayerCharacter[g_ActiveSide], &g_SelectIconGroup,
                                 g_ActiveSide, CURSOR_DECIDED, 0, &g_PanelSlot[g_ActiveSide]);
            g_SelectScreen.decide_time[g_ActiveSide] = 0;
            g_SelectCursor[g_ActiveSide].costume = g_PlayerCostume[g_ActiveSide];
            g_SelectCursor[g_ActiveSide].command_mode = g_PlayerCommandMode[g_ActiveSide];
            CharacterCursor_Init(&g_SelectCursor[other], other * 2, &g_SelectIconGroup, other, CURSOR_CHOOSING, 99,
                                 &g_PanelSlot[other]);
            CharacterCursor_Init(&g_StageCursor, 9999, &g_SelectIconGroup, g_ActiveSide, CURSOR_INACTIVE, 99, &g_PanelSlot[2]);
        } else {
            CharacterCursor_Init(&g_SelectCursor[0], g_PlayerCharacter[0], &g_SelectIconGroup, 0, CURSOR_CHOOSING, 99, &g_PanelSlot[0]);
            CharacterCursor_Init(&g_SelectCursor[1], g_PlayerCharacter[1], &g_SelectIconGroup, 1, CURSOR_CHOOSING, 99, &g_PanelSlot[1]);
            CharacterCursor_Init(&g_StageCursor, Stage_RingSlotById[g_StageId], &g_SelectIconGroup, g_ActiveSide,
                                 CURSOR_INACTIVE, 99, &g_PanelSlot[2]);
        }
        if (g_StageRandom)
            g_StageCursor.index = STAGE_RING_RANDOM_SLOT;
        Portrait_Upload(&g_SelectCursor[0]);
        Portrait_Upload(&g_SelectCursor[1]);
    } else {
        CharacterCursor_Init(&g_SelectCursor[g_ActiveSide], g_PlayerCharacter[g_ActiveSide], &g_SelectIconGroup,
                             g_ActiveSide, CURSOR_CHOOSING, 99, &g_PanelSlot[g_ActiveSide]);
        CharacterCursor_Init(&g_SelectCursor[other], g_PlayerCharacter[other], &g_SelectIconGroup, other,
                             CURSOR_INACTIVE, 99, &g_PanelSlot[other]);
        CharacterCursor_Init(&g_StageCursor, Stage_RingSlotById[g_StageId], &g_SelectIconGroup, g_ActiveSide,
                             CURSOR_INACTIVE, 99, &g_PanelSlot[2]);
        if (g_StageRandom)
            g_StageCursor.index = STAGE_RING_RANDOM_SLOT;
        Portrait_Upload(&g_SelectCursor[0]);
        Portrait_Upload(&g_SelectCursor[1]);
        Profile_FormatText(g_SelectCursor[g_ActiveSide].index);
    }
    Sound_SetMixLevel(0x28, 0x28);
    return 1;
}

int SelectState_Choosing(void)
{
    int other;
    IconGrid_ClearCursorBits(&g_SelectIconGroup);

    if (g_SelectCursor[0].state == CURSOR_COMMAND_MODE) {
        CommandMode_Input(&g_SelectCursor[0]);
        Cursor_MarkIcon(&g_SelectCursor[0]);
    }
    if (g_SelectCursor[1].state == CURSOR_COMMAND_MODE) {
        CommandMode_Input(&g_SelectCursor[1]);
        Cursor_MarkIcon(&g_SelectCursor[1]);
    }
    if (g_SelectCursor[0].state == CURSOR_CHOOSING) {
        CharacterCursor_Input(&g_SelectCursor[0]);
        Cursor_MarkIcon(&g_SelectCursor[0]);
    }
    if (g_SelectCursor[1].state == CURSOR_CHOOSING) {
        CharacterCursor_Input(&g_SelectCursor[1]);
        Cursor_MarkIcon(&g_SelectCursor[1]);
    }
    if (g_SelectCursor[0].state != CURSOR_INACTIVE) {
        PlayerPanel_Draw(&g_SelectCursor[0]);
        if (PAD_PRESSED(0) & PAD_TRIANGLE)
            if ((g_SelectCursor[0].state == CURSOR_DECIDED && !g_ChallengerFlag) ||
                g_SelectCursor[0].state == CURSOR_COMMAND_MODE) {
                g_SelectCursor[0].state = CURSOR_CHOOSING;
                g_SelectCursor[0].command_mode = 0;
                Portrait_Upload(&g_SelectCursor[0]);
            }
    }
    if (g_SelectCursor[1].state != CURSOR_INACTIVE) {
        PlayerPanel_Draw(&g_SelectCursor[1]);
        if (PAD_PRESSED(1) & PAD_TRIANGLE)
            if ((g_SelectCursor[1].state == CURSOR_DECIDED && !g_ChallengerFlag) ||
                g_SelectCursor[1].state == CURSOR_COMMAND_MODE) {
                g_SelectCursor[1].state = CURSOR_CHOOSING;
                g_SelectCursor[1].command_mode = 0;
                Portrait_Upload(&g_SelectCursor[1]);
            }
    }
    IconGrid_Draw(&g_SelectIconGroup);

    if (g_GameType != 2) {
        if (g_SelectCursor[(s8)(g_ActiveSide ^ 1)].state == CURSOR_INACTIVE) {
            Profile_Draw();
            if (g_GameType == 1) {
                if (PAD_PRESSED((s8)(g_ActiveSide ^ 1)) & PAD_START) {
                    g_SelectCursor[(s8)(g_ActiveSide ^ 1)].group = &g_SelectIconGroup;
                    Challenger_Begin();
                }
            }
        }
    }
    PanelBackground_Draw();
    Heading_Draw(0, 0, 1);
    CharacterSelect_TryCommit();
    return 1;
}

int SelectState_IconsFlyOut(void)
{
    int i, scale;
    SelectIcon *ic;

    g_SelectIconGroup.origin.y += 10;
    for (i = 0, ic = g_SelectIconGroup.icon; i < 18; i++, ic++) {
        ic->pos.vy += 1;
        ic->pos.x += ic->pos.vx;
        ic->pos.y += ic->pos.vy;
    }
    Motion_EaseToward(&g_PanelSlot[2].x, &g_PanelSlot[2].home_x);
    g_SelectScreen.timer++;
    Heading_Draw(0, -g_SelectScreen.timer * 2, 1);
    PanelBackground_Draw();
    StagePanel_DrawPreview(&g_PanelSlot[2]);
    IconGrid_Draw(&g_SelectIconGroup);
    if (g_GameType == 2) {
        PlayerPanel_Draw(&g_SelectCursor[0]);
        PlayerPanel_Draw(&g_SelectCursor[1]);
        scale = (g_SelectScreen.timer + 1) * 0x100;
        CenterEmblem_Draw(scale, scale & 0xF00);
    }
    if (g_GameType == 3) {
        PlayerPanel_Draw(&g_SelectCursor[g_ActiveSide]);
        Profile_Draw();
    }
    if (g_SelectScreen.timer > 16)
        SelectState_EnterStageSelect();
    return 1;
}

int SelectState_EnterStageSelect(void)
{
    g_SelectScreen.state = SELECT_STATE_STAGE_SELECT;
    StagePreview_Upload(&g_StageCursor);
    return 1;
}

int SelectState_StageSelect(void)
{
    int i;
    SelectIcon *ic = g_SelectIconGroup.icon;

    for (i = 0; i < 18; i++, ic++) {
        ic->pos.vy += 1;
        if (ic->pos.y > 240)
            ic->pos.vy = 0;
        ic->pos.x += ic->pos.vx;
        ic->pos.y += ic->pos.vy;
    }
    if (g_StageCursor.state == CURSOR_CHOOSING) {
        StageCursor_Input(&g_StageCursor);
        if (PAD_PRESSED(g_ActiveSide) & PAD_TRIANGLE) {
            g_SelectScreen.stage_owner = g_ActiveSide;
            StageSelect_Cancel();
        }
        if ((PAD_PRESSED(g_ActiveSide ^ 1) & PAD_TRIANGLE) && g_GameType == 2) {
            g_SelectScreen.stage_owner = g_ActiveSide ^ 1;
            StageSelect_Cancel();
        }
    }
    IconGrid_Draw(&g_SelectIconGroup);
    StagePanel_DrawPreview(&g_PanelSlot[2]);
    StagePanel_DrawName(g_StageCursor.stage_id);
    Heading_Draw(0, 0, 0);
    PanelBackground_Draw();
    if (g_GameType == 2) {
        PlayerPanel_Draw(&g_SelectCursor[0]);
        PlayerPanel_Draw(&g_SelectCursor[1]);
        CenterEmblem_Draw(0x1000, 0x1000);
    }
    if (g_GameType == 3) {
        PlayerPanel_Draw(&g_SelectCursor[g_ActiveSide]);
        Profile_Draw();
    }
    StageSelect_TryCommit();
    return 1;
}

int SelectState_IconsReturn(void)
{
    SelectCursor *c;

    g_SelectIconGroup.origin.y -= 10;
    Motion_EaseToward(&g_PanelSlot[2].x, &g_PanelSlot[2].home_x);
    g_SelectScreen.timer++;

    if ((PAD_PRESSED(g_SelectScreen.stage_owner ^ 1) & PAD_TRIANGLE) &&
        g_SelectScreen.stage_owner < 4 && g_GameType == 2)
        g_SelectScreen.stage_owner += 4;

    Heading_Draw(0, -g_SelectScreen.timer * 2, 1);
    PanelBackground_Draw();
    StagePanel_DrawPreview(&g_PanelSlot[2]);
    IconGrid_Draw(&g_SelectIconGroup);
    if (g_GameType == 2) {
        PlayerPanel_Draw(&g_SelectCursor[0]);
        PlayerPanel_Draw(&g_SelectCursor[1]);
    }
    if (g_GameType == 3) {
        PlayerPanel_Draw(&g_SelectCursor[g_ActiveSide]);
        Profile_Draw();
    }
    if (g_SelectScreen.timer > 16) {
        c = &g_SelectCursor[g_SelectScreen.stage_owner & 3];
        CharacterCursor_Init(c, g_PlayerCharacter[c->side], &g_SelectIconGroup, c->side, CURSOR_CHOOSING, 99,
                             &g_PanelSlot[c->side]);
        c->command_mode = 0;
        if (g_SelectScreen.stage_owner > 3) {
            c = &g_SelectCursor[(g_SelectScreen.stage_owner & 3) ^ 1];
            CharacterCursor_Init(c, g_PlayerCharacter[c->side], &g_SelectIconGroup, c->side, CURSOR_CHOOSING, 99,
                                 &g_PanelSlot[c->side]);
            c->command_mode = 0;
        }
        g_SelectScreen.state = SELECT_STATE_CHOOSING;
    }
    return 1;
}

int SelectState_BeginExit(void)
{
    g_SelectScreen.state = SELECT_STATE_EXIT_FADE;
    g_SelectScreen.fade_timer = 0;
    return 1;
}

int SelectState_ExitFade(void)
{
    int other;

    if (!g_SelectScreen.exiting) {
        Xa_RequestFade(15);
        g_SelectScreen.exiting = 1;
        g_SelectScreen.fade_timer = 0;
        switch (g_GameType) {
        case 1:
            g_SelectScreen.exit_state = 0x0E; g_SelectScreen.exit_mode = 0;
            break;
        case 2:
            g_SelectScreen.exit_state = 0x12; g_SelectScreen.exit_mode = 0;
            break;
        case 4:
            g_SelectScreen.exit_state = 0x18; g_SelectScreen.exit_mode = 1;
            break;
        default:
            g_SelectScreen.exit_state = 0x16; g_SelectScreen.exit_mode = 0;
            break;
        }
    }

    if (g_GameType == 2 && !g_ChallengerFlag) {
        IconGrid_Draw(&g_SelectIconGroup);
        PlayerPanel_Draw(&g_SelectCursor[0]);
        PlayerPanel_Draw(&g_SelectCursor[1]);
        StagePanel_DrawPreview(&g_PanelSlot[2]);
        StagePanel_DrawName(g_StageCursor.stage_id);
        CenterEmblem_Draw(0x1000, 0x1000);
        Heading_Draw(0, 0, 0);
        PanelBackground_Draw();
        return 1;
    }
    PlayerPanel_Draw(&g_SelectCursor[g_ActiveSide]);
    IconGrid_Draw(&g_SelectIconGroup);
    PanelBackground_Draw();
    other = g_ActiveSide ^ 1;
    if (g_SelectCursor[other].state == CURSOR_DECIDED) {
        PlayerPanel_Draw(&g_SelectCursor[other]);
        return 1;
    }
    Profile_Draw();
    return 0;
}

int Challenger_Begin(void)
{
    int i;

    Sfx_Play(0x202, -1, -1, -1);
    g_ChallengerFlag = 1;
    g_SelectScreen.state = SELECT_STATE_CHALLENGER_SLIDE;
    g_SelectScreen.timer = 0;
    IconGrid_ClearCursorBits(&g_SelectIconGroup);

    g_SelectIconGroup.origin.home_y = 46;
    g_SelectIconGroup.origin.home_x = (s16)IconGroup_OriginX[2];
    Motion_AccelToward(&g_SelectIconGroup.origin.x, &g_SelectIconGroup.origin.vx,
                       &g_SelectIconGroup.origin.home_x, 40, 0);
    for (i = 0; i < 18; i++) {
        g_SelectIconGroup.icon[i].pos.home_x = g_SelectIconGroup.icon[i].pos.x;
        g_SelectIconGroup.icon[i].pos.home_y = g_SelectIconGroup.icon[i].pos.y;
        if (i & 1)
            g_SelectIconGroup.icon[i].pos.vx = (rand() & 15) + 8;
        else
            g_SelectIconGroup.icon[i].pos.vx = -(rand() & 15) - 8;
    }
    g_PanelSlot[0].home_y = 0;
    g_PanelSlot[1].home_y = 0;
    g_PanelSlot[0].home_x = PanelSlot_X_BySide[0];
    g_PanelSlot[1].home_x = PanelSlot_X_BySide[2];
    return 1;
}

int SelectState_Challenger(void)
{
    int i;
    SelectIcon *ic, *p;

    Motion_DecayVelocity(&g_SelectIconGroup.origin.vx);
    Motion_AccelToward(&g_SelectIconGroup.origin.x, &g_SelectIconGroup.origin.vx,
                       &g_SelectIconGroup.origin.home_x, 2, 0);
    g_SelectIconGroup.origin.x += g_SelectIconGroup.origin.vx;
    g_SelectIconGroup.origin.y += g_SelectIconGroup.origin.vy;
    Motion_EaseToward(&g_SelectIconGroup.origin.x, &g_SelectIconGroup.origin.home_x);
    ic = g_SelectIconGroup.icon;
    for (i = 0; i < 18; i++, ic++) {
        Motion_DecayVelocity(&ic->pos.vx);
        Motion_AccelToward(&ic->pos.x, &ic->pos.vx, &ic->pos.home_x, 2, 0);
        ic->pos.x += ic->pos.vx;
        ic->pos.y += ic->pos.vy;
    }
    Motion_EaseToward(&g_PanelSlot[0].x, &g_PanelSlot[0].home_x);
    Motion_EaseToward(&g_PanelSlot[1].x, &g_PanelSlot[1].home_x);
    PlayerPanel_Draw(&g_SelectCursor[(s8)(g_ActiveSide ^ 1)]);
    PlayerPanel_Draw(&g_SelectCursor[g_ActiveSide]);
    IconGrid_Draw(&g_SelectIconGroup);
    PanelBackground_Draw();

    g_SelectScreen.timer += g_FrameStep;
    if (g_SelectScreen.timer > 31) {
        g_PlayerCharacter[g_ActiveSide] = g_SelectCursor[g_ActiveSide].index;
        SelectCursors_Setup();
        g_SelectCursor[(s8)(g_ActiveSide ^ 1)].state = CURSOR_CHOOSING;
        p = g_SelectIconGroup.icon;
        for (i = 0; i < 18; i++, p++)
            p->pos.x = p->pos.home_x;
        return 0;
    }
    return 1;
}
