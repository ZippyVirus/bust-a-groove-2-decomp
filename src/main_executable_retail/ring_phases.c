/*
 * ring_phases.c -- two phases of a dancer's ring effect (Main Executable 80019308, 8001939C).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/ring_phases.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Both are steps of the effect handler 80018DD8 (called at 80018F8C and 80018F9C) and return 1. They set the
 * ring's scale (fx +0xD2, 0x1000 = 1.0), draw the ring sprite (Effect_DrawRingSprite 800199B8, below),
 * and advance the effect's stage byte (fx +0xD4) once the ring's radius (fx +0xD0) stays below a limit
 * at actor +0x1726. fx = actor +0x15A0. Names describe the behaviour (Speculative); behaviour Confirmed.
 *
 *   Effect_RingPhaseConstant: scale 0x1900 (1.5625); update mode 9 or 10, alternating every 4 frames
 *     (bit 2 of the frame counter), a blink; the test uses 7/8 of the radius (r/2 + r/4 + r/8).
 *   Effect_RingPhaseScaled: scale = 0x2000 + 4 x (0x1900 / (r/2)) x (limit - 7/8 r), update mode 12;
 *     the test uses 15/16 of the radius (adds r/16).
 * The shifts are arithmetic on the s16 radius, so for negative radii they round toward minus infinity.
 */

typedef unsigned char  u8;
typedef short          s16;
typedef int            s32;
typedef unsigned int   u32;

extern u32 g_FrameCounter8006EE78;      /* 8006EE78  a frame counter (name Speculative) */

s32 Effect_DrawRingSprite(u8 *fx, s32 mode);    /* 800199B8 (below) */

#define FX(actor)       ((actor) + 0x15A0)
#define RADIUS(fx)      (*(s16 *)((fx) + 0xD0))
#define SCALE(fx)       (*(s16 *)((fx) + 0xD2))
#define LIMIT(actor)    (*(s16 *)((actor) + 0x1726))

/* ------------------------------------------------------------------------ */
/* 800199B8  Effect_DrawRingSprite                       Confirmed           */
/* The ring as a camera-facing sprite: grey (0x80) colour, 0x30 x 0x30 texels
 * at u 0x58 or 0x88 (alternating every 4 frames: a two-frame animation),
 * v 0xB0; CLUT row 3 of the effect sheet + mode; size = scale / 64, negated
 * every other 2-frame step (the sprite mirrors). Drawn at fx +0xC8 under
 * camera x the stage object's matrix (object at *8008A2C8, matrix +0x34).   */
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;
typedef struct TimSprite {              /* 0x30 bytes, as in font_text.c */
    char *name; s16 unk_04, vram_clut_x, vram_clut_y, vram_pixel_x, vram_pixel_y;
    u8 u, v; s16 w, h; unsigned short clut, tpage; void *clut_data, *pixel_data; s16 clut_rect[4], pixel_rect[4];
} TimSprite;

extern MATRIX    g_CameraView;          /* 8005E4D0 */
extern u8       *g_StageObject;         /* 8008A2C8 */
extern TimSprite g_EffectSheets[4];     /* 80055FCC */
extern u32      *g_OrderingTable;       /* 8006EE88 */

MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);     /* 8004572C */
void    SetRotMatrix(MATRIX *m);                            /* 80045F4C */
void    SetTransMatrix(MATRIX *m);                          /* 80045FDC */
void Sprite3D_DrawFT4(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, unsigned short clut, s32 w, /* 8002DDE4 */
                      s32 h, unsigned short tpage, s32 p11, s32 p12, u32 *ot);

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 74 words, 8 bytes shorter. */
s32 Effect_DrawRingSprite(u8 *fx, s32 mode)
{
    MATRIX m;
    u8 *c = fx + 0xC0;
    s32 size = SCALE(fx) >> 6;
    s32 bit = g_FrameCounter8006EE78 & 4;
    s32 second = bit != 0;

    if (g_FrameCounter8006EE78 & 2)
        size = -size;
    c[0] = 0x80;
    c[1] = 0x80;
    c[2] = 0x80;
    CompMatrix(&g_CameraView, (MATRIX *)(g_StageObject + 0x34), &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    Sprite3D_DrawFT4(c[0], c[1], c[2], (SVECTOR *)(fx + 0xC8), second * 0x30 + 0x58, 0xB0,
                     g_EffectSheets[3].clut + (mode << 6), 0x30, 0x30, g_EffectSheets[0].tpage, size, 2,
                     g_OrderingTable);
    return 1;
}

/* ------------------------------------------------------------------------ */
/* 80019308  Effect_RingPhaseConstant                    Confirmed           */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 31 of 37 words, same size. */
s32 Effect_RingPhaseConstant(u8 *actor)
{
    u8 *fx = FX(actor);
    s32 r;
    s32 k = ((g_FrameCounter8006EE78 & 4) >> 2) + 9;
    SCALE(fx) = 0x1900;
    Effect_DrawRingSprite(fx, k);
    r = RADIUS(fx);
    if ((r >> 2) + (r >> 3) + (r >> 1) < LIMIT(actor))
        fx[0xD4]++;
    return 1;
}

/* ------------------------------------------------------------------------ */
/* 8001939C  Effect_RingPhaseScaled                      Confirmed           */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 44 of 53 words, same size. */
s32 Effect_RingPhaseScaled(u8 *actor)
{
    u8 *fx = FX(actor);
    s32 r = RADIUS(fx);
    s32 half = r >> 1;
    s32 gap = LIMIT(actor) - ((r >> 2) + (r >> 3) + half);

    SCALE(fx) = (((0x1900 / half) * gap) << 2) + 0x2000;
    Effect_DrawRingSprite(fx, 12);
    r = RADIUS(fx);
    if ((r >> 4) + ((r >> 2) + (r >> 3) + (r >> 1)) < LIMIT(actor))
        fx[0xD4]++;
    return 1;
}
