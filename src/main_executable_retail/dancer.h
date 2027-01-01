/*
 * dancer.h -- the dancer's record and its clip controller, as the main program's clip and pose routines use them
 * (animation_request.c, clip_step.c, dancer_pose.c, dancer_draw.c).
 *
 * Offsets are Confirmed by those routines. Field names are Likely: they come from what the routines do with them.
 */
#ifndef DANCER_H
#define DANCER_H

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct { s16 m[3][3]; s32 t[3]; } MATRIX;       /* PsyQ, 0x20 bytes */
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;

/* field by field: the compiler can keep the values in registers (a struct assignment copies them as one block) */
#define COPY_VECTOR(d, s) ((d).vx = (s).vx, (d).vy = (s).vy, (d).vz = (s).vz, (d).pad = (s).pad)

typedef struct Node {                  /* 0xB0 bytes; an actor's nodes are an array of these */
    u8 head[0x18];
    VECTOR bind;                       /* +0x18 place relative to the parent */
    s32 unk_28;
    MATRIX world;                      /* +0x2C world matrix; t[1] (+0x44) = height */
    MATRIX light;                      /* +0x4C */
    MATRIX screen;                     /* +0x6C camera x world */
    void *mesh;                        /* +0x8C */
    struct Node *parent;               /* +0x90 */
    struct Node *sibling;              /* +0x94 */
    struct Node *child;                /* +0x98 */
    struct Node *next;                 /* +0x9C next in array order */
    u8 rest[0x10];
} Node;

typedef struct {                       /* a clip's descriptor */
    u16 loop_shift;                    /* +0 added to the frame number before the loop's turn is looked for */
    u16 frames;                        /* +2 frame count */
    u8 in_place;                       /* +4 nonzero: the root is not moved on when the clip starts again */
    u8 once;                           /* +5 nonzero: stays on the last frame, else it loops */
    u16 key[1];                        /* +6 frames - 1 entries: nonzero = a key frame. The clip's events follow */
} ClipDesc;

typedef struct Actor {
    u8 active;                         /* +0x000 nonzero = drawn and updated (companions start inactive) */
    u8 shown_a, shown_b;               /* +0x001 both must be nonzero to be drawn */
    u8 posed;                          /* +0x003 nonzero after the first pose; staged starts clear it */
    u8 kind;                           /* +0x004 character id, 0xFF = none */
    u8 side;                           /* +0x005 0 = P1, 1 = P2; 2 / 3 = their companions */
    u8 costume;                        /* +0x006 */
    u8 giant;                          /* +0x007 */
    u8 visible;                        /* +0x008 drawn in this frame */
    u8 unk_009[3];
    s32 *model;                        /* +0x00C the model file; its first word is the node count */
    void *clips;                       /* +0x010 the clip file, shared with the companion */
    u8 *packets;                       /* +0x014 where the model's drawing packets start */
    u8 *shadow_packets[2];             /* +0x018 and those of the shadow, per display buffer */
    u32 *shadow[2];                    /* +0x020 set by Shadow_BuildPrims */
    Node *nodes;                       /* +0x028 */
    MATRIX pose[30];                   /* +0x02C this frame's joint matrices; t[0] == 0x80000000: unused */
    MATRIX kept[30];                   /* +0x3EC the last drawn pose, for cross-fades */
    MATRIX root_matrix;                /* +0x7AC */
    u8 channel[30];                    /* +0x7CC clip channel per joint, 0xFF = none */
    u8 node_map[0x26];                 /* +0x7EA body part -> node index */
    VECTOR pos;                        /* +0x810 world position */
    u32 clip_count;                    /* +0x820 */
    u8 **clip_data;                    /* +0x824 */
    u16 *clip_len;                     /* +0x828 clip lengths in frames */
    ClipDesc **clip_desc;              /* +0x82C */
    u8 sampler[0x4E4];                 /* +0x830 decoded clip state (clip_stream.c) */
    MATRIX key_pose[2][30];            /* +0xD14 two sampled key poses */
    u8 *key_clip[2];                   /* +0x1494 the clip each of them was sampled from */
    u32 key_frame[2];                  /* +0x149C and the frame */
    MATRIX root;                       /* +0x14A4 root; its t[] (+0x14B8) is the offset added to the pose */
    MATRIX draw;                       /* +0x14C4 composed with the camera to draw the actor */
    VECTOR scale_a;                    /* +0x14E4 three scales, multiplied (4.12 fixed point) */
    VECTOR scale_b;                    /* +0x14F4 */
    VECTOR scale_c;                    /* +0x1504 */
    VECTOR scale_base;                 /* +0x1514 the scale at the start */
    VECTOR spawn;                      /* +0x1524 position at the start */
    VECTOR bind;                       /* +0x1534 the root node's bind position, scaled */
    u16 squash;                        /* +0x1544 height scale of the pose, 0x1000 = 1.0 */
    u16 blend;                         /* +0x1546 cross-fade weight of the new pose, 0x1000 = 1.0 */
    u16 tween;                         /* +0x1548 weight of the next frame, 0x1000 = 1.0 */
    u8 unk_154A[2];
    u32 clip;                          /* +0x154C clip playing */
    u32 next_clip;                     /* +0x1550 clip of the next frame */
    u32 frame;                         /* +0x1554 */
    u32 next_frame;                    /* +0x1558 */
    MATRIX light;                      /* +0x155C light directions */
    MATRIX color;                      /* +0x157C SetColorMatrix source */
    u8 back_rgb[3];                    /* +0x159C SetBackColor r, g, b */
    u8 unk_159F[0x189];
} Actor;                               /* 0x1728 bytes; the loader puts the nodes right behind it */

typedef struct {                       /* clip controller, 0x4C bytes; two per side (main dancer, companion) */
    Actor *actor;                      /* +0x00 */
    u16 blend;                         /* +0x04 cross-fade progress, 0x1000 = done */
    u16 blend_start;                   /* +0x06 where it starts for a new clip (0x400 normal, 0x200 slow) */
    u16 blend_rate;                    /* +0x08 added per frame (0x100 normal, 0x40 slow) */
    u8 key_frame;                      /* +0x0A (anim_fit_step.c) */
    u8 hold;                           /* +0x0B nonzero: fitted to the clip's end, not to its next key frame */
    u8 clamp_travel;                   /* +0x0C nonzero: the dancer stays within word_38 of root_offset */
    u8 silent;                         /* +0x0D nonzero: a new clip sends no reset events */
    u8 unk_0E[2];
    u32 fraction;                      /* +0x10 4.28 fraction of a frame */
    s32 rate;                          /* +0x14 added per tick */
    s32 span;                          /* +0x18 ticks to the next key frame, -1 = no more */
    s32 duration;                      /* +0x1C the clip's length in ticks */
    s32 ticks_left;                    /* +0x20 */
    s32 key;                           /* +0x24 the key frame being approached */
    VECTOR root_offset;                /* +0x28 swapped with the companion's */
    s32 word_38;                       /* +0x38 how far the dancer may travel; swapped together with root_offset */
    s32 word_3C;                       /* +0x3C its value at the start */
    u8 queued_clip;                    /* +0x40 clip (or two-part index) to start when wait runs out */
    s32 wait;                          /* +0x44 ticks until the queued clip starts (<= 0: nothing queued) */
    s32 queued_param;                  /* +0x48 clip parameter for the queued clip */
} AnimCtrl;

#define CLIP_PARAM_OWN_RATE ((s32)0xF8000000)   /* play at the clip's own rate, to its end */

#if __GNUC__ >= 4                      /* CC1PSX 2.95 has no _Static_assert */
#define AT(type, field, offset) _Static_assert(__builtin_offsetof(type, field) == offset, #field)
_Static_assert(sizeof(Node) == 0xB0, "node stride");
AT(Actor, nodes, 0x28);
AT(Actor, kept, 0x3EC);
AT(Actor, node_map, 0x7EA);
AT(Actor, pos, 0x810);
AT(Actor, sampler, 0x830);
AT(Actor, key_clip, 0x1494);
AT(Actor, root, 0x14A4);
AT(Actor, scale_a, 0x14E4);
AT(Actor, spawn, 0x1524);
AT(Actor, squash, 0x1544);
AT(Actor, clip, 0x154C);
AT(Actor, light, 0x155C);
AT(Actor, back_rgb, 0x159C);
_Static_assert(sizeof(Actor) == 0x1728, "actor size");
_Static_assert(sizeof(AnimCtrl) == 0x4C, "controller stride");
AT(AnimCtrl, root_offset, 0x28);
AT(AnimCtrl, queued_clip, 0x40);
AT(AnimCtrl, wait, 0x44);
#undef AT
#endif

#endif
