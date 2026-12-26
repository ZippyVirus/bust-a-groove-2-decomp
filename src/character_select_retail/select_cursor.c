/* Retail USA Character Select (BUST2.BIN entry 5): cursors, confirm and commit. */
#include "bag2_select_externals.h"

extern int MirrorGroupByObject[18];           /* 80096AA8 */
extern u16 CursorDirectionMasks[8];           /* 80096AF0 */
extern s8  Retail_StageIdentity[14];          /* 80096A94 */

int CharacterCursor_Init(SelectCursor *c, int index, SelectIconGroup *group, int side,
                         int state, int anim_timer, SelectMotion *panel)
{
    int k;

    c->index = index;
    c->group = group;
    c->side = side;
    c->state = state;
    c->panel = panel;
    c->anim_timer = anim_timer;
    for (k = 0; k < 8; k++) {
        c->repeat_timer[k] = 0;
        c->repeat_step[k] = 1;
    }

    return 1;
}

int CharacterCursor_Input(SelectCursor *c)
{
    int target = 0, confirm = 0, choice = 0;
    int side = c->side, k;
    SelectIconGroup *group = c->group;

    if (PAD_PRESSED(side) & PAD_CROSS) {
        confirm = 1;
        choice = 1;
        if ((PAD_HELD(side) & PAD_SELECT) || (PAD_HELD(side) & PAD_START))
            choice = 2;
    }
    if (PAD_PRESSED(side) & PAD_CIRCLE) {
        confirm = 1;
        choice = 2;
    }

    if (confirm) {
        if (g_SelectScreen.selectable_mask & (1 << c->index)) {
            Sfx_Play(0x201, -1, -1, -1);
            if (g_GameType == 4)
                c->command_mode = 0;
            c->costume = choice - 1;
            c->anim_timer = 0;
            g_SelectScreen.decide_time[side] = g_SelectFrameCounter;
            if (g_GameType == 4)
                c->state = CURSOR_DECIDED;
            else
                c->state = CURSOR_COMMAND_MODE;
        }
        return 1;
    } else {
        s8 cand[8] = {
            group->icon[c->index].link_up, group->icon[c->index].link_down,
            group->icon[c->index].link_left, group->icon[c->index].link_right,
            group->icon[group->icon[c->index].link_up - 1].link_right,
            group->icon[group->icon[c->index].link_up - 1].link_left,
            group->icon[group->icon[c->index].link_down - 1].link_right,
            group->icon[group->icon[c->index].link_down - 1].link_left
        };

        for (k = 0; k < 8; k++)
            if ((PAD_PRESSED(side) & CursorDirectionMasks[k]) == CursorDirectionMasks[k])
                target = cand[k];
        if ((PAD_PRESSED(side) & PAD_UP) && (PAD_PRESSED(side) & PAD_DOWN))
            target = 0;
        if ((PAD_PRESSED(side) & PAD_LEFT) && (PAD_PRESSED(side) & PAD_RIGHT))
            target = 0;

        for (k = 0; k < 8; k++) {
            if ((PAD_HELD(side) & CursorDirectionMasks[k]) == CursorDirectionMasks[k]) {
                c->repeat_timer[k] += c->repeat_step[k];
                if ((s8)c->repeat_timer[k] > 12) {
                    c->repeat_timer[k] = 0;
                    c->repeat_step[k]++;
                    if ((s8)c->repeat_step[k] > 3)
                        c->repeat_step[k] = 3;
                    if (PAD_HELD(side) & CursorDirectionMasks[k])
                        target = cand[k];
                }
            } else {
                c->repeat_timer[k] = 0;
                c->repeat_step[k] = 1;
            }
        }

        if (target != 0 && (g_SelectScreen.unlocked_mask & (1 << (target - 1)))) {
            c->anim_timer = 0;
            c->prev_index = c->index;
            c->index = target - 1;
            Portrait_Upload(c);
            Profile_FormatText(g_SelectCursor[g_ActiveSide].index);
            Sfx_Play(0x200, -1, -1, -1);
            for (k = 0; k < 8; k++)
                c->repeat_timer[k] = 0;
        }
    }
    return 1;
}

int CommandMode_Input(SelectCursor *c)
{
    int side = c->side;
    int changed = 0;

    if (PAD_PRESSED(side) & PAD_UP) {
        if (c->command_mode == 0) c->command_mode = 2;
        else c->command_mode--;
        changed = 1;
    }
    if (PAD_PRESSED(side) & PAD_DOWN) {
        if (c->command_mode < 2) c->command_mode++;
        else c->command_mode = 0;
        changed = 1;
    }
    if (PAD_HELD(side) & (PAD_UP | PAD_DOWN)) {
        c->repeat_timer[0] += c->repeat_step[0];
        if ((s8)c->repeat_timer[0] > 14) {
            c->repeat_timer[0] = 0;
            if (PAD_HELD(side) & PAD_UP) {
                if (c->command_mode == 0) c->command_mode = 2;
                else c->command_mode--;
                changed = 1;
            }
            if (PAD_HELD(side) & PAD_DOWN) {
                if (c->command_mode < 2) c->command_mode++;
                else c->command_mode = 0;
                changed = 1;
            }
        }
    } else {
        c->repeat_timer[0] = 0;
        c->repeat_step[0] = 1;
    }
    if (changed)
        Sfx_Play(0x200, -1, -1, -1);
    g_PlayerCommandMode[c->side] = c->command_mode;

    if ((PAD_PRESSED(side) & PAD_CROSS) || (PAD_PRESSED(side) & PAD_CIRCLE)) {
        Sfx_Play(0x201, -1, -1, -1);
        c->anim_timer = 0;
        c->state = CURSOR_DECIDED;
    }
    if (c->anim_timer > 8)
        CommandModeLabel_Draw(c, 0, 0, 0x80, 0x80);
    return 1;
}

int Selection_ApplyMirrorCostume(void)
{
    int later = g_SelectScreen.decide_time[0] < g_SelectScreen.decide_time[1];
    int earlier = later ^ 1;

    if (g_SelectCursor[earlier].costume == g_SelectCursor[later].costume &&
        g_SelectCursor[earlier].state == CURSOR_DECIDED &&
        MirrorGroupByObject[g_SelectCursor[earlier].index] == MirrorGroupByObject[g_SelectCursor[later].index])
        g_SelectCursor[later].costume ^= 1;
    return 1;
}

int CharacterSelect_TryCommit(void)
{
    if (g_SelectCursor[0].state == CURSOR_CHOOSING || g_SelectCursor[1].state == CURSOR_CHOOSING ||
        g_SelectCursor[0].state == CURSOR_COMMAND_MODE || g_SelectCursor[1].state == CURSOR_COMMAND_MODE)
        return 0;
    if (g_SelectCursor[0].anim_timer < 8 || g_SelectCursor[1].anim_timer < 8)
        return 0;

    if ((g_GameType == 2 && !g_ChallengerFlag) || g_GameType == 3) {
        g_PlayerCharacter[0] = g_SelectCursor[0].index;
        g_PlayerCostume[0]   = g_SelectCursor[0].costume;
        g_PlayerCharacter[1] = g_SelectCursor[1].index;
        g_PlayerCostume[1]   = g_SelectCursor[1].costume;
        Sfx_Play(0x202, -1, -1, -1);
        StageSelect_Open();
        return 0;
    }
    Selection_ApplyMirrorCostume();
    g_PlayerCharacter[0] = g_SelectCursor[0].index;
    g_PlayerCostume[0]   = g_SelectCursor[0].costume;
    g_PlayerCharacter[1] = g_SelectCursor[1].index;
    g_PlayerCostume[1]   = g_SelectCursor[1].costume;
    g_StageId = g_RouteTable[g_RouteIndex][g_RouteNode];
    if (g_ChallengerFlag)
        g_GameType = 2;

    SelectState_BeginExit();
    return 1;
}

int StageSelect_TryCommit(void)
{
    if (g_StageCursor.state != CURSOR_DECIDED || g_StageCursor.anim_timer < 8)
        return 0;
    Selection_ApplyMirrorCostume();
    g_PlayerCharacter[0] = g_SelectCursor[0].index;
    g_PlayerCostume[0]   = g_SelectCursor[0].costume;
    g_PlayerCharacter[1] = g_SelectCursor[1].index;
    g_PlayerCostume[1]   = g_SelectCursor[1].costume;
    if (g_ChallengerFlag)
        g_GameType = 2;

    g_StageId = Retail_StageIdentity[g_StageCursor.stage_id];
    g_StageRandom = 0;
    if (g_StageCursor.index == 12)
        g_StageRandom = 1;

    SelectState_BeginExit();
    return 1;
}
