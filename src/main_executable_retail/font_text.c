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
extern TimSprite g_FontSheets[2];              /* 80052048, 80052078 */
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
int Font_DrawText(u8 r, u8 g, u8 b, s16 x, s16 y, u16 palette, int semi, s16 font,
                  const char *text)
{
    const TimSprite *sheet = &g_FontSheets[0];
    int n, advance = 0;

    if (palette >= 16) {
        sheet = &g_FontSheets[1];
        palette -= 16;
    }
    n = strlen(text);
    if (n > FONT_MAX_CHARS)
        n = FONT_MAX_CHARS;
    for (; n > 0; n--, text++) {
        const FontGlyphTable *table = g_FontGlyphTables[font];
        unsigned c = (u8)*text;
        const FontGlyph *glyph;
        u32 *p;
        u8 *sprt;
        u16 tpage;

        if (c - 0x21 >= 0x5F) {                       /* space and non-ASCII */
            advance += FONT_GAP_ADVANCE;
            continue;
        }
        glyph = &table->glyph[c - 0x20];
        if (glyph->u == 0xFF) {
            advance += FONT_GAP_ADVANCE;
            continue;
        }
        p = g_PrimNext;
        g_PrimNext = p + 7;
        sprt = (u8 *)(p + 2);
        SetSprt(sprt);
        tpage = g_FontSheets[0].tpage;
        if (semi != 0) {
            SetSemiTrans(sprt, 1);
            tpage |= (u16)((semi - 1) << 5);
        }
        sprt[4] = r; sprt[5] = g; sprt[6] = b;
        *(s16 *)(sprt + 8)  = x + advance;
        *(s16 *)(sprt + 10) = y;
        sprt[12] = glyph->u;
        sprt[13] = glyph->v;
        *(u16 *)(sprt + 16) = glyph->width;
        *(u16 *)(sprt + 18) = table->height;
        *(u16 *)(sprt + 14) = sheet->clut + palette * 0x40;  /* one CLUT row per palette */
        SetDrawTPage(p, 1, 1, tpage);
        /* AddPrim(top, sprite) then AddPrim(top, tpage packet) */
        p[2] = (p[2] & 0xFF000000) | (*g_OrderingTableTop & 0xFFFFFF);
        *g_OrderingTableTop = (*g_OrderingTableTop & 0xFF000000) | ((u32)sprt & 0xFFFFFF);
        p[0] = (p[0] & 0xFF000000) | (*g_OrderingTableTop & 0xFFFFFF);
        *g_OrderingTableTop = (*g_OrderingTableTop & 0xFF000000) | ((u32)p & 0xFFFFFF);
        advance += (font == 0) ? 1 + glyph->width : glyph->width;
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
                width += 1;
                width += glyph->width;
            }
        }
        c = (u8)*text++;
    }
    return width;
}
