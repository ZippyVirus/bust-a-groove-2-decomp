/* Retail USA Character Select (BUST2.BIN entry 5): cursors, confirm and commit. */
#include "bag2_select_externals.h"

extern int MirrorGroupByObject[18];           /* 80096AA8 */
extern u16 CursorDirectionMasks[8];           /* 80096AF0 */
extern s8  Retail_StageIdentity[14];          /* 80096A94 */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 13 of 19 words, same size. */
int CharacterCursor_Init(SelectCursor *c, s8 index, SelectIconGroup *group, s8 side,
                         s8 state, s8 anim_timer, SelectMotion *panel)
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

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 270 words, 220 bytes shorter. */
int CharacterCursor_Input(SelectCursor *c)
{
    int side = c->side, k, target = 0, confirm = 0, choice = 0;
    u16 pressed = PAD_PRESSED(side), held = PAD_HELD(side);
    SelectIcon *icon, *up, *down;
    s8 cand[8];

    if (pressed & PAD_CROSS) {
        confirm = 1;
        choice = 1;
        if ((held & PAD_SELECT) || (held & PAD_START))
            choice = 2;
    }
    if (pressed & PAD_CIRCLE) {
        confirm = 1;
        choice = 2;
    }

    if (confirm) {
        if (g_SelectScreen.selectable_mask & (1u << c->index)) {
            Sfx_Play(0x201, -1, -1, -1);
            if (g_GameType == 4)
                c->command_mode = 0;
            c->costume = choice - 1;
            c->anim_timer = 0;
            g_SelectScreen.decide_time[side] = g_SelectFrameCounter;

            c->state = g_GameType == 4 ? CURSOR_DECIDED : CURSOR_COMMAND_MODE;
        }
        return 1;
    }

    icon = &c->group->icon[c->index];
    up   = &c->group->icon[icon->link_up - 1];
    down = &c->group->icon[icon->link_down - 1];
    cand[0] = icon->link_up;   cand[1] = icon->link_down;
    cand[2] = icon->link_left; cand[3] = icon->link_right;
    cand[4] = up->link_right;  cand[5] = up->link_left;
    cand[6] = down->link_right; cand[7] = down->link_left;

    for (k = 0; k < 8; k++)
        if ((pressed & CursorDirectionMasks[k]) == CursorDirectionMasks[k])
            target = cand[k];
    if ((pressed & PAD_UP) && (pressed & PAD_DOWN))
        target = 0;
    if ((pressed & PAD_LEFT) && (pressed & PAD_RIGHT))
        target = 0;

    for (k = 0; k < 8; k++) {
        if ((held & CursorDirectionMasks[k]) == CursorDirectionMasks[k]) {
            c->repeat_timer[k] += c->repeat_step[k];
            if ((s8)c->repeat_timer[k] > 12) {
                c->repeat_timer[k] = 0;
                if (++c->repeat_step[k] > 3)
                    c->repeat_step[k] = 3;
                if (held & CursorDirectionMasks[k])
                    target = cand[k];
            }
        } else {
            c->repeat_timer[k] = 0;
            c->repeat_step[k] = 1;
        }
    }

    if (target != 0 && (g_SelectScreen.unlocked_mask & (1u << (target - 1)))) {
        s8 prev = c->index;
        c->anim_timer = 0;
        c->index = target - 1;
        c->prev_index = prev;
        Portrait_Upload(c);
        Profile_FormatText(g_SelectCursor[g_ActiveSide].index);
        Sfx_Play(0x200, -1, -1, -1);
        for (k = 0; k < 8; k++)
            c->repeat_timer[k] = 0;
    }
    return 1;
}

__attribute__((noinline)) static int command_mode_step(SelectCursor *c, u16 buttons)
{
    if (buttons & PAD_UP)
        c->command_mode = (c->command_mode == 0) ? 2 : c->command_mode - 1;
    if (buttons & PAD_DOWN)
        c->command_mode = (c->command_mode < 2) ? c->command_mode + 1 : 0;
    return buttons & (PAD_UP | PAD_DOWN);
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 136 words, 212 bytes shorter. */
int CommandMode_Input(SelectCursor *c)
{
    int side = c->side, changed;
    u16 pressed = PAD_PRESSED(side), held = PAD_HELD(side);

    changed = command_mode_step(c, pressed);
    if ((held & (PAD_UP | PAD_DOWN)) == 0) {
        c->repeat_timer[0] = 0;
        c->repeat_step[0] = 1;
    } else {
        c->repeat_timer[0] += c->repeat_step[0];
        if ((s8)c->repeat_timer[0] > 14) {
            c->repeat_timer[0] = 0;
            changed |= command_mode_step(c, held);
        }
    }
    if (changed)
        Sfx_Play(0x200, -1, -1, -1);
    g_PlayerCommandMode[side] = c->command_mode;

    if ((pressed & PAD_CROSS) || (pressed & PAD_CIRCLE)) {
        Sfx_Play(0x201, -1, -1, -1);
        c->anim_timer = 0;
        c->state = CURSOR_DECIDED;
    }
    if (c->anim_timer > 8)
        CommandModeLabel_Draw(c, 0, 0, 0x80, 0x80);
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 37 words, 8 bytes shorter. */
int Selection_ApplyMirrorCostume(void)
{

    int later   = (g_SelectScreen.decide_time[0] < g_SelectScreen.decide_time[1]) ? 1 : 0;
    int earlier = later ^ 1;
    SelectCursor *e = &g_SelectCursor[earlier], *l = &g_SelectCursor[later];
    int ei=e->index, li=l->index;

    int eg = MirrorGroupByObject[ei];
    int lg = MirrorGroupByObject[li];

    if (e->costume == l->costume && e->state == CURSOR_DECIDED &&
        eg == lg)
        l->costume ^= 1;
    return 1;
}

__attribute__((noinline)) static void select_store_choices(void)
{
    g_PlayerCharacter[0] = g_SelectCursor[0].index;
    g_PlayerCostume[0]   = g_SelectCursor[0].costume;
    g_PlayerCharacter[1] = g_SelectCursor[1].index;
    g_PlayerCostume[1]   = g_SelectCursor[1].costume;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 8 of 107 words, 100 bytes shorter. */
int CharacterSelect_TryCommit(void)
{
    SelectCursor *p1 = &g_SelectCursor[0], *p2 = &g_SelectCursor[1];

    if (p1->state == CURSOR_CHOOSING || p2->state == CURSOR_CHOOSING || p1->state == CURSOR_COMMAND_MODE)
        return 0;
    if (p2->state == CURSOR_COMMAND_MODE)
        return 0;
    if (p1->anim_timer < 8 || p2->anim_timer < 8)
        return 0;

    if ((g_GameType != 2 || g_ChallengerFlag) && g_GameType != 3) {

        Selection_ApplyMirrorCostume();
        select_store_choices();

        g_StageId = g_RouteTable[(s8)g_RouteIndex * 17 + g_RouteNode];
        if (g_ChallengerFlag)
            g_GameType = 2;

        SelectState_BeginExit();
        return 1;
    }

    select_store_choices();
    Sfx_Play(0x202, -1, -1, -1);
    StageSelect_Open();
    return 0;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 6 of 59 words, same size. */
int StageSelect_TryCommit(void)
{
    SelectCursor *st = &g_SelectCursor[2];

    if (st->state != CURSOR_DECIDED || st->anim_timer <= 7)
        return 0;
    Selection_ApplyMirrorCostume();
    g_PlayerCharacter[0] = g_SelectCursor[0].index;
    g_PlayerCostume[0]   = g_SelectCursor[0].costume;
    g_PlayerCharacter[1] = g_SelectCursor[1].index;
    g_PlayerCostume[1]   = g_SelectCursor[1].costume;
    if (g_ChallengerFlag)
        g_GameType = 2;

    g_StageId = Retail_StageIdentity[st->stage_id];
    g_StageRandom = (st->index == 12);

    SelectState_BeginExit();
    return 1;
}
