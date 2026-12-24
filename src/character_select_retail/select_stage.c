/* Retail USA Character Select (BUST2.BIN entry 5): stage select. */
#include "bag2_select_externals.h"

extern s8 StageRing_StageIds[16];      /* 800960F8 */
extern TimSprite StagePreviewSprites[13];   /* 800964F0 */
extern TimSprite SelectUiSprites[11];   /* 80096820 */
extern const char *Retail_StageNamePtrs[13];   /* 80096B90 */
extern int IconGroup_OriginX_VS;

#define RING_SLOTS     13
#define RING_RANDOM    12

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 110 words, 16 bytes longer. */
int StageSelect_Open(void)
{
    int i, r;
    SelectCursor *st = &g_SelectCursor[2];

    g_SelectIconGroup.origin.home_x = g_SelectIconGroup.origin.x;
    g_SelectIconGroup.origin.home_y = g_SelectIconGroup.origin.y;
    for (i = 0; i < 18; i++) {
        SelectMotion *m = &g_SelectIconGroup.icon[i].pos;
        m->home_x = m->x;
        m->home_y = m->y;
        m->vx = (s16)((rand() & 31) - 16);
        r = rand();
        m->vy = (s16)((r / 24) * 24 - r);
    }
    g_PanelSlot[2].home_y = 79;
    g_PanelSlot[2].y = -21;
    st->state = CURSOR_CHOOSING;
    g_PanelSlot[2].x = g_SelectIconGroup.origin.x - 93;
    st->stage_id = StageRing_StageIds[st->index];

    g_SelectScreen.stage_mask |= 0x800;
    if (g_SelectCursor[0].index != 11 && g_SelectCursor[1].index != 11) {
        g_SelectScreen.stage_mask &= ~0x800u;
        if (st->stage_id == 11) {
            st->index = 0;
            st->stage_id = 0;
        }
    }
    g_PanelSlot[2].home_x = g_PanelSlot[2].x;
    StagePreview_Upload(st);
    Portrait_Upload(&g_SelectCursor[0]);
    Portrait_Upload(&g_SelectCursor[1]);
    g_SelectScreen.state = SELECT_STATE_TO_STAGE_SELECT;
    g_SelectScreen.timer = 0;
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 23 words, same size. */
int StageSelect_Cancel(void)
{
    int i;
    for (i = 0; i < 18; i++) {
        g_SelectIconGroup.icon[i].pos.x = g_SelectIconGroup.icon[i].pos.home_x;
        g_SelectIconGroup.icon[i].pos.y = g_SelectIconGroup.icon[i].pos.home_y;
    }
    g_PanelSlot[2].home_y = -101;
    g_SelectScreen.state = SELECT_STATE_BACK_TO_CHARACTERS;
    g_SelectScreen.timer = 0;
    g_PanelSlot[2].home_x = g_PanelSlot[2].x;
    return 1;
}

static void ring_step(SelectCursor *st, int dir)
{
    st->prev_index = st->index;
    do {
        st->index += dir;
        if (st->index > RING_SLOTS - 1) st->index = 0;
        if (st->index < 0) st->index = RING_SLOTS - 1;
    } while ((g_SelectScreen.stage_mask & (1u << StageRing_StageIds[st->index])) == 0);
    st->stage_id = StageRing_StageIds[st->index];
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 425 words, 1040 bytes shorter. */
int StageCursor_Input(SelectCursor *st)
{
    int i, players = (g_GameType == 2) ? 2 : 1, side = g_ActiveSide, changed = 0;
    s8 old;
    unsigned r;

    for (i = 0; i < players; i++) {
        u16 p = PAD_PRESSED(side);
        if (p & PAD_RIGHT) { ring_step(st, +1); changed = 1; }
        if (p & PAD_LEFT)  { ring_step(st, -1); changed = 1; }
        if ((p & PAD_CROSS) || (p & PAD_CIRCLE)) {
            st->anim_timer = 0;
            st->state = CURSOR_DECIDED;
            Sfx_Play(0x201, -1, -1, -1);
        }
        side = g_ActiveSide ^ 1;
    }

    if (((PAD_HELD(0) | PAD_HELD(1)) & (PAD_RIGHT | PAD_LEFT)) == 0) {
        st->repeat_timer[0] = 0;
        st->repeat_step[0] = 1;
    } else {
        st->repeat_timer[0] += st->repeat_step[0];
        if ((s8)st->repeat_timer[0] > 14) {
            st->repeat_timer[0] = 0;
            if ((PAD_HELD(0) | PAD_HELD(1)) & PAD_RIGHT) { ring_step(st, +1); changed = 1; }
            if ((PAD_HELD(0) | PAD_HELD(1)) & PAD_LEFT)  { ring_step(st, -1); changed = 1; }
        }
    }

    if (st->index == RING_RANDOM && (g_SelectFrameCounter & 3) == 3) {
        old = st->stage_id;
        do {

            r = (unsigned)rand() % 12;
            st->stage_id = StageRing_StageIds[r];
        } while ((g_SelectScreen.stage_mask & (1u << st->stage_id)) == 0 || st->stage_id == old);
        changed = 1;
    }
    if (changed) {
        if (st->index != RING_RANDOM && st->prev_index != RING_RANDOM)
            Sfx_Play(0x200, -1, -1, -1);
        StagePreview_Upload(st);
    }
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 30 words, 24 bytes longer. */
int StagePreview_Upload(SelectCursor *st)
{
    TimSprite *dst = &StagePreviewSprites[0];

    LoadImage(dst->pixel_rect, StagePreviewSprites[st->stage_id].pixel_data);
    LoadImage2(dst->clut_rect, StagePreviewSprites[st->stage_id].clut_data);
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 340 words, 144 bytes longer. */
int StagePanel_DrawPreview(SelectMotion *panel)
{
    SelectCursor *st = &g_SelectCursor[2];
    TimSprite *img = &StagePreviewSprites[0];
    DR_TPAGE *mode;
    SPRT *s;
    s16 x = panel->x, y = panel->y;
    u32 *p;

    if (st->anim_timer < 8) {
        int k = st->anim_timer & 7;
        st->anim_timer++;
        y = panel->y + (g_SinTable[k * 0x200 + 0x400] >> 10);
        x = panel->x + (g_SinTable[k * 0x200] >> 10);
    }
    p = g_PrimNext; g_PrimNext = p + 7;
    mode = (DR_TPAGE *)p; s = (SPRT *)(p + 2);
    SetSprt(s);
    s->r0 = s->g0 = s->b0 = 0x80;
    s->x0 = x; s->y0 = y;
    s->u0 = img->u; s->v0 = img->v; s->clut = img->clut;
    s->w = img->w; s->h = img->h;
    SetDrawTPage(mode, 1, 1, img->tpage);
    OT_LINK(OT_SLOT(0xF0), s);
    OT_LINK(OT_SLOT(0xF0), mode);

    {
        int sn = g_SinTable[(g_SelectFrameCounter & 0x3F) * 0x40];
        int cs = g_SinTable[(g_SelectFrameCounter & 0x3F) * 0x40 + 0x400];
        u8 sr = (u8)(sn * 0x77 >> 12), sg = (u8)(sn * 7 >> 12), sb = (u8)(sn * 0x6F >> 12);
        u8 cr = (u8)(cs * 0x77 >> 12), cg = (u8)(cs * 7 >> 12), cb = (u8)(cs * 0x6F >> 12);

        u8 Ar = 0x88 + sr, Ag = 0xF8 + sg, Ab = 0x90 + sb;
        u8 Br = 0x88 - sr, Bg = 0xF8 - sg, Bb = 0x90 - sb;
        u8 Cr = 0x88 + cr, Cg = 0xF8 + cg, Cb = 0x90 + cb;
        u8 Dr = 0x88 - cr, Dg = 0xF8 - cg, Db = 0x90 - cb;
        s16 x0 = x - 1, y0 = y - 1, right = x + img->w, x1 = right + 1, y1 = y + img->h;

        LineG2_Draw(Ar, Ag, Ab, Dr, Dg, Db, x0, y0, x1, y0, 0, OT_SLOT(0xF0));
        LineG2_Draw(Ar, Ag, Ab, Cr, Cg, Cb, x0, y0, x0, y1, 0, OT_SLOT(0xF0));
        LineG2_Draw(Ar, Ag, Ab, Cr, Cg, Cb, x - 2, y0, x - 2, y1, 0, OT_SLOT(0xF0));
        LineG2_Draw(Dr, Dg, Db, Br, Bg, Bb, x1, y0, x1, y1, 0, OT_SLOT(0xF0));
        LineG2_Draw(Dr, Dg, Db, Br, Bg, Bb, right + 2, y0, right + 2, y1, 0, OT_SLOT(0xF0));
        LineG2_Draw(Cr, Cg, Cb, Br, Bg, Bb, x0, y1, x1, y1, 0, OT_SLOT(0xF0));
    }
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 141 words, 36 bytes shorter. */
int StagePanel_DrawName(int stage_id)
{
    const char *name;
    int width, pulse;
    TimSprite *arrow = &SelectUiSprites[4];

    if (g_SelectCursor[2].index == RING_RANDOM)
        stage_id = 12;
    name = Retail_StageNamePtrs[stage_id];
    width = Font_TextWidth(name, 1);
    Font_DrawText(0x80, 0x80, 0x80,
                  (s16)(g_PanelSlot[2].x - ((width >> 1) - 93)),
                  (s16)(StagePreviewSprites[0].h + 81), 3, 0, 1, name);

    pulse = ((s16)g_SinTable[(g_SelectFrameCounter & 0x7F) * 0x20] >> 7) - 0x80;

    PolyFT4_DrawScaledCentered_Exe(pulse, pulse, 0x80, (s16)(g_PanelSlot[2].x + 1),
                          (s16)(StagePreviewSprites[0].h + 86), arrow->u, arrow->v, arrow->clut,
                          12, 12, arrow->tpage, 0x1000, 1, OT_SLOT(0x28));
    PolyFT4_DrawScaledCentered(pulse, pulse, 0x80, (s16)(g_PanelSlot[2].x + 185),
                               (s16)(StagePreviewSprites[0].h + 86), arrow->u, arrow->v, arrow->clut,
                               12, 12, arrow->tpage, 0x1000, 1, OT_SLOT(0x28));
    return 1;
}
