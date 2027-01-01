#ifndef CAGE_H
#define CAGE_H

/*
 * shared/cage.h -- the types of cage.c, the attack that Comet and Sushi Boy have: sparkles fly at the opponent, a cage of
 * six rings drops over it, and who is hit shrinks into a small hopping figure. A character's header declares the variables,
 * because their order differs, and says what `OWN`, `CAGE_TEX`, `CAGE_SFX_RISE` and `CAGE_SFX_SHRINK` are.
 */
#include "copy_rotation.h"

#define PARTICLES 48
#define CAGE_RINGS 6
#define RING_POINTS 8
#define CAGE_SPARKS 16

typedef struct {                       /* a sparkle, 20 bytes */
    s16 x, y, z;                       /* +0x00 */
    s16 to_x, to_y, to_z;              /* +0x06 set by a counter's burst, never read */
    s16 vx, vy, vz;                    /* +0x0C */
    u8 phase;                          /* +0x12 8 more in each frame; at 128 it puffs up once and starts again */
    u8 on;                             /* +0x13 */
} Particle;

typedef struct {                       /* the small figure a target turns into, 24 bytes */
    SVECTOR pos;                       /* +0x00 */
    SVECTOR speed;                     /* +0x08 */
    s32 kind;                          /* +0x10 0..3, which figure */
    u8 on;                             /* +0x14 there is a target for it */
    u8 frame;                          /* +0x15 0, 1, 2 */
} Bouncer;

typedef struct {                       /* a ring of the cage, 168 bytes */
    SVECTOR point[2][RING_POINTS];     /* +0x00 its lower and its upper edge */
    MATRIX m;                          /* +0x80 */
    s16 step;                          /* +0xA0 its speed, twice that in a frame; negative = down */
    s32 age;                           /* +0xA4 0 = free, 1 falls, then frames since it landed */
} Ring;

typedef struct {                       /* a spark, 16 bytes */
    s16 x, y, z;                       /* +0x00 */
    s16 vx, vy, vz;                    /* +0x06 */
    u16 angle;                         /* +0x0C */
    u8 life;                           /* +0x0E 0 = free; 16..1 flashes, frames left; 99 bounces */
} CageSpark;

#define SPARK_BOUNCES 99

typedef struct {                       /* who takes part; actors.c fills it as one array of four */
    Actor *pair[2];                    /* +0x00 the attacker and its companion */
    Actor *target[3];                  /* +0x08 the opponent and its companion. There is no third one, but the loops over the
                                          two fetch the next before they count: they read what lies behind and do not use it */
} CageActors;

typedef int (*CageState)(Actor *a, int slot);

/* the numbers of cage_state_fn's routines */
enum {
    CAGE_IDLE, CAGE_RISE, CAGE_FLY, CAGE_DROP, CAGE_JUDGE, CAGE_MISS, CAGE_COUNTER, CAGE_SHRINK, CAGE_HOP, CAGE_HOP_GLOW,
    CAGE_GROW, CAGE_REST
};

#endif
