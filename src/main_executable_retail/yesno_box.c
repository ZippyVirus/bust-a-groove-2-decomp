/*
 * yesno_box.c -- the resident YES/NO question box (Main Executable 80026AC8..80027A7C).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/yesno_box.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Who uses it: the memory-card menus and the save/continue questions of Game Flow state 32
 * (AutoSave_Run 80024EA0 and its neighbours 8002414C, 80025844, 80026038). Each question:
 *   Dialog_OpenYesNo();                     once, when the question appears
 *   every frame:  r = Dialog_UpdateYesNo(s); Dialog_DrawYesNo();   until r != -1
 *   the caller stores r in g_DialogResult (0 = YES, 1 = NO).
 *
 * How the box looks: a 9-slice window (Dialog_DrawFrame). Four 8x8 corner sprites, four 8x8 edge
 * tiles stretched along the sides, and a flat light-grey fill (216,216,216) inside. All texels come
 * from the font sheet's page (g_FontSheets[0] u/v + offsets, CLUT row 10 of g_FontSheets[1]).
 * Inside sit two 43x8 label sprites, YES above NO; the one under the cursor uses CLUT row 13,
 * the other row 12.
 *
 * Opening animation: the box starts at 0x0 and grows 11 px wide and 2 px tall per frame up to
 * 46x10 (the inner size; the frame adds 8 px on each side, 62x26 on screen at x 356, y 166).
 * Frames: 0x0, 11x2, 22x4, 33x6, 44x8, then 46x10 (clamped) and the box is open (state 2).
 *
 * Every primitive is linked into bucket 0 of a 4096-entry reverse ordering table
 * (ClearOTagR). AddPrim prepends, so the primitive added LAST is drawn FIRST: the
 * frame (added after the labels) is drawn under them.
 */

typedef unsigned char  u8;
typedef signed char    s8;
typedef unsigned short u16;
typedef short          s16;
typedef unsigned int   u32;

typedef struct TimSprite {                 /* 0x30 bytes, as in font_text.c */
    char *name; s16 unk_04, vram_clut_x, vram_clut_y, vram_pixel_x, vram_pixel_y;
    u8 u, v; s16 w, h; u16 clut, tpage; void *clut_data, *pixel_data; s16 clut_rect[4], pixel_rect[4];
} TimSprite;

/* PsyQ libgpu packet layouts */
typedef struct { u32 tag; u32 code; } DR_TPAGE;
typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut; s16 w, h; } SPRT;
typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0, x1, y1, x2, y2, x3, y3; } POLY_F4;
typedef struct {
    u32 tag; u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
} POLY_FT4;

/* The box record (Confirmed: every field's reader and writer is in this file). */
typedef struct YesNoBox {
    s8  state;      /* +0x00  1 opening (growing), 2 open (reads the pad, drawn by Dialog_DrawYesNo) */
    u8  pad1;
    s16 x, y;       /* +0x02  top-left corner of the frame: 0x164, 0xA6 */
    s16 step_w;     /* +0x06  growth per frame; written as 16 bits, read as its low byte: 11 */
    s16 step_h;     /* +0x08  2 */
    s16 delay;      /* +0x0A  a negative value holds the box closed; nothing in the executable
                               ever sets it below 0 (Open writes 0), so the hold never happens */
    s8  restart;    /* +0x0C  set by Open: the first update zeroes the current size */
    u8  cur_w;      /* +0x0D  current inner size while opening */
    u8  cur_h;      /* +0x0E */
    u8  target_w;   /* +0x0F  final inner size: 46 */
    u8  target_h;   /* +0x10  10 */
} YesNoBox;

extern YesNoBox  g_DialogBox;               /* 80060A20 */
extern s8        g_DialogCursor;            /* 80060A3C  0 = YES, 1 = NO (Open puts it on NO) */
extern s8        g_DialogResult;            /* 80060A3D  the caller's answer; Open sets -1 */
extern u16       g_Pad[8];                 /* 8005FD60  per pad: [4*side] held, [4*side+1] newly pressed */
extern u8       *g_PrimNext;               /* 80052E10  packet allocator */
extern u32      *g_OrderingTable;          /* 8006EE88  this frame's main OT */
extern u32      *g_OrderingTableTop;       /* 8006EE74  4-entry table drawn last */
extern TimSprite g_FontSheet;              /* 80052048 */
extern TimSprite g_FontPalettes;           /* 80052078: its clut is palette 0 of the font */

void SetPolyF4(void *p);                                   /* 8004AE4C */
void SetPolyFT4(void *p);                                  /* 8004AE6C */
void SetSprt(void *p);                                     /* 8004AECC */
void SetSemiTrans(void *p, int on);                        /* 8004AD9C */
void SetDrawTPage(void *p, int dfe, int dtd, int tpage);   /* 8004AF6C */
int  Sfx_Play(int id, int left, int right, int pitch);     /* 8002D230 */

void Dialog_DrawFrame(int x, int y, int w, int h, u8 r, u8 g, u8 b, int unused);

#define PAD_CROSS 0x0040
#define PAD_UP    0x1000
#define PAD_DOWN  0x4000

#define SFX_CURSOR_DEFAULT 0x200           /* the select screen's cursor move sound */
#define SFX_CURSOR_ALT     0x18

#define CLUT_ROW            0x40           /* one CLUT row per palette: 16 colours x 4 bytes */
#define FRAME_PALETTE       10
#define LABEL_PALETTE       12
#define LABEL_PALETTE_LIT   13

typedef struct { unsigned addr : 24, len : 8; } P_TAG;
#define ADD_PRIM(ot, p) (((P_TAG *)(p))->addr = ((P_TAG *)(ot))->addr, ((P_TAG *)(ot))->addr = (u32)(p))

/* One sprite from the font sheet at texel (du, dv) of the sheet: a draw-mode packet and a SPRT from the packet
 * allocator, linked so that the draw mode comes first. 0x80 in r, g, b leaves the texture colours unchanged. */
#define FONT_SPRITE(r, g, b, sx, sy, du, dv, sw, sh, palette) { \
    SPRT *s = (SPRT *)g_PrimNext; \
    DR_TPAGE *tp = (DR_TPAGE *)s; \
    int tpage; \
    s = (SPRT *)(tp + 1); \
    g_PrimNext = (u8 *)(s + 1); \
    SetSprt(s); \
    tpage = font->tpage; \
    s->r0 = r; \
    s->g0 = g; \
    s->b0 = b; \
    s->x0 = sx; \
    s->y0 = sy; \
    s->u0 = font->u + du; \
    s->v0 = font->v + dv; \
    s->clut = g_FontPalettes.clut + (palette) * CLUT_ROW; \
    s->w = sw; \
    s->h = sh; \
    SetDrawTPage(tp, 1, 1, tpage); \
    ADD_PRIM(g_OrderingTable, s); \
    ADD_PRIM(g_OrderingTable, tp); \
}

/* ------------------------------------------------------------------------ */
/* 80026AC8  Dialog_OpenYesNo                            Confirmed           */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 7 of 24 words, same size. */
void Dialog_OpenYesNo(void)
{
    g_DialogResult = -1;
    g_DialogCursor = 1;                     /* NO is the default answer */
    g_DialogBox.state = 1;
    g_DialogBox.x = 0x164;
    g_DialogBox.y = 0xA6;
    g_DialogBox.target_w = 0x2E;
    g_DialogBox.target_h = 0xA;
    g_DialogBox.step_w = 0xB;
    g_DialogBox.step_h = 2;
    g_DialogBox.restart = 1;
    g_DialogBox.delay = 0;
}

/* ------------------------------------------------------------------------ */
/* 80026B28  Dialog_UpdateYesNo                          Confirmed           */
/* Returns -1 while the question is open, else the cursor (0 YES, 1 NO) on
 * Cross from pad 1 or pad 2. alt_sound (low byte) picks sound 0x18 for the
 * cursor instead of 0x200. Up stops at YES, Down at NO, without a sound.  */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 6 of 155 words, 56 bytes shorter. */
int Dialog_UpdateYesNo(int alt_sound)
{
    u8 alt = (u8)alt_sound;
    YesNoBox *box = &g_DialogBox;

    switch (box->state) {
    case 1:
        if (box->restart != 0) {
            if (box->delay >= 0) {
                box->restart = 0;
                box->cur_w = 0;
                box->cur_h = 0;
            }
            break;
        }
        Dialog_DrawFrame(box->x, box->y, box->cur_w, box->cur_h, 0x80, 0x80, 0x80, 0);
        box->cur_w += box->step_w;         /* 8-bit sum: a wrap past 255 does not clamp */
        if (box->cur_w >= box->target_w)
            box->cur_w = box->target_w;
        box->cur_h += box->step_h;
        if (box->cur_h >= box->target_h)
            box->cur_h = box->target_h;
        if (box->cur_w == box->target_w && box->cur_h == box->target_h)
            box->state++;
        break;
    case 2:
        if ((g_Pad[1] & PAD_CROSS) || (g_Pad[5] & PAD_CROSS))
            return g_DialogCursor;
        if ((g_Pad[1] & PAD_UP) || (g_Pad[5] & PAD_UP)) {
            if (g_DialogCursor == 0) {
                g_DialogCursor = 0;
            } else {
                g_DialogCursor--;
                if (alt)
                    Sfx_Play(SFX_CURSOR_ALT, -1, -1, -1);
                else
                    Sfx_Play(SFX_CURSOR_DEFAULT, -1, -1, -1);
            }
        }
        if ((g_Pad[1] & PAD_DOWN) || (g_Pad[5] & PAD_DOWN)) {
            if (g_DialogCursor == 1) {
                g_DialogCursor = 1;
            } else {
                g_DialogCursor++;
                if (alt)
                    Sfx_Play(SFX_CURSOR_ALT, -1, -1, -1);
                else
                    Sfx_Play(SFX_CURSOR_DEFAULT, -1, -1, -1);
            }
        }
        break;
    }
    return -1;
}

/* ------------------------------------------------------------------------ */
/* 80026D94  Dialog_DrawYesNo                            Confirmed           */
/* Once the box is open (state >= 2): the YES and NO labels, then the frame. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 179 words, 276 bytes shorter. */
void Dialog_DrawYesNo(void)
{
    TimSprite *font = &g_FontSheet;
    YesNoBox *box = &g_DialogBox;
    int palette;

    if (box->state < 2)
        return;
    palette = LABEL_PALETTE_LIT;
    if (g_DialogCursor != 0)
        palette = LABEL_PALETTE;
    FONT_SPRITE(0x80, 0x80, 0x80, box->x + 8, box->y + 3, 0x80, 0x70, 0x2B, 8, palette);     /* YES */
    palette = LABEL_PALETTE;
    if (g_DialogCursor != 0)
        palette = LABEL_PALETTE_LIT;
    FONT_SPRITE(0x80, 0x80, 0x80, box->x + 8, box->y + 14, 0x80, 0x78, 0x2B, 8, palette);    /* NO */
    Dialog_DrawFrame(box->x, box->y, box->target_w, box->target_h, 0x80, 0x80, 0x80, 0);
}

/* ------------------------------------------------------------------------ */
/* 80027060  Prim_FillRect                               Confirmed           */
/* A flat opaque rectangle (POLY_F4) linked into bucket 0 of the main
 * ordering table, or of the top table when top != 0.                       */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 13 of 76 words, 52 bytes shorter. */
void Prim_FillRect(u8 r, u8 g, u8 b, s16 x, s16 y, s16 w, s16 h, u8 top)
{
    POLY_F4 *p = (POLY_F4 *)g_PrimNext;

    g_PrimNext = (u8 *)(p + 1);
    SetPolyF4(p);
        p->r0 = r; p->g0 = g; p->b0 = b;
    p->x0 = p->x2 = x;
    p->x1 = p->x3 = x + w;
    p->y0 = p->y1 = y;
    p->y2 = p->y3 = y + h;
    SetSemiTrans(p, 0);
    if (top == 0)
        ADD_PRIM(g_OrderingTable, p);
    else
        ADD_PRIM(g_OrderingTableTop, p);
}

/* ------------------------------------------------------------------------ */
/* 80027190  Dialog_DrawFrame                            Confirmed           */
/* The 9-slice window around an inner w x h area whose top-left is (x+8, y+8).
 * r, g, b tint the corners and edges; the fill is always (216,216,216).
 * The eighth argument is passed (0) by both callers and never read.        */
void Prim_DrawTexturedQuad(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 tw, s16 th,
                           s16 w, s16 h, u16 tpage, int semi, int anchor, u32 *ot);

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 447 words, 928 bytes shorter. */
void Dialog_DrawFrame(int x, int y, int w, int h, u8 r, u8 g, u8 b, int unused)
{
    TimSprite *font = &g_FontSheet;

    Prim_FillRect(0xD8, 0xD8, 0xD8, x + 8, y + 8, w, h, 0);
    FONT_SPRITE(r, g, b, x,         y,         0x60, 0x70, 8, 8, FRAME_PALETTE);   /* top-left */
    FONT_SPRITE(r, g, b, x + w + 8, y,         0x78, 0x70, 8, 8, FRAME_PALETTE);   /* top-right */
    FONT_SPRITE(r, g, b, x,         y + h + 8, 0x40, 0x78, 8, 8, FRAME_PALETTE);   /* bottom-left */
    FONT_SPRITE(r, g, b, x + w + 8, y + h + 8, 0x58, 0x78, 8, 8, FRAME_PALETTE);   /* bottom-right */
    /* edges: one 8x8 tile stretched over the side's length: top, bottom, left, right */
    Prim_DrawTexturedQuad(r, g, b, x + 8, y, font->u + 0x68, font->v + 0x70,
                          g_FontPalettes.clut + FRAME_PALETTE * CLUT_ROW, 8, 8, w, 8, font->tpage, 0, 0, g_OrderingTable);
    Prim_DrawTexturedQuad(r, g, b, x + 8, y + h + 8, font->u + 0x48, font->v + 0x78,
                          g_FontPalettes.clut + FRAME_PALETTE * CLUT_ROW, 8, 8, w, 8, font->tpage, 0, 0, g_OrderingTable);
    Prim_DrawTexturedQuad(r, g, b, x, y + 8, font->u + 0x40, font->v + 0x70,
                          g_FontPalettes.clut + FRAME_PALETTE * CLUT_ROW, 8, 8, 8, h, font->tpage, 0, 0, g_OrderingTable);
    Prim_DrawTexturedQuad(r, g, b, x + w + 8, y + 8, font->u + 0x58, font->v + 0x70,
                          g_FontPalettes.clut + FRAME_PALETTE * CLUT_ROW, 8, 8, 8, h, font->tpage, 0, 0, g_OrderingTable);
}

/* ------------------------------------------------------------------------ */
/* 8002788C  Prim_DrawTexturedQuad                       Confirmed           */
/* A textured quad (POLY_FT4) that stretches the tw x th texels at (u, v) over
 * a w x h screen rectangle at (x, y). semi != 0: semi-transparent with blend
 * mode semi - 1 (0 50/50, 1 add, 2 subtract, 3 +25%). anchor != 0: x is the
 * texel area's centre and y its bottom (x += tw/2 - w/2, y += th - h).      */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 37 of 125 words, 60 bytes shorter. */
void Prim_DrawTexturedQuad(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 tw, s16 th,
                           s16 w, s16 h, u16 tpage, int semi, int anchor, u32 *ot)
{
    POLY_FT4 *p;

    if (anchor) {
        x = x + (tw >> 1) - (w >> 1);
        y = y + th - h;
    }
    p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext = (u8 *)(p + 1);
    SetPolyFT4(p);
    if (semi) {
        SetSemiTrans(p, 1);
        tpage |= (semi - 1) << 5;
    }
    p->r0 = r;
    p->g0 = g;
    p->b0 = b;
    p->u0 = p->u2 = u;
    p->v0 = p->v1 = v;
    p->u1 = p->u3 = u + tw;
    p->v2 = p->v3 = v + th;
    p->tpage = tpage;
    p->clut = clut;
    p->x0 = x;
    p->y0 = y;
    p->x1 = x + w;
    p->y1 = y;
    p->x2 = x;
    p->y2 = y + h;
    p->x3 = x + w;
    p->y3 = y + h;
    ADD_PRIM(ot, p);
}
