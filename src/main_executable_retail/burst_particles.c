/*
 * burst_particles.c -- the sparks of a burst effect, ids 11 to 14 (Main Executable): Effect_BurstSpawnB 8001B9C0,
 * Effect_BurstPartsB 8001BD10, Effect_BurstSpawnA 8001BF8C, Effect_BurstPartsA 8001C2A8.
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/burst_particles.py, randomized states). That is behaviour only; the
 * byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Up to eight sparks stand on a circle around the dancer. Spawn gives each one a direction and a start delay, Parts moves and
 * draws them. A spark's path is a piece of a sine wave: brightness, size and (kind B) distance are all sin(phase):
 *
 *     kind A  phase 0 -> 0x800 (half a turn): 0, 1, 0: it lights up and fades where it stands
 *     kind B  phase 0x400 -> 0x800 (a quarter): 1 -> 0: it starts bright at the full distance and falls into the dancer
 *
 * The directions are spread, then two of them are swapped at random (two others for the second ring of four), so that the
 * sparks do not light up in the same order each time.
 */
#include "dancer.h"

typedef struct {                        /* 0x20 bytes; eight of them at actor +0x15E0 */
    s32 x, y;                           /* +0x00 world position; z is the dancer's */
    s32 unk_08[2];
    s16 bright;                         /* +0x10 grey level */
    s16 radius;                         /* +0x12 distance from the dancer */
    s16 angle;                          /* +0x14 direction, 4096 = one turn */
    s16 phase;                          /* +0x16 */
    s16 wait;                           /* +0x18 frames until it starts */
    s16 size;                           /* +0x1A */
    u8 state;                           /* +0x1C 0 waits, 1 flies, 2 done */
    u8 lit;                             /* +0x1D */
    u8 unk_1E[2];
} Spark;

typedef struct {                        /* 0x30 bytes, as in font_text.c */
    char *name;
    s16 rect[5];
    u8 u, v;                            /* +0x0E */
    s16 w, h;
    u16 clut, tpage;                    /* +0x14 */
    void *clut_data, *pixel_data;
    s16 clut_rect[4], pixel_rect[4];
} TimSprite;

extern TimSprite g_EffectSheets[4];     /* 80055FCC */
extern s16 g_SinTable[];                /* 8004F800 4096 = 1.0, 4096 entries a turn; [a + 0x400] is the cosine */
extern s32 g_FrameStep;                 /* 8006EE8C vsyncs since the last frame */
extern u32 *g_OrderingTable;            /* 8006EE88 */

int rand(void);                         /* 8004B5DC 0..0x7FFF */
void Sprite3D_DrawFT4(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s32 w, s32 h, u16 tpage,   /* 8002DDE4 */
                      s32 size, s32 mode, u32 *ot);

#define SPARKS(actor)    ((Spark *)((u8 *)(actor) + 0x15E0))
#define KIND_SIDE(actor) (*(u16 *)&(actor)->kind)       /* character id and side as one number */
#define CAPOEIRA_P1      0x00A
#define CAPOEIRA_P2      0x10A

/* ------------------------------------------------------------------------ */
/* 8001B9C0  Effect_BurstSpawnB                          Confirmed (name Likely) */
/* ids 12 to 14: four sparks on the diagonals, or eight: a cross first, then */
/* the diagonals a little further out. One starts every 6 frames.            */
/* NONMATCHING 76/212: same work, 12 bytes shorter. Retail walks cross[] with */
/* a pointer of its own and builds &second[c] inside the loop; the compiler   */
/* gives ours one shared pointer. About 3,000 rewrites did not change that.   */
void Effect_BurstSpawnB(Actor *actor, int n)
{
    s16 diagonal[4] = {0x200, 0x600, 0xA00, 0xE00};
    s16 cross[4] = {0, 0x400, 0x800, 0xC00};
    s16 first[4], second[4];
    u8 *fx = (u8 *)actor + 0x15A0;      /* the effect record; its id is at +0x184 */
    Spark *p = SPARKS(actor);
    s16 a, b, c, d, r;
    int i;

    a = rand() % 4;
    b = rand() % 4;
    c = rand() % 4;
    d = rand() % 4;
    for (i = 0; i < n; i++, p++) {
        p->state = 0;
        p->lit = 0;
        p->wait = i * 6;
        p->bright = 0x80;
        p->phase = 0x400;
        p->size = 0x80;
        if (*(s16 *)(fx + 0x184) == 14)
            p->size = 0xA0;
        r = (0x4000 - rand()) >> 7;
        if (n == 4) {
            first[i] = diagonal[i];
            first[a] = diagonal[b];
            first[b] = diagonal[a];
            p->radius = 0x280;
            p->angle = first[i];
        } else if (i < 4) {
            first[i] = cross[i];
            first[a] = cross[b];
            first[b] = cross[a];
            p->radius = 0x280;
            p->angle = first[i] + r;
        } else {
            second[i - 4] = diagonal[i - 4];
            second[c] = diagonal[d];
            second[d] = diagonal[c];
            p->radius = 0x2D0;
            p->angle = second[i - 4] + r;
        }
    }
}

/* ------------------------------------------------------------------------ */
/* 8001BD10  Effect_BurstPartsB                          Confirmed (name Likely) */
/* One frame of n sparks that fall towards the dancer.                       */
void Effect_BurstPartsB(Actor *actor, int n)
{
    Spark *p = SPARKS(actor);
    s16 x = actor->pos.vx;
    s16 r, angle;
    SVECTOR pos;
    int i;

    if (KIND_SIDE(actor) == CAPOEIRA_P1)                /* between the two dancers of the pair */
        x = actor->pos.vx - 0x80;
    else if (KIND_SIDE(actor) == CAPOEIRA_P2)
        x = actor->pos.vx + 0x80;
    for (i = 0; i < n; i++, p++) {
        switch (p->state) {
        case 0:
            p->wait -= g_FrameStep;
            if (p->wait <= 0) {
                p->wait = 0;
                p->lit = 1;
                p->state++;
            }
            break;
        case 1:
            p->phase += g_FrameStep * 48;
            if (p->phase >= 0x800) {
                p->phase = 0x800;
                p->lit = 0;
                p->state++;
            }
            p->bright = g_SinTable[p->phase & 0xFFF] * 128 >> 12;
            p->size = g_SinTable[p->phase & 0xFFF] * 96 >> 12;
            r = g_SinTable[p->phase & 0xFFF] * p->radius >> 12;
            angle = p->angle & 0xFFF;
            p->x = (g_SinTable[angle + 0x400] * r >> 12) + x;
            p->y = (g_SinTable[angle] * r >> 12) + actor->pos.vy;
            pos.vx = p->x;
            pos.vy = p->y;
            pos.vz = actor->pos.vz;
            Sprite3D_DrawFT4(p->bright, p->bright, p->bright, &pos, g_EffectSheets[0].u + 0x58, g_EffectSheets[0].v + 0x60,
                             g_EffectSheets[3].clut + 0x180, 0x30, 0x30, g_EffectSheets[0].tpage, p->size, 2, g_OrderingTable);
            break;
        }
    }
}

/* ------------------------------------------------------------------------ */
/* 8001BF8C  Effect_BurstSpawnA                          Confirmed (name Likely) */
/* ids 11, 13 and 14: five sparks a fifth of a turn apart, or a cross and    */
/* then the diagonals. One starts every 8 frames.                            */
void Effect_BurstSpawnA(Actor *actor, int n)
{
    s16 diagonal[4] = {0x200, 0x600, 0xA00, 0xE00};
    s16 cross[4] = {0, 0x400, 0x800, 0xC00};
    s16 fifth[5] = {0x333, 0x666, 0x999, 0xCCC, 0xFFF};
    s16 first[5], second[4];
    Spark *p = SPARKS(actor);
    int a, b, c, d;
    s16 r;
    int i;

    a = rand() % 4;
    b = rand() % 4;
    c = rand() % 4;
    d = rand() % 4;
    for (i = 0; i < n; i++, p++) {
        p->state = 0;
        p->lit = 0;
        p->bright = 0;
        p->size = 0;
        p->phase = 0;
        p->wait = i * 8;
        r = (0x4000 - rand()) >> 7;
        if (n == 5) {
            first[i] = fifth[i];
            first[a] = fifth[b];
            first[b] = fifth[a];
            p->radius = 0x1E0;
            p->angle = first[i] + r;
        } else if (i < 4) {
            first[i] = cross[i];
            first[a] = cross[b];
            first[b] = cross[a];
            p->radius = 0x1E0;
            p->angle = first[i] + r;
        } else {
            second[i - 4] = diagonal[i - 4];
            second[c] = diagonal[d];
            second[d] = diagonal[c];
            p->radius = 0x280;
            p->angle = second[i - 4] + r;
        }
    }
}

/* ------------------------------------------------------------------------ */
/* 8001C2A8  Effect_BurstPartsA                          Confirmed (name Likely) */
/* One frame of n sparks that light up and fade in place.                    */
void Effect_BurstPartsA(Actor *actor, int n)
{
    Spark *p = SPARKS(actor);
    s16 x = actor->pos.vx;
    s16 angle;
    SVECTOR pos;
    int i;

    if (KIND_SIDE(actor) == CAPOEIRA_P1)
        x = actor->pos.vx - 0x80;
    else if (KIND_SIDE(actor) == CAPOEIRA_P2)
        x = actor->pos.vx + 0x80;
    for (i = 0; i < n; i++, p++) {
        switch (p->state) {
        case 0:
            p->wait -= g_FrameStep;
            if (p->wait <= 0) {
                p->wait = 0;
                p->lit = 1;
                p->state++;
            }
            break;
        case 1:
            p->phase += g_FrameStep * 64;
            if (p->phase >= 0x800) {
                p->phase = 0x800;
                p->lit = 0;
                p->state++;
            }
            p->bright = g_SinTable[p->phase & 0xFFF] * 128 >> 12;
            p->size = g_SinTable[p->phase & 0xFFF] * 64 >> 12;
            angle = p->angle & 0xFFF;
            p->x = (g_SinTable[angle + 0x400] * p->radius >> 12) + x;
            p->y = (g_SinTable[angle] * p->radius >> 12) + actor->pos.vy;
            pos.vx = p->x;
            pos.vy = p->y;
            pos.vz = actor->pos.vz;
            Sprite3D_DrawFT4(p->bright, p->bright, p->bright, &pos, g_EffectSheets[0].u + 0x58, g_EffectSheets[0].v + 0x60,
                             g_EffectSheets[3].clut + 0x180, 0x30, 0x30, g_EffectSheets[0].tpage, p->size, 2, g_OrderingTable);
            break;
        }
    }
}
