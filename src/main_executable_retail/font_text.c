/*
 * font_text.c -- the resident bitmap-font text routines (Main Executable).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59, 2026-11-01: Ghidra decompiler output reconciled with the
 * disassembly instruction by instruction), proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/font_text.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Runtime facts checked in DuckStation on the select screen:
 *   g_FontGlyphTables[0..2] = 800520D8, 800522BC, 800524A0; each table starts with the tag "SF",
 *   then the glyph height (font 0: 8, fonts 1 and 2: 10) and one pad byte, followed by
 *   96 three-byte records {u, v, width} for characters 0x20..0x7F (u == 0xFF: no glyph).
 *   Font 1 (the stats font) has digits and capitals but no '/' and no space glyph.
 *   g_FontSheets[0] clut 3C38 tpage 000E; g_FontSheets[1] clut 3C3B tpage 001C.
 */

typedef unsigned char  u8;
typedef unsigned short u16;
typedef short          s16;
typedef unsigned int   u32;

typedef struct TimSprite {                 /* 0x30 bytes, decomp/character_select bag2_select_types.h */
    char *name; s16 unk_04, vram_clut_x, vram_clut_y, vram_pixel_x, vram_pixel_y;
    u8 u, v; s16 w, h; u16 clut, tpage; void *clut_data, *pixel_data; s16 clut_rect[4], pixel_rect[4];
} TimSprite;

typedef struct FontGlyph { u8 u, v, width; } FontGlyph;
typedef struct FontGlyphTable {
    char tag[2];                           /* "SF" */
    u8 height;                             /* every glyph's height */
    u8 pad;
    FontGlyph glyph[96];                   /* characters 0x20..0x7F */
} FontGlyphTable;

extern FontGlyphTable *g_FontGlyphTables[3];   /* 8005F7A8 (BSS, moved by the relink) */
extern TimSprite g_FontSheet;                  /* 80052048, 80052078 */
extern u32 *g_PrimNext;                        /* 80052E10 */
extern u32 *g_OrderingTableTop;                /* 8006EE74: 4-entry table, drawn last */

void SetSprt(void *p);                         /* 8004AECC */
void SetSemiTrans(void *p, int on);            /* 8004AD9C */
void SetDrawTPage(void *p, int dfe, int dtd, int tpage);   /* 8004AF6C */
int  strlen(const char *s);                    /* 8004B59C */

#define FONT_MAX_CHARS   60
#define FONT_GAP_ADVANCE 9                     /* space, characters outside 0x21..0x7F, missing glyphs */

/* ------------------------------------------------------------------------ */
/* 8001F970  Font_DrawText                               Confirmed           */
/* One DR_TPAGE + SPRT pair (7 words) per glyph, both linked into slot 0 of the
 * top ordering table (the texture-page packet ends up in front of its sprite).
 * semi != 0 makes each sprite semi-transparent with blend mode semi - 1
 * (1: 50/50, 2: additive, 3: subtractive, 4: +25%).
 * QUIRK: palette >= 16 takes the CLUT of g_FontSheets[1] (palette - 16), but the
 * texture page always comes from g_FontSheets[0] (lhu 0x16 of 80052048).
 * Returns the advance in pixels (font 0 adds one pixel between glyphs).        */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 185 words, 12 bytes longer. */
typedef struct { unsigned addr : 24, len : 8; } P_TAG;
#define ADD_PRIM(ot, p) (((P_TAG *)(p))->addr = ((P_TAG *)(ot))->addr, ((P_TAG *)(ot))->addr = (u32)(p))
typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut; s16 w, h; } SPRT;
typedef struct { u32 tag, code[1]; } DR_TPAGE;

int Font_DrawText(u8 r, u8 g, u8 b, s16 x, s16 y, u16 palette, int semi, s16 font,
                  const char *text)
{
    int i, n, advance;
    const TimSprite *sheet;

    if (palette < 16) {
        sheet = &g_FontSheet;
    } else {
        sheet = &g_FontSheet;
        sheet++;
        palette -= 16;
    }
    n = strlen(text);
    if (n > FONT_MAX_CHARS)
        n = FONT_MAX_CHARS;
    advance = 0;
    for (i = 0; i < n; i++) {
        const u8 *glyph = (const u8 *)g_FontGlyphTables[font];
        int c = *(const u8 *)text;
                const TimSprite *page;
        DR_TPAGE *tp;
        SPRT *s;
        int tpage, height, width;

        if ((unsigned)(c - 0x21) >= 0x5F) {               /* space and non-ASCII */
            advance += FONT_GAP_ADVANCE;
            goto next;
        }
        height = glyph[2];
        c -= 0x20;
        glyph += c * 3 + 4;
        width = glyph[2];
        if (glyph[0] == 0xFF) {
            advance += FONT_GAP_ADVANCE;
            goto next;
        }
        tp = (DR_TPAGE *)g_PrimNext;
        s = (SPRT *)(tp + 1);
        g_PrimNext = (u32 *)(s + 1);
        SetSprt(s);
        page = &g_FontSheet;
        tpage = page->tpage;
        if (semi != 0) {
            SetSemiTrans(s, 1);
            tpage |= (semi - 1) << 5;
        }
        s->r0 = r;
        s->g0 = g;
        s->b0 = b;
        s->x0 = x + advance;
        s->y0 = y;
        s->u0 = glyph[0];
        s->v0 = glyph[1];
        s->clut = sheet->clut + palette * 0x40;  /* one CLUT row per palette */
        s->w = width;
        s->h = height;
        SetDrawTPage(tp, 1, 1, tpage);
        ADD_PRIM(g_OrderingTableTop, s);
        ADD_PRIM(g_OrderingTableTop, tp);
        if (font != 0)
            advance += width;
        else
            {
            int next = advance + 1;
            advance = next + width;
        }
    next:
        text++;
    }
    return advance;
}

/* ------------------------------------------------------------------------ */
/* 8001FD40  Font_TextWidth                              Confirmed           */
/* The advance Font_DrawText would produce, except that the overlay accents
 * ^ ~ ` { | } (drawn over the previous glyph) add nothing. No 60-char limit.    */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 17 of 57 words, same size. */
int Font_TextWidth(const char *text, unsigned font_)
{
    u8 font = font_;
    int width = 0;
    unsigned c;
    const FontGlyphTable *table;

    c = (u8)*text++;
    table = g_FontGlyphTables[font];
    while (c != 0) {
        const FontGlyph *glyph;
        int i;

        if (c - 0x21 >= 0x5F || (i = c - 0x20, glyph = &table->glyph[i])->u == 0xFF)
            width += FONT_GAP_ADVANCE;
        else if (c != '^' && c != '~' && c != '`' && c != '}' && c != '{' && c != '|') {
            if (font != 0)
                width += glyph->width;
            else
                {
                int next = width + 1;
                width = next + glyph->width;
            }
        }
        c = (u8)*text++;
    }
    return width;
}
