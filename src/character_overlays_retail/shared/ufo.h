/*
 * shared/ufo.h -- the flying saucer that Capoeira's overlay and Chichi and Sally's share: its types.
 * The variables are the same ones, but each overlay has them at its own place, so each header declares them.
 */
#ifndef SHARED_UFO_H
#define SHARED_UFO_H

typedef struct Link {                  /* a link of a chain that trails its head, 0x20 bytes */
    SVECTOR pos;                       /* +0x00 */
    SVECTOR old;                       /* +0x08 where it was the frame before */
    s16 rgb[3];                        /* +0x10 set for the head, never read */
    struct Link *prev;                 /* +0x18 towards the head, 0 there */
    struct Link *next;                 /* +0x1C 0 at the end */
} Link;

typedef struct {                       /* the attack, 0x18 bytes */
    s32 hold;                          /* +0x00 frames until the target grows again, */
    s32 hold_frames;                   /* +0x04 and what they start from: always 0 */
    s32 wait;                          /* +0x08 frames until the saucer comes in: always 0 */
    s16 frames;                        /* +0x0C half the attack: as long as it flies in, and as long as the beam is on */
    s16 left;                          /* +0x0E frames of the beam still to come */
    s16 shrunk;                        /* +0x10 1 = the target has been shrunk; never read */
    s16 swing;                         /* +0x12 the beam's swing, 4096 = a turn */
    s16 swing_step;                    /* +0x14 */
    s16 state;                         /* +0x16 UFO_... */
} UfoAttack;

typedef struct {                       /* the saucer, 0x16 bytes */
    SVECTOR pos;                       /* +0x00 */
    SVECTOR start;                     /* +0x08 never read */
    s16 radius;                        /* +0x10 of its circle round the target, */
    s16 angle;                         /* +0x12 the place on it, 4096 = a turn, */
    s16 radius_step;                   /* +0x14 and what one frame takes off the radius */
} Ufo;

/* ufo_attack.state */
#define UFO_RETURNS (-1)               /* after a counter: start again above the new target */
#define UFO_WAITS 0
#define UFO_COMES 1
#define UFO_BEAM 2
#define UFO_SHRINKS 3
#define UFO_LEAVES 4
#define UFO_HOLDS 5
#define UFO_GROWS 6

#define BEAM_LINKS 18
#define PLATES 10

#endif
