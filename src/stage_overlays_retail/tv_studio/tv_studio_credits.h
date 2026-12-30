/*
 * tv_studio_credits.h -- how the ending TV studio (stage 12, BUST2.BIN entry 245 item 0) draws one line of the credits.
 * Retail reconstruction, 2026-12-30: the glyph part of Stage12_DrawCredits 801E08C4 (tv_studio_credits.c).
 *
 * Every letter is a SPRT, a textured rectangle the GPU copies from the font texture. A SPRT cannot name its texture page,
 * so a DR_TPAGE packet must reach the GPU before it. Packets are pushed at the FRONT of a linked list (ot[3]), so the
 * last one pushed is drawn first: only the last letter of a run needs a DR_TPAGE, and it then covers the whole run.
 * The GPU multiplies each texel by the packet's colour / 0x80, so 0x80,0x80,0x80 leaves the font as it is.
 */
#ifndef TV_STUDIO_CREDITS_H
#define TV_STUDIO_CREDITS_H

typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;

typedef struct { u8 u, v, w, h, kern; } CreditGlyph;            /* the font cell of one character; w 0 = no glyph */
typedef struct { s8 dx, dy, semi; } CreditPicture;              /* semi: 0 opaque, else blend mode + 1 */
typedef struct { u8 u, v; s16 w, h; u16 clut, tpage; u8 pad[0x30 - 10]; } SpriteRecord;
typedef struct { u32 tag; u8 r, g, b, code; s16 x, y; u8 u, v; u16 clut; s16 w, h; } SPRT;     /* 5 words */
typedef struct { u32 tag, code; } DR_TPAGE;                                                    /* 2 words */

extern u8 *g_PrimNext;                  /* 80052E10 */
extern u32 *g_CreditsOt;                /* 8006EE74 */
extern SpriteRecord g_CreditSprites[];  /* 80099956 */ /* [0] the font, [1..] pictures (0xB1 = the ENIX logo) */
extern CreditGlyph g_CreditGlyphs[];    /* 801E83F8 */ /* characters 0x20..0x7F */
extern CreditPicture g_CreditPictures[];/* 801E8EA8 */
extern void SetSprt(SPRT *p);                                           /* 8004AECC */
extern void SetSemiTrans(void *p, s32 on);                              /* 8004AD9C */
extern void SetDrawTPage(DR_TPAGE *p, s32 dfe, s32 dtd, s32 tpage);     /* 8004AF6C */

#define FIRST_PICTURE 0xB1
#define IS_PICTURE(c) ((u8)((c) - FIRST_PICTURE) < 0x2D)
#define GLYPH(c) (&g_CreditGlyphs[(c) - 0x20])

static inline void credits_push(void *packet)
{
    u32 *p = packet, *ot = g_CreditsOt + 3;

    *p = (*p & 0xFF000000) | (*ot & 0xFFFFFF);
    *ot = (*ot & 0xFF000000) | ((u32)p & 0xFFFFFF);
}

/* One SPRT, with a DR_TPAGE in front of it when `page` is not negative. */
static inline __attribute__((always_inline)) void credits_sprite(s32 x, s32 y, s32 u, s32 v, s32 w, s32 h, s32 clut,
                                                                 const u8 *rgb, s32 semi, s32 page)
{
    DR_TPAGE *mode = (DR_TPAGE *)g_PrimNext;
    SPRT *p = (SPRT *)(page >= 0 ? mode + 1 : mode);

    g_PrimNext = (u8 *)(p + 1);
    SetSprt(p);
    if (semi) SetSemiTrans(p, 1);
    p->r = rgb[0]; p->g = rgb[1]; p->b = rgb[2];
    p->x = x; p->y = y;
    p->u = u; p->v = v; p->clut = clut;
    p->w = w; p->h = h;
    if (page >= 0) SetDrawTPage(mode, 1, 1, page);
    credits_push(p);
    if (page >= 0) credits_push(mode);
}

/* Draw character c (next = the one after it, 0 at the end) and return how far the pen moves. */
static inline __attribute__((always_inline)) s32 credits_char(s32 x, s32 y, u32 c, u32 next, s32 style, const u8 *rgb)
{
    const SpriteRecord *s = g_CreditSprites;
    const CreditGlyph *g = GLYPH(c);
    s32 step = 10, page = -1, semi = 1, u, v, w, h;

    if (IS_PICTURE(c)) {
        const CreditPicture *pic = &g_CreditPictures[c - FIRST_PICTURE];

        s += c - FIRST_PICTURE + 1;
        semi = pic->semi;
        page = s->tpage;
        if (semi) page |= (semi - 1) * 0x20;
        x += pic->dx; y += pic->dy;
        u = s->u; v = s->v; w = s->w; h = s->h;
    } else {
        if (g->w == 0) return step;                                     /* space and characters without a glyph */
        if (next == 0 || IS_PICTURE(next) || GLYPH(next)->w == 0) page = s->tpage | 0x20;       /* the run ends here */
        u = s->u + g->u; v = s->v + g->v; w = g->w; h = g->h;
        step = w - g->kern + 2;
        if (next == '+') step += 4;
        switch (c) {                                                    /* pairs that would look too far apart */
        case '+': if (next) step += 4; break;
        case 'A': if (next == 'V' || next == 'W' || next == 'T' || next == 'C' || next == 'G' || next == 'Y') step -= 2; break;
        case 'R': if (next == 'Y') step -= 2; break;
        case 'T': case 'V': case 'W': if (next == 'A') step -= 2; break;
        case 'Y': if (next == 'A') step -= 2; if (next == 'O') step -= 1; break;
        }
    }
    credits_sprite(x, y, u, v, w, h, s->clut + style * 0x40, rgb, semi, page);
    return step;
}
#endif
