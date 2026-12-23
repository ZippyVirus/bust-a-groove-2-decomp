/*
 * actor_root_clamp.c -- Actor_ClampRootTravel (Main Executable 8002A858..8002A937).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/actor_root_clamp.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * The dancer's root (world position, actor + 0x810) may travel at most `limit` from `origin` in the x/z
 * plane; past it the anchor (actor + 0x14B8) is pulled back along the travel direction by the excess. Returns the
 * new anchor x (or 0 when inside the limit: v0 is the sltu result there).
 */
typedef int s32;
typedef unsigned int u32;
typedef unsigned char u8;
typedef struct { s32 x, y, z, pad; } Vec32;

extern u32 IntegerSqrt(u32 value);                       /* 800452DC (PsyQ SquareRoot0) */
extern void NormalizeVector12(Vec32 *in, Vec32 *out);    /* 8004540C (PsyQ VectorNormalS-like, 12-bit) */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 33 of 59 words, 12 bytes longer. */
s32 Actor_ClampRootTravel(const Vec32 *origin, const Vec32 *world, u32 limit, Vec32 *anchor)
{
    s32 dx, dz;
    u32 distance;
    Vec32 direction;

    dx = world->x - origin->x;
    dz = world->z - origin->z;
    distance = IntegerSqrt((u32)(dx * dx) + (u32)(dz * dz));
    if (!(limit < distance))
        return 0;
    direction.x = dx;
    direction.y = 0;
    direction.z = dz;
    NormalizeVector12(&direction, &direction);
    /* mult/mflo: the low 32 bits, then an arithmetic shift */
    anchor->x -= (s32)((u32)direction.x * (distance - limit)) >> 12;
    anchor->z -= (s32)((u32)direction.z * (distance - limit)) >> 12;
    return anchor->x;
}
