/* Retail USA Character Select (BUST2.BIN entry 5): unlocks and the icon grid. */
#include "bag2_select_externals.h"

extern s16 Retail_Grid_ObjectIDs[5][4];    /* 800960D0 */
extern TimSprite SelectUiSprites[11];     /* 80096820 */

#define GRID_ROWS 5
#define GRID_COLS 4
#define ICON_COUNT 18
#define HIDDEN_Y 400

int CharacterSelect_LoadUnlocks(void)
{
    int i;
    s8 count;

    for (i = 0; i < 11; i++)
        g_SelectScreen.unlocked_mask |= 1 << i;
    g_SelectScreen.unlocked_mask = (g_SelectScreen.unlocked_mask & ~0x40)
        | (g_SaveFlags.unlocked[1] << 11) | (g_SaveFlags.unlocked[0] << 6)
        | (g_SaveFlags.unlocked[2] << 12) | (g_SaveFlags.unlocked[3] << 13)
        | (g_SaveFlags.unlocked[4] << 14) | (g_SaveFlags.unlocked[5] << 15)
        | (g_SaveFlags.unlocked[6] << 16) | (g_SaveFlags.unlocked[7] << 17);
    g_SelectScreen.stage_mask = (g_SelectScreen.unlocked_mask & 0xFFF) | 0x1000;
    for (i = 0, count = 0; i < 18; i++)
        if ((g_SelectScreen.unlocked_mask >> i) & 1)
            count++;

    g_SelectScreen.selectable_mask = g_SelectScreen.unlocked_mask;
    if (g_GameType == 4) {
        g_SelectScreen.selectable_mask = 0;
        for (i = 0; i < 18; i++)
            g_SelectScreen.selectable_mask |= g_SaveFlags.dance_view[i] << i;
    }
    g_SelectScreen.stage_mask &= ~0x800;
    return count;
}

int IconGroup_SetPosition(SelectMotion *origin, int x, int y)
{
    origin->x = x;
    origin->y = y;
    return 1;
}

int IconGrid_Initialize(SelectIcon *icons, void *unused_args, SelectIconUV *uv,
                        u16 tpage, u16 clut, u16 shade, u16 cursor_bits)
{
    int n, row, col;
    SelectIcon *ic, *p;

    for (ic = icons, n = 0; n < ICON_COUNT; ic++, n++) {
        *(SelectIconUV *)&ic->u = uv[n];
        ic->tpage = tpage;
        ic->clut = clut;
        ic->cursor_bits = cursor_bits;
        ic->object_id = n;
        ic->shade = shade;

        for (row = 0; row < GRID_ROWS; row++) {
            for (col = 0; col < GRID_COLS; col++)
                if (Retail_Grid_ObjectIDs[row][col] == n + 1)
                    break;
            if (col != GRID_COLS)
                break;
        }

        ic->link_up = Retail_Grid_ObjectIDs[row - 1][col];
        if (!(g_SelectScreen.unlocked_mask & (1 << (ic->link_up - 1))))
            ic->link_up *= -1;
        ic->link_down = Retail_Grid_ObjectIDs[row + 1][col];
        if (!(g_SelectScreen.unlocked_mask & (1 << (ic->link_down - 1))))
            ic->link_down *= -1;
        ic->link_left = Retail_Grid_ObjectIDs[row][col - 1];
        if (!(g_SelectScreen.unlocked_mask & (1 << (ic->link_left - 1))))
            ic->link_left *= -1;
        ic->link_right = Retail_Grid_ObjectIDs[row][col + 1];
        if (!(g_SelectScreen.unlocked_mask & (1 << (ic->link_right - 1))))
            ic->link_right *= -1;
        if (row == 0)
            ic->link_up = 0;
        if (row == GRID_ROWS - 1)
            ic->link_down = 0;
        if (col == 0)
            ic->link_left = 0;
        if (col == GRID_COLS - 1)
            ic->link_right = 0;

        if (!(g_SelectScreen.unlocked_mask & (1 << n))) {
            ic->u = 44;
            ic->v = 168;
            ic->w = 44;
            ic->h = 28;
        }
    }

    for (ic = icons, n = 0; n < ICON_COUNT; n++, ic++) {
        if (ic->link_down < 0) {
            p = ic;
            do
                p = &icons[-p->link_down - 1];
            while (p->link_down < 0);
            ic->link_down = p->link_down;
        }
        if (ic->link_up < 0) {
            p = ic;
            do
                p = &icons[-p->link_up - 1];
            while (p->link_up < 0);
            ic->link_up = p->link_up;
        }
        if (ic->link_right < 0) {
            p = ic;
            do
                p = &icons[-p->link_right - 1];
            while (p->link_right < 0);
            ic->link_right = p->link_right;
        }
        if (ic->link_left < 0) {
            p = ic;
            do
                p = &icons[-p->link_left - 1];
            while (p->link_left < 0);
            ic->link_left = p->link_left;
        }
    }

    for (row = 0; row < GRID_ROWS; row++)
        for (col = 0; col < GRID_COLS; col++)
            if (Retail_Grid_ObjectIDs[row][col] != 0) {
                icons[Retail_Grid_ObjectIDs[row][col] - 1].pos.x = col * 47 - 94;
                icons[Retail_Grid_ObjectIDs[row][col] - 1].pos.y = row * 28;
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

int Cursor_MarkIcon(SelectCursor *c)
{
    if (c->group == 0 || c->state != CURSOR_CHOOSING)
        return 0;
    c->group->icon[c->index].cursor_bits |= c->side + 1;
    return 1;
}

int IconGrid_Draw(SelectIconGroup *group)
{
    int n;
    SelectIcon *ic = group->icon;
    for (n = 0; n < ICON_COUNT; n++, ic++) {
        PolyFT4_DrawRect(ic->shade, ic->shade, ic->shade,
                         group->origin.x + ic->pos.x, group->origin.y + ic->pos.y,
                         group->origin.x + ic->pos.x + 44, group->origin.y + ic->pos.y + 28,
                         ic->u, ic->v, ic->clut, ic->w, ic->h, ic->tpage, 0, OT_SLOT(0xA0));
        if (ic->cursor_bits & 3)
            IconGrid_DrawCursor(group->origin.x + ic->pos.x, group->origin.y + ic->pos.y,
                                ic->cursor_bits & 1, (ic->cursor_bits & 2) >> 1);
    }
    return 1;
}

int IconGrid_DrawCursor(int x, int y, int p1, int p2)
{
    u8 c1[4], c2[4];
    int w = g_SinTable[(g_SelectFrameCounter << 6) & 0xFFF];

    c1[0] = ((w * 23) >> 11) - 0x76;
    c1[1] = ((w * 3) >> 11) + 0x12;
    c1[2] = ((w * 24) >> 13) + 0x24;
    c2[0] = ((-w * 5) >> 10) + 0x3C;
    c2[1] = (-w >> 8) + 0x30;
    c2[2] = ((-w * 7) >> 9) - 0x58;

    {
    SPRT *s = (SPRT *)g_PrimNext;
    DR_TPAGE *mode = (DR_TPAGE *)s;
    u16 tpage;
    s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));
    g_PrimNext = (u32 *)(s + 1);
    SetSprt(s);
    tpage = SelectUiSprites[6].tpage;
    s->r0 = c1[0] * p1 + c2[0] * p2; s->g0 = c1[1] * p1 + c2[1] * p2; s->b0 = c1[2] * p1 + c2[2] * p2;
    s->x0 = x; s->y0 = y;
    s->u0 = SelectUiSprites[6].u; s->v0 = SelectUiSprites[6].v;
    s->clut = SelectUiSprites[6].clut;
    s->w = 40; s->h = 24;
    SetDrawTPage(mode, 1, 1, tpage);
    OT_LINK(OT_SLOT(0x78), s);
    OT_LINK(OT_SLOT(0x78), mode);
    }
    if (p1) {
        {
        SPRT *s = (SPRT *)g_PrimNext;
        DR_TPAGE *mode = (DR_TPAGE *)s;
        u16 tpage;
        s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));
        g_PrimNext = (u32 *)(s + 1);
        SetSprt(s);
        tpage = SelectUiSprites[6].tpage;
        s->r0 = 0x80; s->g0 = 0x80; s->b0 = 0x80;
        s->x0 = x; s->y0 = y - 7;
        s->u0 = SelectUiSprites[6].u + 40; s->v0 = SelectUiSprites[6].v;
        s->clut = SelectUiSprites[6].clut;
        s->w = 20; s->h = 8;
        SetDrawTPage(mode, 1, 1, tpage);
        OT_LINK(OT_SLOT(0x28), s);
        OT_LINK(OT_SLOT(0x28), mode);
        }

    }
    if (p2) {
        {
        SPRT *s = (SPRT *)g_PrimNext;
        DR_TPAGE *mode = (DR_TPAGE *)s;
        u16 tpage;
        s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));
        g_PrimNext = (u32 *)(s + 1);
        SetSprt(s);
        tpage = SelectUiSprites[6].tpage;
        s->r0 = 0x80; s->g0 = 0x80; s->b0 = 0x80;
        s->x0 = x + 22; s->y0 = y - 7;
        s->u0 = SelectUiSprites[6].u + 40; s->v0 = SelectUiSprites[6].v + 8;
        s->clut = SelectUiSprites[6].clut;
        s->w = 20; s->h = 8;
        SetDrawTPage(mode, 1, 1, tpage);
        OT_LINK(OT_SLOT(0x28), s);
        OT_LINK(OT_SLOT(0x28), mode);
        }

    }
    return 1;
}
