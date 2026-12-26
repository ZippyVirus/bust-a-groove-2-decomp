/* Retail USA Character Select (BUST2.BIN entry 5): stage select. */
#include "bag2_select_externals.h"

extern s8 StageRing_StageIds[16];      /* 800960F8 */
extern TimSprite StagePreviewSprites[13];   /* 800964F0 */
extern TimSprite SelectUiSprites[11];   /* 80096820 */
extern const char *Retail_StageNamePtrs[13];   /* 80096B90 */
extern int IconGroup_OriginX_VS;

#define RING_SLOTS     13
#define RING_RANDOM    12

int StageSelect_Open(void)
{
    int i;
    SelectIcon *ic;

    g_SelectIconGroup.origin.home_x = g_SelectIconGroup.origin.x;
    g_SelectIconGroup.origin.home_y = g_SelectIconGroup.origin.y;
    for (i = 0, ic = g_SelectIconGroup.icon; i < 18; i++, ic++) {
        ic->pos.home_x = ic->pos.x;
        ic->pos.home_y = ic->pos.y;
        ic->pos.vx = (rand() & 31) - 16;
        ic->pos.vy = -(rand() % 24);
    }
    g_PanelSlot[2].y = -21;
    g_PanelSlot[2].home_y = 79;
    g_PanelSlot[2].home_x = g_PanelSlot[2].x = g_SelectIconGroup.origin.x - 93;
    g_StageCursor.state = CURSOR_CHOOSING;
    g_StageCursor.stage_id = StageRing_StageIds[g_StageCursor.index];

    g_SelectScreen.stage_mask |= 0x800;
    if (g_SelectCursor[0].index != 11 && g_SelectCursor[1].index != 11) {
        g_SelectScreen.stage_mask &= ~0x800;
        if (g_StageCursor.stage_id == 11) {
            g_StageCursor.index = 0;
            g_StageCursor.stage_id = 0;
        }
    }
    StagePreview_Upload(&g_StageCursor);
    Portrait_Upload(&g_SelectCursor[0]);
    Portrait_Upload(&g_SelectCursor[1]);
    g_SelectScreen.state = SELECT_STATE_TO_STAGE_SELECT;
    g_SelectScreen.timer = 0;
    return 1;
}

int StageSelect_Cancel(void)
{
    int i;
    SelectIcon *p = g_SelectIconGroup.icon;
    for (i = 0; i < 18; i++, p++) {
        p->pos.x = p->pos.home_x;
        p->pos.y = p->pos.home_y;
    }
    g_PanelSlot[2].home_x = g_PanelSlot[2].x;
    g_PanelSlot[2].home_y = -101;
    g_SelectScreen.state = SELECT_STATE_BACK_TO_CHARACTERS;
    g_SelectScreen.timer = 0;
    return 1;
}

int StageCursor_Input(SelectCursor *st)
{
    int changed = 0, players = 1;
    int side = g_ActiveSide;
    int i;
    s8 old;

    if (g_GameType == 2)
        players = 2;
    for (i = 0; i < players; i++) {
        if (PAD_PRESSED(side) & PAD_RIGHT) {
            st->prev_index = st->index;
            st->index++;
            if (st->index > RING_SLOTS - 1) st->index = 0;
            if (st->index < 0) st->index = RING_SLOTS - 1;
            while (!(g_SelectScreen.stage_mask & (1 << StageRing_StageIds[st->index]))) {
                st->index++;
                if (st->index > RING_SLOTS - 1) st->index = 0;
                if (st->index < 0) st->index = RING_SLOTS - 1;
            }
            st->stage_id = StageRing_StageIds[st->index];
            changed = 1;
        }
        if (PAD_PRESSED(side) & PAD_LEFT) {
            st->prev_index = st->index;
            st->index--;
            if (st->index > RING_SLOTS - 1) st->index = 0;
            if (st->index < 0) st->index = RING_SLOTS - 1;
            while (!(g_SelectScreen.stage_mask & (1 << StageRing_StageIds[st->index]))) {
                st->index--;
                if (st->index > RING_SLOTS - 1) st->index = 0;
                if (st->index < 0) st->index = RING_SLOTS - 1;
            }
            st->stage_id = StageRing_StageIds[st->index];
            changed = 1;
        }
        if ((PAD_PRESSED(side) & PAD_CROSS) || (PAD_PRESSED(side) & PAD_CIRCLE)) {
            st->anim_timer = 0;
            st->state = CURSOR_DECIDED;
            Sfx_Play(0x201, -1, -1, -1);
        }
        side = (s8)(g_ActiveSide ^ 1);
    }

    if ((PAD_HELD(0) & (PAD_RIGHT | PAD_LEFT)) || (PAD_HELD(1) & (PAD_RIGHT | PAD_LEFT))) {
        st->repeat_timer[0] += st->repeat_step[0];
        if ((s8)st->repeat_timer[0] > 14) {
            st->repeat_timer[0] = 0;
            if ((PAD_HELD(0) & PAD_RIGHT) || (PAD_HELD(1) & PAD_RIGHT)) {
                st->prev_index = st->index;
                st->index++;
                if (st->index > RING_SLOTS - 1) st->index = 0;
                if (st->index < 0) st->index = RING_SLOTS - 1;
                while (!(g_SelectScreen.stage_mask & (1 << StageRing_StageIds[st->index]))) {
                    st->index++;
                    if (st->index > RING_SLOTS - 1) st->index = 0;
                    if (st->index < 0) st->index = RING_SLOTS - 1;
                }
                st->stage_id = StageRing_StageIds[st->index];
                changed = 1;
            }
            if ((PAD_HELD(0) & PAD_LEFT) || (PAD_HELD(1) & PAD_LEFT)) {
                st->prev_index = st->index;
                st->index--;
                if (st->index > RING_SLOTS - 1) st->index = 0;
                if (st->index < 0) st->index = RING_SLOTS - 1;
                while (!(g_SelectScreen.stage_mask & (1 << StageRing_StageIds[st->index]))) {
                    st->index--;
                    if (st->index > RING_SLOTS - 1) st->index = 0;
                    if (st->index < 0) st->index = RING_SLOTS - 1;
                }
                st->stage_id = StageRing_StageIds[st->index];
                changed = 1;
            }
        }
    } else {
        st->repeat_timer[0] = 0;
        st->repeat_step[0] = 1;
    }

    if (st->index == RING_RANDOM && (g_SelectFrameCounter & 3) == 3) {
        old = st->stage_id;
        do {
            st->stage_id = StageRing_StageIds[rand() % 12];
        } while (!(g_SelectScreen.stage_mask & (1 << st->stage_id)) || old == st->stage_id);
        changed = 1;
    }
    if (changed) {
        if (st->index != RING_RANDOM && st->prev_index != RING_RANDOM)
            Sfx_Play(0x200, -1, -1, -1);
        StagePreview_Upload(st);
    }
    return 1;
}

int StagePreview_Upload(SelectCursor *st)
{
    int i = st->stage_id;

    LoadImage(StagePreviewSprites[0].pixel_rect, StagePreviewSprites[i].pixel_data);
    LoadImage2(StagePreviewSprites[0].clut_rect, StagePreviewSprites[i].clut_data);
    return 1;
}

int StagePanel_DrawPreview(SelectMotion *panel)
{
    int sn, cs;
    int x, y, w, h, x1, y1;
    u8 c0[3], c1[3], c2[3], c3[3];
    SelectPoint pos;

    pos = *(SelectPoint *)panel;
    if (g_StageCursor.anim_timer < 8) {
        pos.x = panel->x + (g_SinTable[(g_StageCursor.anim_timer << 9) & 0xFFF] >> 10);
        pos.y = panel->y + (g_SinTable[((g_StageCursor.anim_timer << 9) & 0xFFF) + 0x400] >> 10);
        g_StageCursor.anim_timer++;
    }
    {
    SPRT *s = (SPRT *)g_PrimNext;
    DR_TPAGE *mode = (DR_TPAGE *)s;
    u16 tpage;
    s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));
    g_PrimNext = (u32 *)(s + 1);
    SetSprt(s);
    tpage = StagePreviewSprites[0].tpage;
    s->r0 = 0x80; s->g0 = 0x80; s->b0 = 0x80;
    s->x0 = pos.x; s->y0 = pos.y;
    s->u0 = StagePreviewSprites[0].u; s->v0 = StagePreviewSprites[0].v;
    s->clut = StagePreviewSprites[0].clut;
    s->w = StagePreviewSprites[0].w; s->h = StagePreviewSprites[0].h;
    SetDrawTPage(mode, 1, 1, tpage);
    OT_LINK(OT_SLOT(0xF0), s);
    OT_LINK(OT_SLOT(0xF0), mode);
    }

    x = pos.x;
    y = pos.y;
    sn = g_SinTable[(g_SelectFrameCounter << 6) & 0xFFF];
    cs = g_SinTable[((g_SelectFrameCounter << 6) & 0xFFF) + 0x400];
    c0[0] = ((sn * 0x77) >> 12) + 0x88; c0[1] = ((sn * 7) >> 12) + 0xF8; c0[2] = ((sn * 0x6F) >> 12) + 0x90;
    c3[0] = 0x88 - ((sn * 0x77) >> 12); c3[1] = 0xF8 - ((sn * 7) >> 12); c3[2] = 0x90 - ((sn * 0x6F) >> 12);
    c1[0] = 0x88 - ((cs * 0x77) >> 12); c1[1] = 0xF8 - ((cs * 7) >> 12); c1[2] = 0x90 - ((cs * 0x6F) >> 12);
    c2[0] = ((cs * 0x77) >> 12) + 0x88; c2[1] = ((cs * 7) >> 12) + 0xF8; c2[2] = ((cs * 0x6F) >> 12) + 0x90;

    x1 = x + (u16)StagePreviewSprites[0].w;
    y1 = y + (u16)StagePreviewSprites[0].h;
    LineG2_Draw(c0[0], c0[1], c0[2], c1[0], c1[1], c1[2], x - 1, y - 1, x1 + 1, y - 1, 0, OT_SLOT(0xF0));
    LineG2_Draw(c0[0], c0[1], c0[2], c2[0], c2[1], c2[2], x - 1, y - 1, x - 1, y1, 0, OT_SLOT(0xF0));
    LineG2_Draw(c0[0], c0[1], c0[2], c2[0], c2[1], c2[2], x - 2, y - 1, x - 2, y1, 0, OT_SLOT(0xF0));
    LineG2_Draw(c1[0], c1[1], c1[2], c3[0], c3[1], c3[2], x1 + 1, y - 1, x1 + 1, y1, 0, OT_SLOT(0xF0));
    LineG2_Draw(c1[0], c1[1], c1[2], c3[0], c3[1], c3[2], x1 + 2, y - 1, x1 + 2, y1, 0, OT_SLOT(0xF0));
    LineG2_Draw(c2[0], c2[1], c2[2], c3[0], c3[1], c3[2], x - 1, y1, x1 + 1, y1, 0, OT_SLOT(0xF0));
    return 1;
}

int StagePanel_DrawName(int stage_id)
{

    if (g_StageCursor.index == RING_RANDOM)
        stage_id = 12;
    Font_DrawText(0x80, 0x80, 0x80, g_PanelSlot[2].x - (s16)((Font_TextWidth(Retail_StageNamePtrs[stage_id], 1) >> 1) - 93), StagePreviewSprites[0].h + 81, 3, 0, 1, Retail_StageNamePtrs[stage_id]);

    PolyFT4_DrawScaledCentered_Exe((g_SinTable[(g_SelectFrameCounter << 5) & 0xFFF] >> 7) - 0x80,
                          (g_SinTable[(g_SelectFrameCounter << 5) & 0xFFF] >> 7) - 0x80, 0x80, g_PanelSlot[2].x + 1,
                          StagePreviewSprites[0].h + 86, SelectUiSprites[4].u, SelectUiSprites[4].v, SelectUiSprites[4].clut,
                          12, 12, SelectUiSprites[4].tpage, 0x1000, 1, OT_SLOT(0x28));
    PolyFT4_DrawScaledCentered((g_SinTable[(g_SelectFrameCounter << 5) & 0xFFF] >> 7) - 0x80,
                          (g_SinTable[(g_SelectFrameCounter << 5) & 0xFFF] >> 7) - 0x80, 0x80, g_PanelSlot[2].x + 185,
                          StagePreviewSprites[0].h + 86, SelectUiSprites[4].u, SelectUiSprites[4].v, SelectUiSprites[4].clut,
                          12, 12, SelectUiSprites[4].tpage, 0x1000, 1, OT_SLOT(0x28));
    return 1;
}
