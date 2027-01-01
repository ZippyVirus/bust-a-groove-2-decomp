/*
 * tv_studio_credits.h -- records, packets and packet macros for the staff roll of the ending TV studio
 * (tv_studio_credits.c; stage 12, BUST2.BIN entry 245 item 0). Retail reconstruction.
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

typedef struct { u16 x, y, style, pad; const u8 *text; } CreditLine;    /* style: palette rows below the font's */
typedef struct { u8 u, v, w, h, kern; } CreditGlyph;            /* the font cell of one character; w 0 = no glyph */
typedef struct { s8 dx, dy, semi; } CreditPicture;              /* semi: 0 opaque, else blend mode + 1 */
typedef struct { u8 pad0[0x0E]; u8 u, v; u16 w, h, clut, tpage; u8 pad18[0x18]; } SpriteRecord; /* 0x30 bytes */
typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut; s16 w, h; } SPRT;       /* 5 words */
typedef struct { u32 tag, code; } DR_TPAGE;                                                     /* 2 words */
typedef struct { u32 addr : 24, len : 8; } P_TAG;               /* the first word of every packet */

extern u8 *g_PrimNext;                  /* 80052E10 */
extern u32 *g_CreditsOt;                /* 8006EE74 */
extern SpriteRecord g_CreditSprites[];  /* 80099948 */ /* [0] the font, [1..] pictures (0xB1 = the ENIX logo) */
extern CreditGlyph g_CreditGlyphs[];    /* 801E83F8 */ /* characters 0x20..0x7F */
extern CreditPicture g_CreditPictures[];/* 801E8EA8 */
extern void SetSprt(SPRT *p);                                           /* 8004AECC */
extern void SetSemiTrans(void *p, s32 on);                              /* 8004AD9C */
extern void SetDrawTPage(DR_TPAGE *p, s32 dfe, s32 dtd, s32 tpage);     /* 8004AF6C */

#define FIRST_PICTURE 0xB1
#define IS_PICTURE(c) ((c) >= FIRST_PICTURE && (c) < FIRST_PICTURE + 0x2D)
#define GLYPH(c) g_CreditGlyphs[(c) - 0x20]
#define FONT g_CreditSprites[0]

/* take the next packet of this type from the packet pool */
#define NEXT_PRIM(type) ((*(type **)&g_PrimNext)++)

/* PsyQ's libgpu.h */
#define setaddr(p, a) (((P_TAG *)(p))->addr = (u32)(a))
#define getaddr(p) ((u32)((P_TAG *)(p))->addr)
#define addPrim(ot, p) (setaddr(p, getaddr(ot)), setaddr(ot, p))
#define setRGB0(p, r, g, b) ((p)->r0 = (r), (p)->g0 = (g), (p)->b0 = (b))
#define setXY0(p, x, y) ((p)->x0 = (x), (p)->y0 = (y))
#define setUV0(p, u, v) ((p)->u0 = (u), (p)->v0 = (v))
#define setWH(p, width, height) ((p)->w = (width), (p)->h = (height))
#endif
