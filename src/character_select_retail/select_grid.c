/* Retail USA Character Select (BUST2.BIN entry 5): unlocks and the icon grid. */
#include "bag2_select_externals.h"

extern s16 Retail_Grid_ObjectIDs[5][4];    /* 800960D0 */
extern TimSprite SelectUiSprites[11];     /* 80096820 */

#define GRID_ROWS 5
#define GRID_COLS 4
#define ICON_COUNT 18
#define HIDDEN_Y 400
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 90 words, 116 bytes shorter. */
void CharacterSelect_LoadUnlocks(void)
{
    u32 mask, sel;
    int k;

    mask = (g_SelectScreen.unlocked_mask | 0x7BF) & ~0x40u;
    mask |= (u32)g_SaveUnlockFlags[0] << 6;
    mask |= (u32)g_SaveUnlockFlags[1] << 11;
    sel = mask
        | (u32)g_SaveUnlockFlags[2] << 12 | (u32)g_SaveUnlockFlags[3] << 13
        | (u32)g_SaveUnlockFlags[4] << 14 | (u32)g_SaveUnlockFlags[5] << 15
        | (u32)g_SaveUnlockFlags[6] << 16 | (u32)g_SaveUnlockFlags[7] << 17;

    g_SelectScreen.selectable_mask = sel;
    g_SelectScreen.unlocked_mask = sel;

    if (g_GameType == 4) {
        g_SelectScreen.selectable_mask = 0;
        for (k = 0; k < 18; k++)
            g_SelectScreen.selectable_mask |= (u32)g_SaveDanceViewFlags[k] << k;

    }

    g_SelectScreen.stage_mask = (mask & 0x7FF) | 0x1000u;
}

int IconGroup_SetPosition(SelectMotion *origin, s16 x, s16 y)
{
    origin->x = x;
    origin->y = y;
    return 1;
}

static s8 link_for(s16 neighbour_value)
{
    s8 v = (s8)neighbour_value;
    if ((g_SelectScreen.unlocked_mask & (1u << ((v - 1) & 31))) == 0)
        return (s8)-v;
    return v;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 296 words, 96 bytes longer. */
int IconGrid_Initialize(SelectIcon *icons, void *unused_args, SelectIconUV *uv,
                        u16 tpage, u16 clut, u8 shade, u8 cursor_bits)
{
    int n, row, col, k;
    SelectIcon *ic;

    for (n = 0; n < ICON_COUNT; n++) {
        ic = &icons[n];

        ic->u = uv[n].u; ic->v = uv[n].v; ic->w = uv[n].w; ic->h = uv[n].h;
        ic->tpage = tpage;
        ic->clut = clut;
        ic->cursor_bits = cursor_bits;
        ic->object_id = (s8)n;
        ic->shade = shade;
        ic->pos.y = HIDDEN_Y;

        for (row = 0; row < GRID_ROWS; row++) {
            for (col = 0; col < GRID_COLS; col++)
                if (Retail_Grid_ObjectIDs[row][col] == n + 1)
                    break;
            if (col != GRID_COLS)
                break;
        }

        ic->link_up    = link_for(row > 0 ? Retail_Grid_ObjectIDs[row - 1][col] : 0);
        ic->link_down  = link_for(row < GRID_ROWS - 1 ? Retail_Grid_ObjectIDs[row + 1][col] : 0);
        ic->link_left  = link_for(col > 0 ? Retail_Grid_ObjectIDs[row][col - 1] : 0);
        ic->link_right = link_for(col < GRID_COLS - 1 ? Retail_Grid_ObjectIDs[row][col + 1] : 0);

        if ((g_SelectScreen.unlocked_mask & (1u << n)) == 0) {
            ic->v = 168;
            ic->u = 44;
            ic->w = 44;
        }
    }

    for (n = 0; n < ICON_COUNT; n++) {
        ic = &icons[n];
        for (k = 0; k < GRID_ROWS && ic->link_down < 0; k++) ic->link_down = icons[-ic->link_down - 1].link_down;
        for (k = 0; k < GRID_ROWS && ic->link_up < 0; k++)   ic->link_up   = icons[-ic->link_up - 1].link_up;
        for (k = 0; k < GRID_ROWS && ic->link_right < 0; k++) ic->link_right = icons[-ic->link_right - 1].link_right;
        for (k = 0; k < GRID_ROWS && ic->link_left < 0; k++) ic->link_left = icons[-ic->link_left - 1].link_left;

        if (ic->link_down < 0 || ic->link_down == n + 1) ic->link_down = 0;
        if (ic->link_up < 0 || ic->link_up == n + 1) ic->link_up = 0;
        if (ic->link_right < 0 || ic->link_right == n + 1) ic->link_right = 0;
        if (ic->link_left < 0 || ic->link_left == n + 1) ic->link_left = 0;

    }

    for (row = 0; row < GRID_ROWS; row++)
        for (col = 0, k = -94; col < GRID_COLS; col++, k += 47) {
            s16 v = Retail_Grid_ObjectIDs[row][col];
            if (v != 0) {
                icons[v - 1].pos.x = (s16)k;
                icons[v - 1].pos.y = (s16)(row * 28);
            }
        }

    return 1;
}

int IconGrid_ClearCursorBits(SelectIconGroup *group)
{
    int n;
    for (n = ICON_COUNT - 1; n >= 0; n--)
        group->icon[n].cursor_bits = 0;
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 8 of 23 words, same size. */
int Cursor_MarkIcon(SelectCursor *c)
{
    if (c->group != 0 && c->state == CURSOR_CHOOSING) {
        c->group->icon[c->index].cursor_bits |= (u8)(c->side + 1);
        return 1;
    }
    return 0;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 69 words, 8 bytes longer. */
int IconGrid_Draw(SelectIconGroup *group)
{
    int n;
    for (n = 0; n < ICON_COUNT; n++) {
        SelectIcon *ic = &group->icon[n];
        int x = group->origin.x + ic->pos.x;
        int y = group->origin.y + ic->pos.y;
        PolyFT4_DrawRect(ic->shade, ic->shade, ic->shade, x, y, x + 44, y + 28,
                         ic->u, ic->v, ic->clut, ic->w, ic->h, ic->tpage, 0,
                         OT_SLOT(0xA0));
        if (ic->cursor_bits & 3)
            IconGrid_DrawCursor(x, y, ic->cursor_bits & 1, (ic->cursor_bits & 2) != 0);
    }
    return 1;
}

static __attribute__((noinline)) SPRT *alloc_sprt(DR_TPAGE **mode_out)
{
    u32 *p = g_PrimNext;
    g_PrimNext = p + 7;
    *mode_out = (DR_TPAGE *)p;
    SetSprt(p + 2);
    return (SPRT *)(p + 2);
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 263 words, 172 bytes shorter. */
int IconGrid_DrawCursor(s16 x, s16 y, int p1, int p2)
{
    TimSprite *f = &SelectUiSprites[6];
    DR_TPAGE *mode;
    SPRT *s;
    int w = g_SinTable[(g_SelectFrameCounter & 0x3F) * 0x40], k;

    s = alloc_sprt(&mode);

    {
        int r1 = ((w * 23) >> 11) - 0x76, g1 = ((w * 3) >> 11) + 18, b1 = ((w * 24) >> 13) + 36;
        int r2 = ((w * -5) >> 10) + 60, g2 = (-w >> 8) + 48, b2 = ((w * -7) >> 9) - 0x58;
        s->r0 = (u8)(r1 * p1 + r2 * p2);
        s->g0 = (u8)(g1 * p1 + g2 * p2);
        s->b0 = (u8)(b1 * p1 + b2 * p2);
    }
    s->x0 = x; s->y0 = y;
    s->u0 = f->u; s->v0 = f->v; s->clut = f->clut;
    s->w = 40; s->h = 24;
    SetDrawTPage(mode, 1, 1, f->tpage);
    OT_LINK(OT_SLOT(0x78), s);
    OT_LINK(OT_SLOT(0x78), mode);

    for (k = 0; k < 2; k++) {
        if (!(k ? p2 : p1))
            continue;
        s = alloc_sprt(&mode);
        s->r0 = s->g0 = s->b0 = 0x80;
        s->x0 = x + k * 22; s->y0 = y - 7;
        s->u0 = f->u + 40; s->v0 = f->v + k * 8; s->clut = f->clut;
        s->w = 20; s->h = 8;
        SetDrawTPage(mode, 1, 1, f->tpage);
        OT_LINK(OT_SLOT(0x28), s);
        OT_LINK(OT_SLOT(0x28), mode);
    }
    return 1;
}
