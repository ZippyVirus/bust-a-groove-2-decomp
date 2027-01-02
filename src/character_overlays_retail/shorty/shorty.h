/*
 * shorty.h -- Shorty's overlay (character id 5): its types, its variables and its routines, with their offsets.
 *
 * One source for both sides: P1's copy is loaded at 801CC510 and P2's at 801D3B64. "ovl+" counts from there, and the
 * tools add the base of the copy they build. The bss (from ovl+0x52DC) is cleared by the loader.
 */
#ifndef SHORTY_H
#define SHORTY_H

#include "../character.h"
#include "../shared/columbo.h"

/* what the shared files ask for */
#define OWN(name) Shorty_##name
#define COLUMBO(name) Shorty_Columbo##name
#define PLAIN(name) Shorty_Columbo##name
#define SQUASH_SFX 0x1503
#define PLAIN_BLINK columbo_blink
#define PLAIN_TIME columbo_blink_time
#define PLAIN_FRAME columbo_blink_frame
#define PLAIN_EVENT 107                /* the events 107..109 show Columbo's eye open, half shut and shut */
#define HAIR_LENGTH 12563              /* 393 units */
#define BLINK shorty_blink
#define BLINK_TIME shorty_blink_time
#define BLINK_FRAME shorty_blink_frame

#define PARTS 7                        /* the prop's nodes */
#define DROPS 8

typedef struct {                       /* what falls on the target, 0x4C bytes */
    VECTOR pos;                        /* +0x00 */
    VECTOR from;                       /* +0x10 after a counter: where it turned back, */
    VECTOR way;                        /* +0x20 and the way from there */
    VECTOR scale;                      /* +0x30 */
    s16 half_bar;                      /* +0x40 after a counter: how many frames the way back takes; never read */
    s16 angle;                         /* +0x42 0x400..0x800 while it falls, 0..0x400 on the way back, 0..0x800 in the hop */
    s16 step;                          /* +0x44 what one frame adds to the angle */
    s16 hop;                           /* +0x46 how high it hops */
    s16 height;                        /* +0x48 where it falls from */
    u8 on;                             /* +0x4A 1 = it moves and is drawn */
    u8 phase;                          /* +0x4B PROP_... */
} Prop;

typedef struct {                       /* one of its nodes, 0x14 bytes */
    VECTOR scale;                      /* +0x00 4096 = 1.0 */
    s16 angle;                         /* +0x10 of the wobble, 0..0x800 */
    u8 state;                          /* +0x12 of the whole landing, in the first record only */
    u8 unk13;
} PropPart;

typedef struct {                       /* one of the drops round the prop, 0x14 bytes */
    SVECTOR pos;                       /* +0x00 */
    s16 x, z;                          /* +0x08 its place round the prop */
    s16 angle;                         /* +0x0C */
    s16 swing;                         /* +0x0E how far it turns */
    s16 bob;                           /* +0x10 how far it goes up */
    u8 left;                           /* +0x12 1 = it turns the other way */
    u8 unk13;
} Drop;

typedef struct {                       /* Columbo's jump off her hand, 11 bytes */
    u16 angle;                         /* +0x00 0..0x800 */
    s16 wide, high;                    /* +0x02 */
    s16 x, y;                          /* +0x06 where it starts */
    s8 state;                          /* +0x0A -1 she carries him, 1 he jumps, 0 he dances */
} Jump;

/* ---- data ---- */
extern const s16 inverse_sqrt[192];    /* ovl+0x0004 */
extern s32 shorty_part_width[PARTS];   /* ovl+0x4658 how much wider each part gets in the landing */

/* ---- bss ---- */
extern s32 shorty_wobble;              /* ovl+0x52DC the wobble that runs, 1 or 2 */
extern u8 shorty_eye_a;                /* ovl+0x52E0 the pictures shown, 0xFF = none yet: one eye, */
extern u8 shorty_eye_b;                /* ovl+0x52E1 the other, */
extern u8 columbo_eye;                 /* ovl+0x52E2 Columbo's, */
extern u8 shorty_face;                 /* ovl+0x52E3 and a fourth one that changes every two seconds */
extern u8 shorty_blink;                /* ovl+0x52E4 1 = both eyes blink, 2 or 3 = she shuts one for longer */
extern u8 shorty_blink_time;           /* ovl+0x52E5 frames since it started */
extern u8 shorty_blink_frame;          /* ovl+0x52E6 0 open, 1 half shut, 2 shut */
extern u8 columbo_blink;               /* ovl+0x52E7 */
extern u8 columbo_blink_time;          /* ovl+0x52E8 */
extern u8 columbo_blink_frame;         /* ovl+0x52E9 */
/* the hair */
extern MATRIX hair_last_a;             /* ovl+0x52EC the two strands' nodes as they were drawn last, */
extern MATRIX hair_last_b;             /* ovl+0x530C */
extern MATRIX hair_last_head;          /* ovl+0x532C and the head's */
extern VECTOR hair_speed_a;            /* ovl+0x534C */
extern VECTOR hair_speed_b;            /* ovl+0x535C */
extern VECTOR hair_tip_a;              /* ovl+0x536C the tips: they follow the head late */
extern VECTOR hair_tip_b;              /* ovl+0x537C */
extern s32 hair_fling;                 /* ovl+0x538C 0..10: for how long her head has turned fast */
extern u8 shorty_no_blink;             /* ovl+0x5390 1 = no blinks at random */
/* numbers of her model's nodes, which depend on the costume */
extern u8 shorty_node_0;               /* ovl+0x5391 never read */
extern u8 shorty_node_1;               /* ovl+0x5392 never read */
extern u8 shorty_hair_a;               /* ovl+0x5393 */
extern u8 shorty_hair_b;               /* ovl+0x5394 */
extern u8 shorty_head;                 /* ovl+0x5395 */
/* the attack */
extern Actor *attack_actors[4];        /* ovl+0x539C attacker, its companion, target, its companion */
extern Attack attack;                  /* ovl+0x53AC */
extern Prop prop;                      /* ovl+0x53BC */
extern PropPart prop_part[PARTS];      /* ovl+0x540C */
extern Drop drop[DROPS];               /* ovl+0x549C */
extern SquashSpring squash;            /* ovl+0x553C */
extern u8 stage_hit;                   /* ovl+0x5546 1 = stage 11 has to be told about the hit */
extern u8 stage_hit_told;              /* ovl+0x5547 its answer, 0 = not yet */
extern s16 drop_height;                /* ovl+0x5548 the drops' height above the prop's last node */
extern s16 drop_scale;                 /* ovl+0x554A */
extern s16 drop_angle;                 /* ovl+0x554C 0..0x800 while they bob */
extern u8 drop_phase;                  /* ovl+0x554E 1 and 3 = they follow the prop, 2 = they bob too */
extern u8 prop_whistled;               /* ovl+0x554F 1 = the sound of the fall has been played */
/* Columbo on her hand */
extern Jump jump;                      /* ovl+0x555C */
extern Actor *columbo;                 /* ovl+0x5568 */

/* ---- routines, in retail's order ---- */
void Shorty_GetActors(Actor *a, Actor **out);            /* ovl+0x0184 */
void Shorty_SwapActors(Actor **actors);                  /* ovl+0x0200 */
void Shorty_AttackReset(void);                           /* ovl+0x0224 */
void Shorty_AttackStart(Actor *a, u32 frames, int value); /* ovl+0x0240 */
void Shorty_PropRetarget(Actor *a);                      /* ovl+0x0644 */
void Shorty_AttackUpdate(Actor *a);                      /* ovl+0x0ABC */
void Shorty_SquashUpdate(Actor *a);                      /* ovl+0x0B50 */
void Shorty_PropUpdate(Actor *a);                        /* ovl+0x1118 */
void Shorty_PropFlyBack(void);                           /* ovl+0x11C0 */
void Shorty_PropFall(void);                              /* ovl+0x12A4 */
void Shorty_PropBounce(void);                            /* ovl+0x13FC */
void Shorty_DrawDrops(Actor *a, Node *at);               /* ovl+0x1740 */
void Shorty_PropDraw(Actor *a);                          /* ovl+0x1B94 */
void Shorty_SpriteTurned(u8 r, u8 g, u8 b, SVECTOR *at, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, u16 angle, s32 semi, u32 *ot); /* ovl+0x1DC8 */
void Shorty_ColumboInit(Actor *a);                       /* ovl+0x2168 */
void Shorty_ColumboJump(Actor *a);                       /* ovl+0x21C0 */
void Shorty_ColumboRelease(Actor *a);                    /* ovl+0x23C4 */
void Shorty_NodeMap(Actor *a);                           /* ovl+0x2624 g_CharSetup[side][5] */
void Shorty_ColumboNodeMap(Actor *a);                    /* ovl+0x282C the executable calls it for her companion */
void Shorty_Event(Actor *a, unsigned code);              /* ovl+0x28E0 g_ActorEventHandlers[side][5] */
void Shorty_AttackEvent(Actor *a, int value, int frames); /* ovl+0x3198 g_CharAttackEventTable[side][5] */
void Shorty_Blink(Actor *a, int command);                /* ovl+0x31C0 */
void Shorty_ColumboBlink(Actor *a, int command);         /* ovl+0x3444 */
void Shorty_MatrixNormal(MATRIX *in, MATRIX *out);       /* ovl+0x3568 */
void Shorty_VecNormalize(void);                          /* ovl+0x3678 in t0..t2, not a C routine */
void Shorty_HairTipA(MATRIX *m, VECTOR *tip);            /* ovl+0x374C */
void Shorty_HairTipB(MATRIX *m, VECTOR *tip);            /* ovl+0x385C */
void Shorty_HairSpring(Actor *a);                        /* ovl+0x396C the executable calls it after her pose */
void Shorty_PrePose(Actor *a);                           /* ovl+0x4408 g_CharPrePoseTable[side][5] */
void Shorty_ColumboPrePose(Actor *a);                    /* ovl+0x4410 the executable calls it before Columbo's pose */
void Shorty_PostPose(Actor *a);                          /* ovl+0x4430 g_CharPostPoseTable[side][5] */
void Shorty_Setup(Actor *a);                             /* ovl+0x4584 g_CharInit[side][5] */

#endif
