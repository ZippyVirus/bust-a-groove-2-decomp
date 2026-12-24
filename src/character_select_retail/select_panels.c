/* Retail USA Character Select (BUST2.BIN entry 5): player panels, names, profiles and headings. */
#include "bag2_select_externals.h"

extern TimSprite Retail_PortraitSprites[19];  /* 80096160 */
extern SelectColor Retail_PanelColors[18];    /* 80096118 */
extern SelectNameLabel Retail_NameLabels[18]; /* 80096B00 */
extern SelectProfile Retail_Profiles[18];     /* 80096BC4 */
extern TimSprite LabelSheets[4];              /* 80096760 */
extern TimSprite SelectUiSprites[11];         /* 80096820 */
extern const char s_MALE[];    /* 8008F744 */
extern const char s_FEMALE[];  /* 8008F74C */
extern const char s_BLANK[];   /* 8008F6C8 */
extern const char s_AGE[];     /* 8008F754 */
extern const char s_HGT[];     /* 8008F758 */
extern const char s_WGT[];     /* 8008F75C */
extern const char s_B[];     /* 8008F760 */
extern const char s_W[];     /* 8008F764 */
extern const char s_H[];     /* 8008F768 */

#define TXT_SEX    ((char *)0x80096F8C)
#define TXT_AGE    ((char *)0x80096F94)
#define TXT_HGT    ((char *)0x80096F9C)
#define TXT_WGT    ((char *)0x80096FA4)
#define TXT_B      ((char *)0x80096FAC)
#define TXT_W      ((char *)0x80096FB4)
#define TXT_H      ((char *)0x80096FBC)
#define TXT_UNIT_H ((char *)0x80096FC4)
#define TXT_UNIT_W ((char *)0x80096FC6)

#define NAME_OT 0x50

static SPRT *alloc_sprt(DR_TPAGE **mode_out)
{
    u32 *p = g_PrimNext;
    g_PrimNext = p + 7;
    *mode_out = (DR_TPAGE *)p;
    SetSprt(p + 2);
    return (SPRT *)(p + 2);
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 46 words, 44 bytes shorter. */
int Portrait_Upload(SelectCursor *c)
{
    TimSprite *slot = &Retail_PortraitSprites[c->side];
    TimSprite *img  = &Retail_PortraitSprites[c->index];

    slot->w = 152;
    slot->h = 240;
    slot->pixel_rect[2] = 76;
    slot->pixel_rect[3] = 240;
    LoadImage(slot->pixel_rect, img->pixel_data);
    LoadImage2(slot->clut_rect, img->clut_data);
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 10 of 256 words, 24 bytes shorter. */
int PlayerPanel_Draw(SelectCursor *c)
{
    int side = c->side, wob, a;

    u8 shade = 0x20;
    SelectColor rgb;
    TimSprite *slot = &Retail_PortraitSprites[side];

    slot->w = 152;
    slot->h = 240;
    slot->pixel_rect[2] = 128;
    slot->pixel_rect[3] = 256;
    if (g_SelectScreen.selectable_mask & (1u << c->index))
        shade = 0x80;

    rgb.r = Retail_PanelColors[c->index].r;
    rgb.g = Retail_PanelColors[c->index].g;
    rgb.b = Retail_PanelColors[c->index].b;

    if (c->anim_timer < 9) {
        if (c->state == CURSOR_COMMAND_MODE) {
            PlayerPanel_DrawCommandMode(c, &rgb.r);
            PlayerTag_Draw(c, 0, 0, 0x1000, 0x1000);
        } else if (c->state == CURSOR_CHOOSING) {
            PlayerPanel_DrawChoosing(c, &rgb.r, shade);
            PlayerTag_Draw(c, (side * 2 - 1) * c->anim_timer * 4, 0, 0x1000, 0x1000);
        } else if (c->state == CURSOR_DECIDED) {
            PlayerPanel_DrawDecided(c);
            PlayerTag_Draw(c, 0, 0, 0x1000, 0x1000);
        }
        a = c->anim_timer * 0x80 + 0xC00;
        NameLabel_Draw(side, c->index, 0, 0, a, shade);
    } else {
        DR_TPAGE *mode;
        SPRT *s = alloc_sprt(&mode);
        s->r0 = s->g0 = s->b0 = shade;
        s->x0 = c->panel->x; s->y0 = c->panel->y;
        s->u0 = slot->u; s->v0 = slot->v; s->clut = slot->clut;
        s->w = slot->w; s->h = slot->h;
        SetDrawTPage(mode, 1, 1, slot->tpage);
        OT_LINK(OT_SLOT(0x190), s);
        OT_LINK(OT_SLOT(0x190), mode);

        wob = (int)(u16)g_SinTable[((g_SelectFrameCounter * 0x40 + side * 0x400) & 0xFFF) + 0x400] << 16;
        if (c->state == CURSOR_DECIDED) {
            PlayerTag_Draw(c, 0, 0, 0x1000, 0x1000);
        } else {
            a = wob >> 21;
            PlayerTag_Draw(c, 0, wob >> 26, a + 0x1000, 0x1000 - a);
        }
        NameLabel_Draw(side, c->index, 0, 0, 0x1000, shade);
    }

    Tile_Draw(rgb.r, rgb.g, rgb.b, c->panel->x, c->panel->y,
              Retail_PortraitSprites[side].w, Retail_PortraitSprites[side].h, 0, OT_SLOT(0x1B8));
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 126 words, 152 bytes shorter. */
int PlayerPanel_DrawChoosing(SelectCursor *c, u8 *rgb_out, u8 shade)
{
    TimSprite *slot = &Retail_PortraitSprites[c->side];
    int t = c->anim_timer, k, v;

    Sprite_DrawWaveStrips(shade, shade, shade, c->panel->x, c->panel->y,
                          slot->u, slot->v, slot->clut, slot->w, slot->h, slot->tpage,
                          0, 240, (8 - t) >> 1, OT_SLOT(0x190));

    for (k = 0; k < 3; k++) {
        v = (&Retail_PanelColors[c->index].r)[k] * t + (&Retail_PanelColors[c->prev_index].r)[k] * (8 - t);
        rgb_out[k] = (u8)(v / 8);
    }
    c->anim_timer++;
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 137 words, 24 bytes longer. */
int PlayerPanel_DrawCommandMode(SelectCursor *c, u8 *rgb_out)
{
    TimSprite *slot = &Retail_PortraitSprites[c->side];
    TimSprite *banner = &SelectUiSprites[9];
    DR_TPAGE *mode;
    SPRT *s = alloc_sprt(&mode);
    int grow = c->anim_timer * 16;

    s->r0 = s->g0 = s->b0 = 0x80;
    s->x0 = c->panel->x; s->y0 = c->panel->y;
    s->u0 = slot->u; s->v0 = slot->v; s->clut = slot->clut;
    s->w = slot->w; s->h = slot->h;
    SetDrawTPage(mode, 1, 1, slot->tpage);
    OT_LINK(OT_SLOT(0x190), s);
    OT_LINK(OT_SLOT(0x190), mode);

    CommandModeLabel_Draw(c, 0, ((u16)banner->h >> 1) - (((u16)banner->h * grow) >> 8), 0x80, grow);
    rgb_out[0] = Retail_PanelColors[c->index].r;
    rgb_out[1] = Retail_PanelColors[c->index].g;
    rgb_out[2] = Retail_PanelColors[c->index].b;
    c->prev_index = c->index;
    c->anim_timer++;
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 110 words, same size. */
int PlayerPanel_DrawDecided(SelectCursor *c)
{
    TimSprite *slot = &Retail_PortraitSprites[c->side];
    int k = g_SelectCursor[c->side].anim_timer & 7;
    DR_TPAGE *mode;
    SPRT *s = alloc_sprt(&mode);

    s->r0 = s->g0 = s->b0 = 0x80;
    s->x0 = c->panel->x + (g_SinTable[k * 0x200] >> 10);
    s->y0 = c->panel->y + (g_SinTable[k * 0x200 + 0x400] >> 10);
    s->u0 = slot->u; s->v0 = slot->v; s->clut = slot->clut;
    s->w = slot->w; s->h = slot->h;
    SetDrawTPage(mode, 1, 1, slot->tpage);
    OT_LINK(OT_SLOT(0x190), s);
    OT_LINK(OT_SLOT(0x190), mode);
    c->anim_timer++;
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 216 words, 180 bytes shorter. */
int NameLabel_Draw(int side, int object, int dx, int dy, int scale, u8 shade)
{
    SelectNameLabel *lab = &Retail_NameLabels[object];      /* 800A24F0 */

    TimSprite *sheet = &LabelSheets[lab->sheet];
    int x = side * 268 + 122 - (lab->w >> 1) + dx;
    int y = 199 - (lab->h >> 1) + dy;

    u16 clut = sheet->clut + (u16)((s8)g_SelectCursor[side].command_mode << 6);

    if (scale == 0x1000) {
        DR_TPAGE *mode;
        SPRT *s = alloc_sprt(&mode);
        s->r0 = s->g0 = s->b0 = shade;
        s->x0 = (s16)x; s->y0 = (s16)y;
        s->u0 = sheet->u + lab->u; s->v0 = sheet->v + lab->v;
        s->clut = clut;
        s->w = lab->w; s->h = lab->h;
        SetDrawTPage(mode, 1, 1, sheet->tpage);
        OT_LINK(OT_SLOT(NAME_OT), s);
        OT_LINK(OT_SLOT(NAME_OT), mode);
    } else {
        int sw = (lab->w * scale) >> 12;
        int sh = (lab->h * scale) >> 12;
        int sy;
        sy = y - ((lab->h - sh) >> 1);

        PolyFT4_DrawRect(shade, shade, shade,
                         x + ((lab->w - sw) >> 1), sy,
                         x + ((lab->w - sw) >> 1) + sw, sy + sh,
                         sheet->u + lab->u, sheet->v + lab->v, clut, lab->w, lab->h,
                         sheet->tpage, 1, OT_SLOT(NAME_OT));
    }
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 14 of 136 words, same size. */
int Profile_FormatText(s8 object)
{
    SelectProfile *p = &Retail_Profiles[object];            /* 800A2504 */
    int len;

    FormatDecimal(p->age, TXT_AGE, 8);
    FormatDecimal(p->height, TXT_HGT, 8);
    FormatDecimal(p->bust, TXT_B, 8);
    FormatDecimal(p->waist, TXT_W, 8);
    FormatDecimal(p->hip, TXT_H, 8);
    if (p->sex == 0)       strncpy(TXT_SEX, s_MALE, 5);
    else if (p->sex == 1)  strncpy(TXT_SEX, s_FEMALE, 7);
    else if (p->sex == -1) strncpy(TXT_SEX, s_BLANK, 2);

    FormatDecimal(p->weight_x10, TXT_WGT, 8);
    len = strlen(TXT_WGT);
    if (p->weight_x10 > 0) {
        if ((p->weight_x10 % 10) == 0) {
            TXT_WGT[len - 1] = TXT_WGT[len];
        } else {
            TXT_WGT[len + 1] = TXT_WGT[len];
            TXT_WGT[len] = TXT_WGT[len - 1];
            TXT_WGT[len - 1] = '.';
        }
    }

    TXT_UNIT_W[0] = 'b'; TXT_UNIT_H[0] = 'a'; TXT_UNIT_H[1] = 0; TXT_UNIT_W[1] = 0;
    if (object == 11) { TXT_UNIT_H[0] = 'm'; TXT_UNIT_W[0] = 't'; }
    if (object == 15) { TXT_UNIT_W[0] = 0; }
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 13 of 86 words, 20 bytes longer. */
int FormatDecimal(s16 value, char *buf, s8 size)
{
    int i, j, pos;

    if (value < 0) {
        if (value == -2) { buf[0] = buf[1] = buf[2] = 'd'; buf[3] = 0; return 0; }
        if (value == -1) { buf[0] = buf[1] = buf[2] = '?'; buf[3] = 0; return 0; }

    }

    buf[size - 1] = 0;
    pos = size - 2;
    if (pos > 0) {
        buf[pos] = '0' + value % 10;
        value /= 10;
        while (value > 0 && --pos > 0) {
            buf[pos] = '0' + value % 10;
            value /= 10;
        }
    }
    for (i = 0, j = pos; buf[j] != 0; i++, j++)
        buf[i] = buf[j];
    buf[i] = buf[j];
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 8 of 497 words, 264 bytes shorter. */
int Profile_Draw(void)
{
    TimSprite *frame = &SelectUiSprites[7];                /* 80093FF4 */
    int L = g_ActiveSide * (0xBD - frame->w);
    int base = L + 0xA5;
    DR_TPAGE *mode;
    SPRT *s;

    int k = 0x80;

    Font_DrawText(k, k, k, base, 0x52, 3, 0, 1, s_AGE);
    Font_DrawText(k, k, k, base, 0x60, 3, 0, 1, s_HGT);
    Font_DrawText(k, k, k, base, 0x6E, 3, 0, 1, s_WGT);
    Font_DrawText(k, k, k, base, 0x7C, 3, 0, 1, s_B);
    Font_DrawText(k, k, k, base, 0x8A, 3, 0, 1, s_W);
    Font_DrawText(k, k, k, base, 0x97, 3, 0, 1, s_H);

    Font_DrawText(k, k, k, L + 0x108 - Font_TextWidth(TXT_AGE, 1), 0x52, 3, 0, 1, TXT_AGE);
    Font_DrawText(k, k, k, L + 0x108 - Font_TextWidth(TXT_HGT, 1), 0x60, 3, 0, 1, TXT_HGT);
    Font_DrawText(k, k, k, L + 0x108, 0x60, 3, 0, 1, TXT_UNIT_H);
    Font_DrawText(k, k, k, L + 0x108 - Font_TextWidth(TXT_WGT, 1), 0x6E, 3, 0, 1, TXT_WGT);
    Font_DrawText(k, k, k, L + 0x108, 0x6E, 3, 0, 1, TXT_UNIT_W);
    if (TXT_B[0] == '?') {
        Font_DrawText(k, k, k, L + 0x108 - Font_TextWidth(TXT_B, 1), 0x7C, 3, 0, 1, TXT_B);
        Font_DrawText(k, k, k, L + 0x108 - Font_TextWidth(TXT_W, 1), 0x8A, 3, 0, 1, TXT_W);
        Font_DrawText(k, k, k, L + 0x108 - Font_TextWidth(TXT_H, 1), 0x97, 3, 0, 1, TXT_H);
    } else {
        Font_DrawText(k, k, k, L + 0xF7 - (Font_TextWidth(TXT_B, 1) >> 1), 0x7C, 3, 0, 1, TXT_B);
        Font_DrawText(k, k, k, L + 0xF7 - (Font_TextWidth(TXT_W, 1) >> 1), 0x8A, 3, 0, 1, TXT_W);
        Font_DrawText(k, k, k, L + 0xF7 - (Font_TextWidth(TXT_H, 1) >> 1), 0x97, 3, 0, 1, TXT_H);
    }

    Font_DrawText(k, k, k,
                  g_ActiveSide * (0xBD - frame->w) + 0xA2 + (frame->w >> 1) - (Font_TextWidth(TXT_SEX, 1) >> 1),
                  0xA5, 3, 0, 1, TXT_SEX);

    s = alloc_sprt(&mode);
    s->r0 = s->g0 = s->b0 = 0x80;
    s->x0 = (s16)(g_ActiveSide * (0xBC - frame->w) + 0xA3);
    s->y0 = 0x4B;
    s->u0 = frame->u; s->v0 = frame->v; s->clut = frame->clut;
    s->w = frame->w; s->h = frame->h;
    SetDrawTPage(mode, 1, 1, frame->tpage);
    OT_LINK(OT_SLOT(0x78), s);
    OT_LINK(OT_SLOT(0x78), mode);
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 93 words, 4 bytes longer. */
int Heading_Draw(s16 dx, s16 dy, s8 variant)
{
    TimSprite *h = &SelectUiSprites[3];
    DR_TPAGE *mode;
    SPRT *s = alloc_sprt(&mode);

    SetSemiTrans(s, 1);
    s->r0 = s->g0 = s->b0 = 0x80;
    s->x0 = dx - 0x67 + g_SelectIconGroup.origin.x;
    s->y0 = dy + 16;                                         /* 80094934 */
    s->u0 = h->u; s->v0 = h->v + variant * 20;
    s->clut = h->clut;
    s->w = 208; s->h = 20;
    SetDrawTPage(mode, 1, 1, h->tpage);
    OT_LINK(OT_SLOT(0x28), s);
    OT_LINK(OT_SLOT(0x28), mode);
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 8 of 62 words, 8 bytes shorter. */
int PlayerTag_Draw(SelectCursor *c, int dx, int dy, int scale_x, int scale_y)
{
    TimSprite *t = &SelectUiSprites[1];
    int x = dx + c->side * 184 + 116;
    PolyFT4_DrawRect(0x80, 0x80, 0x80, x, dy + 42,
                     x + ((scale_x * 0x60) >> 12), dy + ((scale_y * 0x1C) >> 12) + 42,
                     t->u, t->v + c->side * 28, t->clut, 0x60, 0x1C, t->tpage, 1, OT_SLOT(0x28));
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 52 words, 4 bytes longer. */
int PanelBackground_Draw(void)
{
    s16 x = g_PanelSlot[0].x + 152;
    s16 w = g_PanelSlot[1].x - g_PanelSlot[0].x - 151;
    Tile_Draw(0x60, 0xB8, 0xE8, x, 34, w, 240, 0, OT_SLOT(0x140));
    Tile_Draw(0xBC, 0xDB, 0xF2, x, 0, w, 34, 0, OT_SLOT(0x140));
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 163 words, 84 bytes shorter. */
int CommandModeLabel_Draw(SelectCursor *c, int dx, int dy, int scale_x, int scale_y)
{
    TimSprite *b = &SelectUiSprites[9];
    int x = c->side * 364 + dx + 19;
    u16 clut = b->clut + (u16)((s8)c->command_mode << 6);

    if (scale_x == 0x80 && scale_y == 0x80) {
        DR_TPAGE *mode;
        SPRT *s = alloc_sprt(&mode);
        SetSemiTrans(s, 1);
        s->r0 = s->g0 = s->b0 = 0x80;
        s->x0 = (s16)x; s->y0 = (s16)(dy + 99);
        s->u0 = b->u; s->v0 = b->v; s->clut = clut;
        s->w = b->w; s->h = b->h;
        SetDrawTPage(mode, 1, 1, b->tpage | 0x40);
        OT_LINK(OT_SLOT(0x28), s);
        OT_LINK(OT_SLOT(0x28), mode);
    } else {
        PolyFT4_DrawRect(0x80, 0x80, 0x80, x, dy + 99,
                         x + ((b->w * scale_x) >> 7), dy + ((b->h * scale_y) >> 7) + 99,
                         b->u, b->v, clut, b->w, b->h, b->tpage, 3, OT_SLOT(0x28));
    }
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 30 of 35 words, same size. */
int CenterEmblem_Draw(int scale, int angle)
{
    TimSprite *e = &SelectUiSprites[2];
    PolyFT4_DrawRotScaled(0x80, 0x80, 0x80, 256, 209, e->u, e->v, e->clut, 83, 63,
                          e->tpage, scale, (u16)angle, 0, OT_SLOT(0xC8));
    return 1;
}
