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

#define TXT_SEX    g_ProfileText.sex
#define TXT_AGE    g_ProfileText.age
#define TXT_HGT    g_ProfileText.height
#define TXT_WGT    g_ProfileText.weight
#define TXT_B      g_ProfileText.bust
#define TXT_W      g_ProfileText.waist
#define TXT_H      g_ProfileText.hip
#define TXT_UNIT_H g_ProfileText.height_unit
#define TXT_UNIT_W g_ProfileText.weight_unit

#define NAME_OT 0x50

int Portrait_Upload(SelectCursor *c)
{
    int side = c->side;
    Retail_PortraitSprites[side].w = 152;
    Retail_PortraitSprites[side].h = 240;
    Retail_PortraitSprites[side].pixel_rect[2] = 76;
    Retail_PortraitSprites[side].pixel_rect[3] = 240;
    LoadImage(Retail_PortraitSprites[side].pixel_rect, Retail_PortraitSprites[c->index].pixel_data);
    LoadImage2(Retail_PortraitSprites[side].clut_rect, Retail_PortraitSprites[c->index].clut_data);
    return 1;
}

int PlayerPanel_Draw(SelectCursor *c)
{
    int side = c->side;
    u8 shade = 0x20;
    SelectColor rgb;

    Retail_PortraitSprites[side].w = 152;
    Retail_PortraitSprites[side].h = 240;
    Retail_PortraitSprites[side].pixel_rect[2] = 128;
    Retail_PortraitSprites[side].pixel_rect[3] = 256;
    if (g_SelectScreen.selectable_mask & (1 << c->index))
        shade = 0x80;
    rgb = Retail_PanelColors[c->index];

    if (c->anim_timer < 9) {
        switch (c->state) {
        case CURSOR_CHOOSING:
            PlayerPanel_DrawChoosing(c, &rgb.r, shade);
            PlayerTag_Draw(c, (c->side * 2 - 1) * (c->anim_timer << 2), 0, 0x1000, 0x1000);
            break;
        case CURSOR_COMMAND_MODE:
            PlayerPanel_DrawCommandMode(c, &rgb.r);
            PlayerTag_Draw(c, 0, 0, 0x1000, 0x1000);
            break;
        case CURSOR_DECIDED:
            PlayerPanel_DrawDecided(c);
            PlayerTag_Draw(c, 0, 0, 0x1000, 0x1000);
            break;
        }
        NameLabel_Draw(c->side, c->index, 0, 0, c->anim_timer * 0x80 + 0xC00, shade);
    } else {
        SPRT *s = (SPRT *)g_PrimNext;
        DR_TPAGE *mode = (DR_TPAGE *)s;
        u16 tpage;
        int wob;

        s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));
        g_PrimNext = (u32 *)(s + 1);
        SetSprt(s);
        tpage = Retail_PortraitSprites[side].tpage;
        s->r0 = shade; s->g0 = shade; s->b0 = shade;
        s->x0 = c->panel->x; s->y0 = c->panel->y;
        s->u0 = Retail_PortraitSprites[side].u; s->v0 = Retail_PortraitSprites[side].v;
        s->clut = Retail_PortraitSprites[side].clut;
        s->w = Retail_PortraitSprites[side].w; s->h = Retail_PortraitSprites[side].h;
        SetDrawTPage(mode, 1, 1, tpage);
        OT_LINK(OT_SLOT(0x190), s);
        OT_LINK(OT_SLOT(0x190), mode);

        wob = g_SinTable[(((g_SelectFrameCounter << 6) + (c->side << 10)) & 0xFFF) + 0x400];
        if (c->state == CURSOR_DECIDED)
            PlayerTag_Draw(c, 0, 0, 0x1000, 0x1000);
        else
            PlayerTag_Draw(c, 0, wob >> 10, (wob >> 5) + 0x1000, 0x1000 - (wob >> 5));
        NameLabel_Draw(c->side, c->index, 0, 0, 0x1000, shade);
    }

    Tile_Draw(rgb.r, rgb.g, rgb.b, c->panel->x, c->panel->y,
              (u16)Retail_PortraitSprites[side].w, (u16)Retail_PortraitSprites[side].h, 0, OT_SLOT(0x1B8));
    return 1;
}

int PlayerPanel_DrawChoosing(SelectCursor *c, u8 *rgb_out, u8 shade)
{
    Sprite_DrawWaveStrips(shade, shade, shade, c->panel->x, c->panel->y,
                          Retail_PortraitSprites[c->side].u, Retail_PortraitSprites[c->side].v,
                          Retail_PortraitSprites[c->side].clut, (u16)Retail_PortraitSprites[c->side].w,
                          (u16)Retail_PortraitSprites[c->side].h, Retail_PortraitSprites[c->side].tpage,
                          0, 240, (8 - c->anim_timer) >> 1, OT_SLOT(0x190));

    rgb_out[0] = (Retail_PanelColors[c->index].r * c->anim_timer +
                  Retail_PanelColors[c->prev_index].r * (8 - c->anim_timer)) / 8;
    rgb_out[1] = (Retail_PanelColors[c->index].g * c->anim_timer +
                  Retail_PanelColors[c->prev_index].g * (8 - c->anim_timer)) / 8;
    rgb_out[2] = (Retail_PanelColors[c->index].b * c->anim_timer +
                  Retail_PanelColors[c->prev_index].b * (8 - c->anim_timer)) / 8;
    c->anim_timer++;
    return 1;
}

int PlayerPanel_DrawCommandMode(SelectCursor *c, u8 *rgb_out)
{
    SPRT *s = (SPRT *)g_PrimNext;
    DR_TPAGE *mode = (DR_TPAGE *)s;
    u16 tpage;
    int side = c->side;

    s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));
    g_PrimNext = (u32 *)(s + 1);
    SetSprt(s);
    tpage = Retail_PortraitSprites[side].tpage;
    s->r0 = 0x80; s->g0 = 0x80; s->b0 = 0x80;
    s->x0 = c->panel->x; s->y0 = c->panel->y;
    s->u0 = Retail_PortraitSprites[side].u; s->v0 = Retail_PortraitSprites[side].v;
    s->clut = Retail_PortraitSprites[side].clut;
    s->w = Retail_PortraitSprites[side].w; s->h = Retail_PortraitSprites[side].h;
    SetDrawTPage(mode, 1, 1, tpage);
    OT_LINK(OT_SLOT(0x190), s);
    OT_LINK(OT_SLOT(0x190), mode);

    CommandModeLabel_Draw(c, 0, ((u16)SelectUiSprites[9].h >> 1) - (((u16)SelectUiSprites[9].h * (c->anim_timer << 4)) >> 8),
                          0x80, c->anim_timer << 4);
    rgb_out[0] = Retail_PanelColors[c->index].r;
    rgb_out[1] = Retail_PanelColors[c->index].g;
    rgb_out[2] = Retail_PanelColors[c->index].b;
    c->prev_index = c->index;
    c->anim_timer++;
    return 1;
}

int PlayerPanel_DrawDecided(SelectCursor *c)
{
    SPRT *s = (SPRT *)g_PrimNext;
    DR_TPAGE *mode = (DR_TPAGE *)s;
    u16 tpage;
    int side = c->side;

    s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));
    g_PrimNext = (u32 *)(s + 1);
    SetSprt(s);
    tpage = Retail_PortraitSprites[side].tpage;
    s->r0 = 0x80; s->g0 = 0x80; s->b0 = 0x80;
    s->x0 = c->panel->x + (g_SinTable[(g_SelectCursor[side].anim_timer << 9) & 0xFFF] >> 10);
    s->y0 = c->panel->y + (g_SinTable[((g_SelectCursor[side].anim_timer << 9) & 0xFFF) + 0x400] >> 10);
    s->u0 = Retail_PortraitSprites[side].u; s->v0 = Retail_PortraitSprites[side].v;
    s->clut = Retail_PortraitSprites[side].clut;
    s->w = Retail_PortraitSprites[side].w; s->h = Retail_PortraitSprites[side].h;
    SetDrawTPage(mode, 1, 1, tpage);
    OT_LINK(OT_SLOT(0x190), s);
    OT_LINK(OT_SLOT(0x190), mode);
    c->anim_timer++;
    return 1;
}

int NameLabel_Draw(int side, s16 object, int dx, int dy, int scale, u8 shade)
{
    SelectNameLabel *lab = &Retail_NameLabels[object];
    int x0 = side * 268 + 122;
    int x = x0 - (lab->w >> 1);
    int y = 199 - (lab->h >> 1);

    if (scale == 0x1000) {
        SPRT *s = (SPRT *)g_PrimNext;
        DR_TPAGE *mode = (DR_TPAGE *)s;
        u16 tpage;

        s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));
        g_PrimNext = (u32 *)(s + 1);
        SetSprt(s);
        tpage = LabelSheets[lab->sheet].tpage;
        s->r0 = shade; s->g0 = shade; s->b0 = shade;
        s->x0 = x + dx; s->y0 = y + dy;
        s->u0 = LabelSheets[lab->sheet].u + lab->u; s->v0 = LabelSheets[lab->sheet].v + lab->v;
        s->clut = LabelSheets[lab->sheet].clut + ((s8)g_SelectCursor[side].command_mode << 6);
        s->w = lab->w; s->h = lab->h;
        SetDrawTPage(mode, 1, 1, tpage);
        OT_LINK(OT_SLOT(NAME_OT), s);
        OT_LINK(OT_SLOT(NAME_OT), mode);
    } else {
        int sw = ((lab->w * scale) >> 12);
        int sh = ((lab->h * scale) >> 12);
        PolyFT4_DrawRect(shade, shade, shade,
                         x + dx + ((lab->w - sw) >> 1),
                         y + dy - ((lab->h - sh) >> 1),
                         x + dx + ((lab->w - sw) >> 1) + sw,
                         y + dy - ((lab->h - sh) >> 1) + sh,
                         LabelSheets[lab->sheet].u + lab->u, LabelSheets[lab->sheet].v + lab->v,
                         LabelSheets[lab->sheet].clut + ((s8)g_SelectCursor[side].command_mode << 6),
                         lab->w, lab->h, LabelSheets[lab->sheet].tpage, 1, OT_SLOT(NAME_OT));
    }
    return 1;
}

int Profile_FormatText(s8 object)
{
    int len;
    SelectProfile *p = &Retail_Profiles[object];

    FormatDecimal(p->age, TXT_AGE, 8);
    FormatDecimal(p->height, TXT_HGT, 8);
    FormatDecimal(p->bust, TXT_B, 8);
    FormatDecimal(p->waist, TXT_W, 8);
    FormatDecimal(p->hip, TXT_H, 8);
    switch (p->sex) {
    case 0:  strncpy(TXT_SEX, s_MALE, 5); break;
    case 1:  strncpy(TXT_SEX, s_FEMALE, 7); break;
    case -1: strncpy(TXT_SEX, s_BLANK, 2); break;
    }
    FormatDecimal(p->weight_x10, TXT_WGT, 8);
    len = strlen(TXT_WGT);
    if (object == 15)
        TXT_UNIT_W[0] = 0;
    if (p->weight_x10 > 0) {
        if ((s16)(p->weight_x10 % 10) == 0) {
            TXT_WGT[len - 1] = TXT_WGT[len];
        } else {
            TXT_WGT[len + 1] = TXT_WGT[len];
            TXT_WGT[len] = TXT_WGT[len - 1];
            TXT_WGT[len - 1] = '.';
        }
    }
    TXT_UNIT_H[0] = 'a'; TXT_UNIT_H[1] = 0; TXT_UNIT_W[0] = 'b'; TXT_UNIT_W[1] = 0;
    if (object == 11) {
        TXT_UNIT_H[0] = 'm';
        TXT_UNIT_W[0] = 't';
    }
    if (object == 15)
        TXT_UNIT_W[0] = 0;
    return 1;
}

int FormatDecimal(s16 value, s8 *buf, s8 size)
{
    int i, j;

    if (value < 0) {
        switch (value) {
        case -1:
            buf[0] = '?'; buf[1] = '?'; buf[2] = '?'; buf[3] = 0;
            return 0;
        case -2:
            buf[0] = 'd'; buf[1] = 'd'; buf[2] = 'd'; buf[3] = 0;
            return 0;
        }
    }
    buf[size - 1] = 0;
    for (i = size - 2; i > 0; i--) {
        u8 d = value % 10;
        buf[i] = d + '0';
        value /= 10;
        if (value <= 0) break;
    }
    for (j = 0; buf[i] != 0; j++, i++) buf[j] = buf[i];
    buf[j] = buf[i];
    return 1;
}

int Profile_Draw(void)
{
    SPRT *s;
    DR_TPAGE *mode;
    u16 tpage;
    int x;

    Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0xA5, 0x52, 3, 0, 1, s_AGE);
    Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0xA5, 0x60, 3, 0, 1, s_HGT);
    Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0xA5, 0x6E, 3, 0, 1, s_WGT);
    Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0xA5, 0x7C, 3, 0, 1, s_B);
    Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0xA5, 0x8A, 3, 0, 1, s_W);
    Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0xA5, 0x97, 3, 0, 1, s_H);
    Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0x108 - Font_TextWidth(TXT_AGE, 1), 0x52, 3, 0, 1, TXT_AGE);
    Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0x108 - Font_TextWidth(TXT_HGT, 1), 0x60, 3, 0, 1, TXT_HGT);
    Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0x108, 0x60, 3, 0, 1, TXT_UNIT_H);
    Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0x108 - Font_TextWidth(TXT_WGT, 1), 0x6E, 3, 0, 1, TXT_WGT);
    Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0x108, 0x6E, 3, 0, 1, TXT_UNIT_W);
    if (TXT_B[0] == '?') {
        Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0x108 - Font_TextWidth(TXT_B, 1), 0x7C, 3, 0, 1, TXT_B);
        Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0x108 - Font_TextWidth(TXT_W, 1), 0x8A, 3, 0, 1, TXT_W);
        Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0x108 - Font_TextWidth(TXT_H, 1), 0x97, 3, 0, 1, TXT_H);
    } else {
        Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0xF7 - (Font_TextWidth(TXT_B, 1) >> 1), 0x7C, 3, 0, 1, TXT_B);
        Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0xF7 - (Font_TextWidth(TXT_W, 1) >> 1), 0x8A, 3, 0, 1, TXT_W);
        Font_DrawText(0x80, 0x80, 0x80, g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w) + 0xF7 - (Font_TextWidth(TXT_H, 1) >> 1), 0x97, 3, 0, 1, TXT_H);
    }
    Font_DrawText(0x80, 0x80, 0x80, (int)((u32)(g_ActiveSide * (0xBD - (u16)SelectUiSprites[7].w)) + 0xA2) + ((u16)SelectUiSprites[7].w >> 1) - (Font_TextWidth(TXT_SEX, 1) >> 1), 0xA5, 3, 0, 1, TXT_SEX);
    s = (SPRT *)g_PrimNext;
    mode = (DR_TPAGE *)s;
    s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));
    g_PrimNext = (u32 *)(s + 1);
    SetSprt(s);
    tpage = SelectUiSprites[7].tpage;
    s->r0 = 0x80; s->g0 = 0x80; s->b0 = 0x80;
    s->x0 = g_ActiveSide * (0xBC - (u16)SelectUiSprites[7].w) + 0xA3; s->y0 = 0x4B;
    s->u0 = SelectUiSprites[7].u; s->v0 = SelectUiSprites[7].v;
    s->clut = SelectUiSprites[7].clut;
    s->w = SelectUiSprites[7].w; s->h = SelectUiSprites[7].h;
    SetDrawTPage(mode, 1, 1, tpage);
    OT_LINK(OT_SLOT(0x78), s);
    OT_LINK(OT_SLOT(0x78), mode);
    return 1;
}

int Heading_Draw(int dx, int dy, int variant)
{
    SPRT *s; DR_TPAGE *mode; u16 tpage;
    int x = dx - 0x67, x1;
    s = (SPRT *)g_PrimNext;
    mode = (DR_TPAGE *)s;
    s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));
    g_PrimNext = (u32 *)(s + 1);
    x1 = x + g_SelectIconGroup.origin.x;
    x = x1;
    SetSprt(s);
    tpage = SelectUiSprites[3].tpage;
    SetSemiTrans(s, 1);
    s->r0 = 0x80; s->g0 = 0x80; s->b0 = 0x80;
    s->x0 = x; s->y0 = dy + 16;
    s->u0 = SelectUiSprites[3].u; s->v0 = SelectUiSprites[3].v + variant * 20;
    s->clut = SelectUiSprites[3].clut;
    s->w = 208; s->h = 20;
    SetDrawTPage(mode, 1, 1, tpage);
    OT_LINK(OT_SLOT(0x28), s);
    OT_LINK(OT_SLOT(0x28), mode);
    return 1;
}

int PlayerTag_Draw(SelectCursor *c, int dx, int dy, int scale_x, int scale_y)
{
    int x0 = c->side * 184 + 0x74;
    int x1 = ((scale_x * 96) >> 12) + 0x74;
    int y1 = ((scale_y * 28) >> 12) + 0x2A;
    PolyFT4_DrawRect(0x80, 0x80, 0x80, dx + x0, dy + 0x2A,
                     dx + x1 + c->side * 184, dy + y1,
                     SelectUiSprites[1].u, SelectUiSprites[1].v + c->side * 28, SelectUiSprites[1].clut, 96, 28,
                     SelectUiSprites[1].tpage, 1, OT_SLOT(0x28));
    return 1;
}

int PanelBackground_Draw(void)
{
    Tile_Draw(0x60, 0xB8, 0xE8, g_PanelSlot[0].x + 152, 34, g_PanelSlot[1].x - g_PanelSlot[0].x - 151, 240, 0, OT_SLOT(0x140));
    Tile_Draw(0xBC, 0xDB, 0xF2, g_PanelSlot[0].x + 152, 0, g_PanelSlot[1].x - g_PanelSlot[0].x - 151, 34, 0, OT_SLOT(0x140));
    return 1;
}

int CommandModeLabel_Draw(SelectCursor *c, int dx, int dy, int scale_x, int scale_y)
{
    if (scale_x == 0x80 && scale_y == 0x80) {
        SPRT *s = (SPRT *)g_PrimNext;
        DR_TPAGE *mode = (DR_TPAGE *)s;
        u16 tpage;

        s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));
        g_PrimNext = (u32 *)(s + 1);
        SetSprt(s);
        tpage = SelectUiSprites[9].tpage;
        SetSemiTrans(s, 1);
        s->r0 = 0x80; s->g0 = 0x80; s->b0 = 0x80;
        s->x0 = c->side * 364 - -(dx + 19); s->y0 = dy + 99;
        s->u0 = SelectUiSprites[9].u; s->v0 = SelectUiSprites[9].v;
        s->clut = SelectUiSprites[9].clut + ((s8)c->command_mode << 6);
        s->w = SelectUiSprites[9].w; s->h = SelectUiSprites[9].h;
        SetDrawTPage(mode, 1, 1, tpage | 0x40);
        OT_LINK(OT_SLOT(0x28), s);
        OT_LINK(OT_SLOT(0x28), mode);
    } else {
        PolyFT4_DrawRect(0x80, 0x80, 0x80, c->side * 364 - -(dx + 19), dy + 99,
                         c->side * 364 - -(dx + 19) + (((u16)SelectUiSprites[9].w * scale_x) >> 7),
                         dy - -((((u16)SelectUiSprites[9].h * scale_y) >> 7) + 99),
                         SelectUiSprites[9].u, SelectUiSprites[9].v,
                         SelectUiSprites[9].clut + ((s8)c->command_mode << 6),
                         SelectUiSprites[9].w, SelectUiSprites[9].h, SelectUiSprites[9].tpage, 3, OT_SLOT(0x28));
    }
    return 1;
}

int CenterEmblem_Draw(int scale, int angle)
{
    PolyFT4_DrawRotScaled(0x80, 0x80, 0x80, 256, 209, SelectUiSprites[2].u, SelectUiSprites[2].v,
                          SelectUiSprites[2].clut, 83, 63, SelectUiSprites[2].tpage, scale, (u16)angle, 0,
                          OT_SLOT(0xC8));
    return 1;
}
