/*
 * burst_fade.c -- the fade curve of burst effects 10, 11 and 12 (Main Executable 8001C4F4, 8001C568, 8001C630).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/burst_fade.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Called once a frame from the effect dispatcher 80019BA4 (80019C54, 80019C64, 80019C74); hit_effects.c's
 * table lists 8001C4F4.. as the per-id updates of ids 10..14, so these are ids 10, 11, 12 (Likely).
 * The effect state lives in the actor at +0x15A0 ("fx"). A phase angle (fx +0x1C, 4096 = a full turn)
 * runs from 0 to 0x800 (half a turn) and the brightness follows sin(phase), rising to full at a quarter
 * turn and back to 0 at the half: a soft flash. sin * 255 >> 12 maps sin 0..4096 onto 0..255.
 *
 *   id 10: 56 per frame step: 0x800 / 56 = 37 frames; at the end it also clears fx +0x184.
 *   id 11: 48 per step (43 frames); fx +8 and +0x10 = the brightness; then 8001C2A8(actor, 5).
 *   id 12: 48 per step; fx +0xC = sin >> 6 (a size, 0..64) and fx +0x10 = the brightness;
 *          then 8001BD10(actor, 4).
 *   ids 11 and 12 clear fx +0x184 once the sub-effect's state byte (+0xDC / +0xBC) reads 2.
 */

typedef unsigned char  u8;
typedef short          s16;
typedef int            s32;

extern s32 g_FrameStep;                 /* 8006EE8C  frames elapsed since the last update */
extern s16 g_SinTable[];                /* 8004F800  4096 = 1.0, 4096 entries a turn */

void Effect_BurstPartsA(u8 *actor, s32 n);      /* 8001C2A8 (not reconstructed) */
void Effect_BurstPartsB(u8 *actor, s32 n);      /* 8001BD10 (not reconstructed) */

#define FX(actor)       ((actor) + 0x15A0)
#define PHASE(fx)       (*(s16 *)((fx) + 0x1C))
#define DONE(fx)        (*(s16 *)((fx) + 0x184))
#define PHASE_END       0x800

static s16 advance(u8 *fx, s32 speed)
{
    PHASE(fx) += g_FrameStep * speed;
    if (PHASE(fx) > PHASE_END)
        PHASE(fx) = PHASE_END;
    return g_SinTable[PHASE(fx) & 0xFFF];
}

/* ------------------------------------------------------------------------ */
/* 8001C4F4  Effect_UpdateBurst10                        Confirmed (id Likely) */
void Effect_UpdateBurst10(u8 *actor)
{
    u8 *fx = FX(actor);

    PHASE(fx) += g_FrameStep * 56;
    if (PHASE(fx) > PHASE_END) {
        PHASE(fx) = PHASE_END;
        DONE(fx) = 0;
    }
    *(s32 *)(fx + 0x08) = (g_SinTable[PHASE(fx) & 0xFFF] * 255) >> 12;
}

/* ------------------------------------------------------------------------ */
/* 8001C568  Effect_UpdateBurst11                        Confirmed (id Likely) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 50 words, 92 bytes shorter. */
void Effect_UpdateBurst11(u8 *actor)
{
    u8 *fx = FX(actor);
    
    PHASE(fx) += g_FrameStep * 48;
    if (PHASE(fx) > PHASE_END)
        PHASE(fx) = PHASE_END;
    *(s32 *)(fx + 0x08) = (g_SinTable[PHASE(fx) & 0xFFF] * 255) >> 12;
    *(s32 *)(fx + 0x10) = (g_SinTable[PHASE(fx) & 0xFFF] * 255) >> 12;
    Effect_BurstPartsA(actor, 5);
    if (fx[0xDC] == 2)
        DONE(fx) = 0;
}

/* ------------------------------------------------------------------------ */
/* 8001C630  Effect_UpdateBurst12                        Confirmed (id Likely) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 47 words, 76 bytes shorter. */
void Effect_UpdateBurst12(u8 *actor)
{
    u8 *fx = FX(actor);
    
    PHASE(fx) += g_FrameStep * 48;
    if (PHASE(fx) > PHASE_END)
        PHASE(fx) = PHASE_END;
    *(s32 *)(fx + 0x0C) = (g_SinTable[PHASE(fx) & 0xFFF] * 64) >> 12;
    *(s32 *)(fx + 0x10) = (g_SinTable[PHASE(fx) & 0xFFF] * 255) >> 12;
    Effect_BurstPartsB(actor, 4);
    if (fx[0xBC] == 2)
        DONE(fx) = 0;
}

/* ------------------------------------------------------------------------ */
/* 8001C6EC  Effect_UpdateBurst13                        Confirmed (id Likely) */
/* A four-stage sequence (stage = s16 fx +0x140): stage 0 runs parts B until
 * their state byte (+0x13C) reads 2, stage 1 runs parts C once, stage 2 runs
 * parts A until +0xDC equals the stage (2), stage 3 ends the effect.        */
void Effect_BurstPartsC(u8 *actor, s32 n);      /* 8001BF8C (not reconstructed) */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 76 of 77 words, same size. */
void Effect_UpdateBurst13(u8 *actor)
{
    u8 *fx = FX(actor);
    s16 stage;
    s32 step = g_FrameStep;

    PHASE(fx) += step << 5;
    if (PHASE(fx) > PHASE_END)
        PHASE(fx) = PHASE_END;
    stage = *(s16 *)(fx + 0x140);
    *(s32 *)(fx + 0x0C) = (g_SinTable[PHASE(fx) & 0xFFF] * 255) >> 12;
    switch (stage) {
    case 0:
        Effect_BurstPartsB(actor, 8);
        if (fx[0x13C] == 2)
            (*(s16 *)(fx + 0x140))++;
        break;
    case 1:
        Effect_BurstPartsC(actor, 5);
        (*(s16 *)(fx + 0x140))++;
        break;
    case 2:
        Effect_BurstPartsA(actor, 5);
        if (fx[0xDC] == stage)
            (*(s16 *)(fx + 0x140))++;
        break;
    case 3:
        DONE(fx) = 0;
        break;
    }
}

/* ------------------------------------------------------------------------ */
/* 8001C820  Effect_UpdateBurst14                        Confirmed (id Likely) */
/* Six stages (jump table 80010290; stage = s16 fx +0x140, 0..5, others do
 * nothing): 0 parts B until +0x13C reads 2; 1 place a spark record at actor
 * +0x15E0 beside the dancer (x -0x80 for character id 0xA, +0x80 for 0x10A,
 * else at x; y as the dancer); 2 grow the spark (its phase +0x16 moves 48 per
 * frame; at a half turn the next stage starts) and draw it as a 0x30 x 0x30
 * billboard; 3 parts C once; 4 parts A until +0x13C reads 2; 5 the end flag. */
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct TimSprite {              /* 0x30 bytes, as in font_text.c */
    char *name; s16 unk_04, vram_clut_x, vram_clut_y, vram_pixel_x, vram_pixel_y;
    u8 u, v; s16 w, h; unsigned short clut, tpage; void *clut_data, *pixel_data; s16 clut_rect[4], pixel_rect[4];
} TimSprite;

extern TimSprite g_EffectSheets[4];     /* 80055FCC */
extern unsigned int *g_OrderingTable;   /* 8006EE88 */

void Sprite3D_DrawFT4(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, unsigned short clut, s32 w, /* 8002DDE4 */
                      s32 h, unsigned short tpage, s32 p11, s32 p12, unsigned int *ot);

#define STAGE(fx)       (*(s16 *)((fx) + 0x140))

/* NONMATCHING (CC1PSX 2.95.2 -O2): 8 of 169 words, 24 bytes longer. */
#define SPARK_PHASE     (*(s16 *)(spark + 0x16))
typedef struct Spark {
    s32 x, y, unk_08, unk_0C;
    s16 bright, unk_12, unk_14, phase, unk_18, grow;
} Spark;
void Effect_UpdateBurst14(u8 *actor)
{
    u8 *fx = FX(actor);
    Spark *spark = (Spark *)(actor + 0x15E0);
    s32 step;

    step = g_FrameStep;
    PHASE(fx) += step << 5;
    if (PHASE(fx) > PHASE_END)
        PHASE(fx) = PHASE_END;
    *(s32 *)(fx + 0x08) = (g_SinTable[PHASE(fx) & 0xFFF] * 255) >> 12;
    *(s32 *)(fx + 0x0C) = (g_SinTable[PHASE(fx) & 0xFFF] * 255) >> 12;
    switch (STAGE(fx)) {
    case 0:
        Effect_BurstPartsB(actor, 8);
        if (fx[0x13C] == 2)
            STAGE(fx)++;
        break;
    case 1:
        spark->phase = 0;
        spark->x = *(s32 *)(actor + 0x810);
        if (*(unsigned short *)(actor + 4) == 0xA)
            spark->x = *(s32 *)(actor + 0x810) - 0x80;
        else if (*(unsigned short *)(actor + 4) == 0x10A)
            spark->x = *(s32 *)(actor + 0x810) + 0x80;
        spark->y = *(s32 *)(actor + 0x814);
        STAGE(fx)++;
        break;
    case 2: {
        SVECTOR pos;
        
        spark->phase += g_FrameStep * 48;
        if (spark->phase >= 0x800) {
            spark->phase = 0x800;
            STAGE(fx)++;
        }
        spark->bright = (g_SinTable[spark->phase & 0xFFF] * 128) >> 12;
        pos.vx = spark->x;
        spark->grow = (g_SinTable[spark->phase & 0xFFF] * 256) >> 12;
        pos.vy = spark->y;
        pos.vz = *(unsigned short *)(actor + 0x818);
                Sprite3D_DrawFT4(spark->bright, spark->bright, spark->bright, &pos, g_EffectSheets[0].u + 0x58, g_EffectSheets[0].v + 0x60,
                         g_EffectSheets[3].clut + 0x180, 0x30, 0x30, g_EffectSheets[0].tpage, spark->grow, 2,
                         g_OrderingTable);
        break;
    }
    case 3:
        Effect_BurstPartsC(actor, 8);
        STAGE(fx)++;
        break;
    case 4:
        Effect_BurstPartsA(actor, 8);
        if (fx[0x13C] == 2)
            STAGE(fx)++;
        break;
    case 5:
        DONE(fx) = 0;
        break;
    }
}
