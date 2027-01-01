/*
 * shared/columbo.h -- what Columbo's own overlay and Shorty's share: she dances with him, and her attack is his.
 * The variables are the same ones, but each overlay has them in an order of its own, so each header declares them.
 */
#ifndef SHARED_COLUMBO_H
#define SHARED_COLUMBO_H

typedef struct {                       /* 2 bytes */
    u8 on;                             /* +0x00 1 = an attack runs */
    u8 phase;                          /* +0x01 see shared/columbo_attack.c */
} Attack;

typedef struct {                       /* a squashed dancer (and its companion) springs back, 10 bytes */
    s16 angle;                         /* +0x00 a quarter of a sine, 0..0x400 */
    s16 rise[2];                       /* +0x02 how far each one has to rise */
    s16 flat[2];                       /* +0x06 from here */
} SquashSpring;

/* prop.phase, which shared/columbo_attack.c sets as well */
#define PROP_FALLS 1
#define PROP_LANDS 2
#define PROP_DONE 3
#define PROP_RETURNS 10

#endif
