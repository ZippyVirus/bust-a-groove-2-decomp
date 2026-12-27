/*
 * burst_rings.c -- per-frame updates of the ring burst effects 15..19 (Main Executable 8001CAAC, 8001CBC8,
 * 8001CCE4, 8001CE00, 8001CF0C).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/burst_rings.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * hit_effects.c's table: ids 15..19 start through Effect_StartBurst and update through 8001CAAC.., each
 * drawing its rings with Effect_DrawBurstRing 8001D408. The effect state is at actor +0x15A0 ("fx"); it
 * holds fx[0x142] ring records of 0x20 bytes, starting at fx itself. Per ring and frame:
 *   1. phase (+0x1C) += 64 x frames elapsed, capped at 0x800 (half a turn; reaching it clears fx +0x184);
 *   2. during the first quarter turn the ring's size (+0x18) = sin(phase) x its target (+0x1E) >> 12,
 *      so it grows quickly and slows down as it reaches full size, then stays there;
 *   3. sin(phase) also drives the ring's shading fields (+8 / +0xC / +0x10, shifted per id);
 *   4. Effect_DrawBurstRing(actor, ring).
 * The five routines are the same loop; only step 3 differs:
 *   id 15: +8 = s >> 6, +0x10 = s >> 10      id 16: +8 = s >> 6, +0x10 = s >> 6
 *   id 17: +0xC = s >> 8, +0x10 = s >> 6     id 18: +0xC = s >> 6
 *   id 19: +8 = s >> 6, +0xC = s >> 6
 * (s = sin(phase), 0..4096; s >> 6 = 0..64.) Effect ids are Likely (dispatcher 80019BA4 call order).
 */

typedef unsigned char  u8;
typedef short          s16;
typedef int            s32;

extern s32 g_FrameStep;                 /* 8006EE8C */
extern s16 g_SinTable[];                /* 8004F800 */

void Effect_DrawBurstRing(u8 *actor, u8 *ring);     /* 8001D408 */

#define RING_PHASE(r)   (*(s16 *)((r) + 0x1C))
#define RING_SIZE(r)    (*(s16 *)((r) + 0x18))
#define RING_TARGET(r)  (*(s16 *)((r) + 0x1E))
#define RING_W(r, o)    (*(s32 *)((r) + (o)))

/* Steps 1 and 2 of ring k; the five routines repeat them. */
#define RING_ADVANCE(fx, ring) \
    step = g_FrameStep; \
    RING_PHASE(ring) += step << 6; \
    if (RING_PHASE(ring) > 0x800) { \
        RING_PHASE(ring) = 0x800; \
        *(s16 *)((fx) + 0x184) = 0; \
    } \
    if (RING_PHASE(ring) <= 0x400) \
        RING_SIZE(ring) = (g_SinTable[RING_PHASE(ring) & 0xFFF] * RING_TARGET(ring)) >> 12
#define RING_SIN(ring)  g_SinTable[RING_PHASE(ring) & 0xFFF]

/* 8001CAAC */
void Effect_UpdateBurst15(u8 *actor)
{
    u8 *fx = actor + 0x15A0;
    u8 *ring;
    s32 k, step;

    for (k = 0; k < fx[0x142]; k++) {
        ring = fx + k * 0x20;
        RING_ADVANCE(fx, ring);
        RING_W(ring, 0x08) = (RING_SIN(ring) * 64) >> 12;
        RING_W(ring, 0x10) = (RING_SIN(ring) * 4) >> 12;
        Effect_DrawBurstRing(actor, ring);
    }
}

/* 8001CBC8 */
void Effect_UpdateBurst16(u8 *actor)
{
    u8 *fx = actor + 0x15A0;
    u8 *ring;
    s32 k, step;

    for (k = 0; k < fx[0x142]; k++) {
        ring = fx + k * 0x20;
        RING_ADVANCE(fx, ring);
        RING_W(ring, 0x08) = (RING_SIN(ring) * 64) >> 12;
        RING_W(ring, 0x10) = (RING_SIN(ring) * 64) >> 12;
        Effect_DrawBurstRing(actor, ring);
    }
}

/* 8001CCE4 */
void Effect_UpdateBurst17(u8 *actor)
{
    u8 *fx = actor + 0x15A0;
    u8 *ring;
    s32 k, step;

    for (k = 0; k < fx[0x142]; k++) {
        ring = fx + k * 0x20;
        RING_ADVANCE(fx, ring);
        RING_W(ring, 0x0C) = (RING_SIN(ring) * 16) >> 12;
        RING_W(ring, 0x10) = (RING_SIN(ring) * 64) >> 12;
        Effect_DrawBurstRing(actor, ring);
    }
}

/* 8001CE00 */
void Effect_UpdateBurst18(u8 *actor)
{
    u8 *fx = actor + 0x15A0;
    u8 *ring;
    s32 k, step;

    for (k = 0; k < fx[0x142]; k++) {
        ring = fx + k * 0x20;
        RING_ADVANCE(fx, ring);
        RING_W(ring, 0x0C) = (RING_SIN(ring) * 64) >> 12;
        Effect_DrawBurstRing(actor, ring);
    }
}

/* 8001CF0C */
void Effect_UpdateBurst19(u8 *actor)
{
    u8 *fx = actor + 0x15A0;
    u8 *ring;
    s32 k, step;

    for (k = 0; k < fx[0x142]; k++) {
        ring = fx + k * 0x20;
        RING_ADVANCE(fx, ring);
        RING_W(ring, 0x08) = (RING_SIN(ring) * 64) >> 12;
        RING_W(ring, 0x0C) = (RING_SIN(ring) * 64) >> 12;
        Effect_DrawBurstRing(actor, ring);
    }
}
