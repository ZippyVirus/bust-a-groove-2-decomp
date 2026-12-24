/* Retail USA Character Select (BUST2.BIN entry 5): screen entry, update and the state machine. */
#include "bag2_select_externals.h"

extern short CharacterSelect_InitArgs[4];         /* 8008F6CC */
extern int   IconGroup_OriginX_1P[2];             /* 800960BC */
extern int   IconGroup_OriginX_VS;                /* 800960C4 */
extern short PanelSlot_X_BySide[4];               /* 800960C8 */
extern s8    Stage_RingSlotById[16];              /* 80096108 */
extern TimSprite SelectUiSprites[11];             /* 80096820 */
extern SelectIconUV Retail_Icon_UV[18];           /* 80096A30 */
extern int (*SelectStateHandlers[7])(void);       /* 80096A78 */

#define GRID_Y 46
#define STAGE_RING_RANDOM_SLOT 12

/* NONMATCHING (CC1PSX 2.95.2 -O2): 6 of 149 words, 16 bytes longer. */
void CharacterSelect_Init(void)
{
    short args[4];
    int other;

    args[0] = CharacterSelect_InitArgs[0]; args[1] = CharacterSelect_InitArgs[1];
    args[2] = CharacterSelect_InitArgs[2]; args[3] = CharacterSelect_InitArgs[3];

    g_SelectFrameCounter = 0;
    Frame_ResetGraphics();
    g_UnknownE6CC = 0;
    memset(&g_SelectScreen, 0, sizeof(SelectScreenState));
    g_SelectScreen.decide_time[0] = 0x7FFFFFFF;
    g_SelectScreen.decide_time[1] = 0x7FFFFFFF;

    SelectAssets_Load();
    SelectMusic_Start();
    CharacterSelect_LoadUnlocks();

    IconGrid_Initialize(g_SelectIconGroup.icon, args, Retail_Icon_UV,
                            SelectUiSprites[0].tpage, SelectUiSprites[0].clut,
                            0x80 , 0 );

    memset(&g_SelectCursor[0], 0, sizeof(SelectCursor));
    memset(&g_SelectCursor[1], 0, sizeof(SelectCursor));
    memset(&g_SelectCursor[2], 0, sizeof(SelectCursor));

    if (g_GameType == 2) {
        g_PanelSlot[0].y = 0;
        g_PanelSlot[1].y = 0;
        g_PanelSlot[0].x = PanelSlot_X_BySide[0];
        g_PanelSlot[1].x = PanelSlot_X_BySide[2];

        IconGroup_SetPosition(&g_SelectIconGroup.origin, (short)IconGroup_OriginX_VS, GRID_Y);
        IconGroup_SetPosition(&g_SelectIconGroup.origin, (short)IconGroup_OriginX_VS, GRID_Y);
    } else {
        g_PanelSlot[g_ActiveSide].x = PanelSlot_X_BySide[g_ActiveSide * 2];
        g_PanelSlot[g_ActiveSide].y = 0;
        other = (s8)(g_ActiveSide ^ 1);
        g_PanelSlot[other].x = -152;
        if (other == 1)
            g_PanelSlot[1].x = 512;
        g_PanelSlot[other].y = 0;

        IconGroup_SetPosition(&g_SelectIconGroup.origin, (short)IconGroup_OriginX_1P[g_ActiveSide], 46);
    }
    g_SelectScreen.state = SELECT_STATE_SETUP_CURSORS;
    g_GlobalState = 13;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 127 words, 4 bytes longer. */
int CharacterSelect_Update(void)
{
    int side;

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
            for (side = 0; side < 2; side++) {
                SelectCursor *c = &g_SelectCursor[side];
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

/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 81 words, 8 bytes longer. */
int ScreenFade_UpdateExit(int next_global_state, int exit_mode, int exit_state)
{
    int v;

    if (g_SelectScreen.exiting) {
        g_SelectScreen.fade_timer++;
        if (g_SelectScreen.fade_timer < 16) {
            v = (u8)(g_SelectScreen.fade_timer << 4);
            Tile_Draw(v, v, v, 0, 0, 512, 240, 3, g_OrderingTableTop);
        } else {
            Tile_Draw(255, 255, 255, 0, 0, 512, 240, 3, g_OrderingTableTop);
            if (g_SelectScreen.fade_timer > 0x12) {
                g_GlobalState = next_global_state;
                g_NextState = exit_state;
                g_NextOverlayMode = exit_mode;
                Sound_SetMixLevel(0, 0);
                Sound_CloseBanksFrom(g_SelectScreen.sound_handle);
                Frame_ResetGraphics();
            }
        }
    }
    return 1;
}

int SelectState_Setup(void)
{
    SelectCursors_Setup();
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 7 of 245 words, 4 bytes longer. */
int SelectCursors_Setup(void)
{
    int active = g_ActiveSide, other = (s8)(g_ActiveSide ^ 1);
    SelectIconGroup *group = &g_SelectIconGroup;

    g_SelectScreen.state = SELECT_STATE_CHOOSING;

    if (g_GameType == 2) {
        if (!g_ChallengerFlag) {

            CharacterCursor_Init(&g_SelectCursor[0], g_PlayerCharacter[0], group, 0, CURSOR_CHOOSING, 99, &g_PanelSlot[0]);
            CharacterCursor_Init(&g_SelectCursor[1], g_PlayerCharacter[1], group, 1, CURSOR_CHOOSING, 99, &g_PanelSlot[1]);
            CharacterCursor_Init(&g_SelectCursor[2], Stage_RingSlotById[g_StageId], group, active, CURSOR_INACTIVE, 99, &g_PanelSlot[2]);
        } else {

            CharacterCursor_Init(&g_SelectCursor[active], g_PlayerCharacter[active], group, active, CURSOR_DECIDED, 0, &g_PanelSlot[active]);
            g_SelectScreen.decide_time[active] = 0;
            g_SelectCursor[active].costume = g_PlayerCostume[active];
            g_SelectCursor[active].command_mode = g_PlayerCommandMode[active];

            CharacterCursor_Init(&g_SelectCursor[other], other * 2, group, other, CURSOR_CHOOSING, 99, &g_PanelSlot[other]);

            CharacterCursor_Init(&g_SelectCursor[2], (s8)9999, group, active, CURSOR_INACTIVE, 99, &g_PanelSlot[2]);
        }
        if (g_StageRandom)
            g_SelectCursor[2].index = STAGE_RING_RANDOM_SLOT;
        Portrait_Upload(&g_SelectCursor[0]);
        Portrait_Upload(&g_SelectCursor[1]);
    } else {
        CharacterCursor_Init(&g_SelectCursor[active], g_PlayerCharacter[active], group, active, CURSOR_CHOOSING, 99, &g_PanelSlot[active]);
        CharacterCursor_Init(&g_SelectCursor[other], g_PlayerCharacter[other], group, other, CURSOR_INACTIVE, 99, &g_PanelSlot[other]);
        CharacterCursor_Init(&g_SelectCursor[2], Stage_RingSlotById[g_StageId], group, active, CURSOR_INACTIVE, 99, &g_PanelSlot[2]);
        if (g_StageRandom)
            g_SelectCursor[2].index = STAGE_RING_RANDOM_SLOT;
        Portrait_Upload(&g_SelectCursor[0]);
        Portrait_Upload(&g_SelectCursor[1]);
        Profile_FormatText(g_SelectCursor[active].index);
    }
    Sound_SetMixLevel(0x28, 0x28);
    return 1;
}

__attribute__((noinline)) static void choosing_input_pass(SelectCursor *c, int state, int (*input)(SelectCursor *))
{
    if (c->state == state) {
        input(c);
        Cursor_MarkIcon(c);
    }
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 161 words, 140 bytes shorter. */
int SelectState_Choosing(void)
{
    int side, other;

    IconGrid_ClearCursorBits(&g_SelectIconGroup);

    choosing_input_pass(&g_SelectCursor[0], CURSOR_COMMAND_MODE, CommandMode_Input);
    choosing_input_pass(&g_SelectCursor[1], CURSOR_COMMAND_MODE, CommandMode_Input);
    choosing_input_pass(&g_SelectCursor[0], CURSOR_CHOOSING, CharacterCursor_Input);
    choosing_input_pass(&g_SelectCursor[1], CURSOR_CHOOSING, CharacterCursor_Input);
    for (side = 0; side < 2; side++) {
        SelectCursor *c = &g_SelectCursor[side];
        if (c->state == CURSOR_INACTIVE)
            continue;
        PlayerPanel_Draw(c);

        if ((PAD_PRESSED(side) & PAD_TRIANGLE) &&
            ((c->state == CURSOR_DECIDED && !g_ChallengerFlag) || c->state == CURSOR_COMMAND_MODE)) {
            c->state = CURSOR_CHOOSING;
            c->command_mode = 0;
            Portrait_Upload(c);
        }
    }
    IconGrid_Draw(&g_SelectIconGroup);

    other = (s8)(g_ActiveSide ^ 1);
    if (g_GameType != 2 && g_SelectCursor[other].state == CURSOR_INACTIVE) {
        Profile_Draw();

        if (g_GameType == 1 && (PAD_PRESSED(other) & PAD_START)) {
            g_SelectCursor[other].group = &g_SelectIconGroup;
            Challenger_Begin();
        }
    }
    PanelBackground_Draw();
    Heading_Draw(0, 0, 1);
    CharacterSelect_TryCommit();
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 92 words, 4 bytes shorter. */
int SelectState_IconsFlyOut(void)
{
    int i, scale;

    g_SelectIconGroup.origin.y += 10;
    for (i = 0; i < 18; i++) {
        SelectMotion *m = &g_SelectIconGroup.icon[i].pos;
        m->vy += 1;
        m->x += m->vx;
        m->y += m->vy;
    }
    Motion_EaseToward(&g_PanelSlot[2].x, &g_PanelSlot[2].home_x);
    g_SelectScreen.timer++;
    Heading_Draw(0, (short)(g_SelectScreen.timer * -2), 1);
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

/* NONMATCHING (CC1PSX 2.95.2 -O2): 6 of 12 words, same size. */
int SelectState_EnterStageSelect(void)
{
    g_SelectScreen.state = SELECT_STATE_STAGE_SELECT;
    StagePreview_Upload(&g_SelectCursor[2]);
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 121 words, 16 bytes longer. */
int SelectState_StageSelect(void)
{
    int i;

    for (i = 0; i < 18; i++) {
        SelectMotion *m = &g_SelectIconGroup.icon[i].pos;
        m->vy += 1;
        if (m->y > 240)
            m->vy = 0;
        m->x += m->vx;
        m->y += m->vy;
    }
    if (g_SelectCursor[2].state == CURSOR_CHOOSING) {
        StageCursor_Input(&g_SelectCursor[2]);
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
    StagePanel_DrawName(g_SelectCursor[2].stage_id);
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

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 158 words, 20 bytes longer. */
int SelectState_IconsReturn(void)
{
    int s;

    g_SelectIconGroup.origin.y -= 10;
    Motion_EaseToward(&g_PanelSlot[2].x, &g_PanelSlot[2].home_x);
    g_SelectScreen.timer++;

    if ((PAD_PRESSED(g_SelectScreen.stage_owner ^ 1) & PAD_TRIANGLE) &&
        g_SelectScreen.stage_owner < 4 && g_GameType == 2)
        g_SelectScreen.stage_owner += 4;

    Heading_Draw(0, (short)(g_SelectScreen.timer * -2), 1);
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
        s = g_SelectScreen.stage_owner & 3;
        CharacterCursor_Init(&g_SelectCursor[s], g_PlayerCharacter[g_SelectCursor[s].side], &g_SelectIconGroup,
                             g_SelectCursor[s].side, CURSOR_CHOOSING, 99, &g_PanelSlot[g_SelectCursor[s].side]);
        g_SelectCursor[s].command_mode = 0;
        if (g_SelectScreen.stage_owner > 3) {
            s ^= 1;
            CharacterCursor_Init(&g_SelectCursor[s], g_PlayerCharacter[g_SelectCursor[s].side], &g_SelectIconGroup,
                                 g_SelectCursor[s].side, CURSOR_CHOOSING, 99, &g_PanelSlot[g_SelectCursor[s].side]);
            g_SelectCursor[s].command_mode = 0;
        }
        g_SelectScreen.state = SELECT_STATE_CHOOSING;
    }
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 7 words, same size. */
int SelectState_BeginExit(void)
{
    g_SelectScreen.state = SELECT_STATE_EXIT_FADE;
    g_SelectScreen.fade_timer = 0;
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 115 words, 28 bytes shorter. */
int SelectState_ExitFade(void)
{
    int other;

    if (!g_SelectScreen.exiting) {
        Xa_RequestFade(15);
        g_SelectScreen.exiting = 1;
        g_SelectScreen.fade_timer = 0;
        if (g_GameType == 2) {
            g_SelectScreen.exit_state = 0x12; g_SelectScreen.exit_mode = 0;
        } else if (g_GameType == 1) {
            g_SelectScreen.exit_state = 0x0E; g_SelectScreen.exit_mode = 0;
        } else if (g_GameType == 4) {
            g_SelectScreen.exit_state = 0x18; g_SelectScreen.exit_mode = 1;
        } else {
            g_SelectScreen.exit_state = 0x16; g_SelectScreen.exit_mode = 0;
        }
    }

    if (g_GameType == 2 && !g_ChallengerFlag) {
        IconGrid_Draw(&g_SelectIconGroup);
        PlayerPanel_Draw(&g_SelectCursor[0]);
        PlayerPanel_Draw(&g_SelectCursor[1]);
        StagePanel_DrawPreview(&g_PanelSlot[2]);
        StagePanel_DrawName(g_SelectCursor[2].stage_id);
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

/* NONMATCHING (CC1PSX 2.95.2 -O2): 12 of 84 words, 8 bytes shorter. */
int Challenger_Begin(void)
{
    int i;

    Sfx_Play(0x202, -1, -1, -1);
    g_ChallengerFlag = 1;
    g_SelectScreen.state = SELECT_STATE_CHALLENGER_SLIDE;
    g_SelectScreen.timer = 0;
    IconGrid_ClearCursorBits(&g_SelectIconGroup);

    g_SelectIconGroup.origin.home_y = 46;
    g_SelectIconGroup.origin.home_x = (s16)IconGroup_OriginX_VS;
    Motion_AccelToward(&g_SelectIconGroup.origin.x, &g_SelectIconGroup.origin.vx,
                       &g_SelectIconGroup.origin.home_x, 40, 0);
    for (i = 0; i < 18; i++) {
        SelectMotion *m = &g_SelectIconGroup.icon[i].pos;
        m->home_x = m->x;
        m->home_y = m->y;
        m->vx = (i & 1) ? (s16)((rand() & 15) + 8) : (s16)(-8 - (rand() & 15));
    }
    g_PanelSlot[0].home_y = 0;
    g_PanelSlot[1].home_y = 0;
    g_PanelSlot[0].home_x = PanelSlot_X_BySide[0];
    g_PanelSlot[1].home_x = PanelSlot_X_BySide[2];
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 134 words, 40 bytes longer. */
int SelectState_Challenger(void)
{
    int i, active = g_ActiveSide, other = g_ActiveSide ^ 1;
    SelectMotion *o = &g_SelectIconGroup.origin;

    Motion_DecayVelocity(&o->vx);
    Motion_AccelToward(&o->x, &o->vx, &o->home_x, 2, 0);
    o->x += o->vx;
    o->y += o->vy;
    Motion_EaseToward(&o->x, &o->home_x);
    for (i = 0; i < 18; i++) {
        SelectMotion *m = &g_SelectIconGroup.icon[i].pos;
        Motion_DecayVelocity(&m->vx);
        Motion_AccelToward(&m->x, &m->vx, &m->home_x, 2, 0);
        m->x += m->vx;
        m->y += m->vy;
    }
    Motion_EaseToward(&g_PanelSlot[0].x, &g_PanelSlot[0].home_x);
    Motion_EaseToward(&g_PanelSlot[1].x, &g_PanelSlot[1].home_x);
    PlayerPanel_Draw(&g_SelectCursor[other]);
    PlayerPanel_Draw(&g_SelectCursor[active]);
    IconGrid_Draw(&g_SelectIconGroup);
    PanelBackground_Draw();

    g_SelectScreen.timer += g_FrameStep;
    if (g_SelectScreen.timer > 31) {
        g_PlayerCharacter[active] = g_SelectCursor[active].index;
        SelectCursors_Setup();
        g_SelectCursor[other].state = CURSOR_CHOOSING;
        for (i = 0; i < 18; i++)
            g_SelectIconGroup.icon[i].pos.x = g_SelectIconGroup.icon[i].pos.home_x;
        return 0;
    }
    return 1;
}
