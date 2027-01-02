/*
 * shared/props.h -- the attack that McLoad's overlay and Kelly's share: its types.
 * The variables are the same ones, but each overlay has them at its own place, so each header declares them.
 */
#ifndef SHARED_PROPS_H
#define SHARED_PROPS_H

#define PROPS 7
#define RINGS 4
#define SPARKLES 7
#define TRAIL 3                        /* links behind each sparkle */
#define SPARKS 10

/* what a prop does (Prop.state) */
enum { PROP_WAITS, PROP_FLIES, PROP_MISSES, PROP_TUMBLES, PROP_LIES, PROP_GONE };
/* what the rings and the sparkles do (props_show) */
enum { SHOW_CIRCLES, SHOW_BURSTS, SHOW_FALLS };

typedef struct {                       /* one of the seven things that fly at the target, 0x20 bytes */
    SVECTOR pos;                       /* +0x00 */
    SVECTOR turn;                      /* +0x08 */
    s16 vx;                            /* +0x10 in flight: steps along the line in a frame; tumbling: its speed in x */
    s16 vy;                            /* +0x12 tumbling: how fast it falls */
    s16 ax;                            /* +0x14 in flight: what vx grows by in a frame */
    s16 size;                          /* +0x16 0x1000 = 1.0 */
    s16 shown;                         /* +0x18 */
    s16 delay;                         /* +0x1A frames until it sets off */
    s16 life;                          /* +0x1C frames it lies on the floor */
    s16 state;                         /* +0x1E PROP_... */
} Prop;

typedef struct {                       /* a ring round the dancer, 0x14 bytes */
    SVECTOR pos;                       /* +0x00 */
    SVECTOR size;                      /* +0x08 0x1000 = 1.0 */
    s16 frame;                         /* +0x10 picture 0..3 */
    s16 angle;                         /* +0x12 where it is on its way round, and how it is turned */
} Ring;

typedef struct Link {                  /* a link of the trail behind a sparkle, 0x18 bytes */
    SVECTOR pos;                       /* +0x00 */
    SVECTOR old;                       /* +0x08 where it was the frame before */
    struct Link *prev;                 /* +0x10 towards the head, 0 there */
    struct Link *next;                 /* +0x14 0 at the end */
} Link;

typedef struct {                       /* a spark where a prop hits, 0xC bytes */
    SVECTOR pos;                       /* +0x00 */
    s16 on;                            /* +0x08 */
    s16 frame;                         /* +0x0A picture 0..3 */
} Spark;

typedef struct { s16 u, v, w, h; } Cell; /* a picture in a texture */

/*
 * The seven props wait `lift` over the dancer's head. They set off one after the other, the first one after `wait` frames, and
 * have `flight` frames for the way to the opponent's head. The way is counted in steps of 1 in x (or in y, if that is longer):
 * vx = distance / flight / 2 of them in the first frame, and ax more in every further one, so that vx * flight and half of
 * ax * flight * flight are together about the distance.
 *
 * LAUNCH_ALOFT is the part before the waiting time is known, LAUNCH_FLIGHT the rest.
 */
#define LAUNCH_ALOFT(lift) \
    head = a->head; \
    from.vx = a->nodes[head].world.t[0]; \
    from.vy = a->nodes[head].world.t[1]; \
    from.vz = a->nodes[head].world.t[2]; \
    Effect_DancerPoint(&from, &from, a->side); \
    for (i = 0; i < PROPS; i++) { \
        p->pos.vx = from.vx; \
        p->pos.vy = from.vy; \
        p->pos.vz = from.vz + (lift); \
        p->vx = 0; \
        p->turn.vx = 0; \
        p->turn.vy = 0; \
        p->turn.vz = 0; \
        p->shown = 0; \
        p->vy = -200; \
        p->size = 0x600; \
        p->life = 120; \
        p->state = PROP_WAITS; \
        p++; \
    }

#define LAUNCH_FLIGHT(wait, flight) \
    for (i = 0; i < PROPS; i++) \
        props[i].delay = (wait) + i * 4; \
    target = g_DancerObjects[a->side ^ 1][0]; \
    target_head = target->head; \
    to.vx = target->nodes[target_head].world.t[0]; \
    to.vy = target->nodes[target_head].world.t[1]; \
    to.vz = target->nodes[target_head].world.t[2]; \
    Effect_DancerPoint(&to, &to, a->side ^ 1); \
    way.vx = to.vx - props[0].pos.vx; \
    way.vy = to.vy - props[0].pos.vy; \
    way.vz = to.vz - props[0].pos.vz; \
    vx = props[0].vx = way.vx / (flight) >> 1; \
    props[0].ax = (way.vx - vx * (flight)) * 2 / ((flight) * (flight)); \
    if (vx < 0) \
        props[0].vx = -vx; \
    ax = props[0].ax; \
    if (ax < 0) \
        props[0].ax = -ax; \
    for (i = 0; i < PROPS; i++) { \
        props[i].vx = props[0].vx; \
        props[i].ax = props[0].ax; \
    }

#endif
