/*
 * kelly.h -- Kelly's overlay (character id 4): her types, her variables and her routines, with their offsets.
 *
 * One source for both sides: P1's copy is loaded at 801CC510 and P2's at 801D3B64. "ovl+" counts from there, and the
 * tools add the base of the copy they build. The bss (from ovl+0x61EC) is cleared by the loader.
 */
#ifndef KELLY_H
#define KELLY_H

#include "../character.h"
#include "../shared/props.h"

/* what the shared files ask for */
#define OWN(name) Kelly_##name
#define PROP_MODEL (P2 ? g_PropNodesP2 : g_PropNodesP1)
#define RING_TEX (&g_KellyTex[P2][2])
#define SPARK_TEX (&g_KellyTex[P2][1])
#define RETARGET_LIFT 500              /* how far over the new attacker's head a counter starts the props */
#define BLINK kelly_blink
#define BLINK_TIME kelly_blink_time
#define BLINK_FRAME kelly_blink_frame
#define HAIR_LENGTH 6281               /* 196 units */

#define KELLY 4

/* ---- types ---- */
typedef struct {                       /* a sparkle round her, 0x18 bytes */
    SVECTOR pos;                       /* +0x00 */
    s16 angle;                         /* +0x08 its two angles on the sphere round her head */
    s16 height;                        /* +0x0A */
    s16 size;                          /* +0x0C 48..95, by chance */
    s16 dx, dy;                        /* +0x0E its speed once the sparkles fly apart */
    s16 unk12;                         /* +0x12 set to 0, never read */
    s16 unk14;
    s16 delay;                         /* +0x16 frames until it flies */
} Sparkle;

typedef struct {                       /* one of the attack's three sounds */
    s16 delay;                         /* +0x00 frames until it plays, counted once kelly_sounds_on is set */
    s16 played;                        /* +0x02 */
} Sound;

typedef struct RibbonLink {            /* a line across the ribbon, 0x2C bytes */
    SVECTOR a, b;                      /* +0x00 its two ends */
    SVECTOR old_a, old_b;              /* +0x10 where they were the frame before */
    s16 red;                           /* +0x20 256 at the hand, 32 less for each link */
    s16 unk22;
    struct RibbonLink *prev;           /* +0x24 towards the hand, 0 there */
    struct RibbonLink *next;           /* +0x28 0 at the end */
} RibbonLink;

#define RIBBON 8                       /* links of the ribbon */
#define HAIR 4                         /* nodes of her hair, each one hanging from the one before */

enum { BLINK_OFF, BLINK_BOTH, BLINK_A, BLINK_B };    /* kelly_blink: which eyes shut */

/* ---- the executable, as only Kelly uses it ---- */
extern TexRecord g_KellyTex[2][4];     /* 800534EC the texture records for character 4, for each side */
extern Actor *g_PoseActor_Kelly;       /* 80060E1C the dancer that is posed */
void LoadAverage12(s32 *v0, s32 *v1, s32 p0, s32 p1, s32 *out);                     /* 800479DC (v0 p0 + v1 p1) >> 12 */
void Pose_BlendMatrix(MATRIX *a, MATRIX *b, MATRIX *out, s32 weight, s32 count);    /* 80012140 */
int Segment_HitPlane(VECTOR *from, VECTOR *to, VECTOR *a, VECTOR *b, VECTOR *c, VECTOR *hit); /* 80018998 0 = it meets the plane */

/* ---- data (data.c) ---- */
extern const s16 inverse_sqrt[192];    /* ovl+0x0064 */
extern Cell ring_cell[4];              /* ovl+0x54F0 */
extern Cell spark_cell[4];             /* ovl+0x5510 */
extern Cell sparkle_cell;              /* ovl+0x5530 */
extern s16 kelly_sfx[3];               /* ovl+0x5538 */
extern SVECTOR ribbon_start_b;         /* ovl+0x5540 the ribbon's two edges in the axes of the hand: in its first frame */
extern SVECTOR ribbon_start_a;         /* ovl+0x5548 */
extern SVECTOR ribbon_edge_b;          /* ovl+0x5550 and in every further one */
extern SVECTOR ribbon_edge_a;          /* ovl+0x5558 */

/* ---- bss ---- */
extern SVECTOR props_target;           /* ovl+0x61EC the opponent's head, which the props fly to */
extern s16 ring_radius;                /* ovl+0x61F4 */
extern s32 ring_depth;                 /* ovl+0x61F8 */
extern s32 ring_p;                     /* ovl+0x61FC */
extern s32 ring_flag;                  /* ovl+0x6200 */
extern VECTOR ring_scale;              /* ovl+0x620C */
extern s16 sparkle_radius;             /* ovl+0x621C */
extern VECTOR kelly_hair_tip[HAIR];    /* ovl+0x622C where each hair node points */
extern u8 kelly_eye_a_shown;           /* ovl+0x626C the picture each eye and the mouth show, 0xFF = none yet */
extern u8 kelly_eye_b_shown;           /* ovl+0x626D */
extern u8 kelly_mouth_shown;           /* ovl+0x626E */
extern u8 kelly_blink;                 /* ovl+0x626F BLINK_... */
extern u8 kelly_blink_time;            /* ovl+0x6270 frames since it started */
extern u8 kelly_blink_frame;           /* ovl+0x6271 0 open, 1 half shut, 2 shut */
extern u8 kelly_posed;                 /* ovl+0x6272 nodes posed in this frame so far, without the root */
extern u8 kelly_no_blink;              /* ovl+0x6273 */
extern u8 kelly_hand_a_shown;          /* ovl+0x6274 the node each hand shows */
extern u8 kelly_hand_b_shown;          /* ovl+0x6275 */
/* her nodes, which differ between the two costumes (Setup) */
extern u8 kelly_hand_a;                /* ovl+0x6276 the first hand, and five shapes for it */
extern u8 kelly_hand_a1;               /* ovl+0x6277 */
extern u8 kelly_hand_a2;               /* ovl+0x6278 */
extern u8 kelly_hand_a3;               /* ovl+0x6279 */
extern u8 kelly_hand_b;                /* ovl+0x627A the second hand, and three shapes for it */
extern u8 kelly_hand_b1;               /* ovl+0x627B */
extern u8 kelly_hand_b2;               /* ovl+0x627C */
extern u8 kelly_hand_b3;               /* ovl+0x627D */
extern u8 kelly_hand_a4;               /* ovl+0x627E */
extern u8 kelly_hand_a5;               /* ovl+0x627F */
extern u8 kelly_hair;                  /* ovl+0x6280 the first node of the hair */
extern u8 kelly_guard_1;               /* ovl+0x6281 what the hair must not go through: for hair node 1 */
extern u8 kelly_guard_2;               /* ovl+0x6282 for node 2 */
extern u8 kelly_guard_3;               /* ovl+0x6283 for the other two */
extern u8 kelly_hair_2;                /* ovl+0x6284 the other nodes of the hair */
extern u8 kelly_hair_3;                /* ovl+0x6285 */
extern u8 kelly_hair_4;                /* ovl+0x6286 */
extern u8 kelly_first_part;            /* ovl+0x6287 the number that stands for body part 0 */
extern u8 kelly_part_a;                /* ovl+0x6288 and for the two hands */
extern u8 kelly_part_b;                /* ovl+0x6289 */
extern Actor *props_actor[4];          /* ovl+0x628C attacker, its companion, target, its companion */
extern Prop props[PROPS];              /* ovl+0x629C */
extern s16 props_on;                   /* ovl+0x637C */
extern s32 props_frames;               /* ovl+0x6380 how long the way back takes */
extern s8 props_missed;                /* ovl+0x6384 0 a hit, 1 a miss, 2 countered */
extern s16 props_power;                /* ovl+0x6386 the attack power when a bar was last judged */
extern Ring rings[RINGS];              /* ovl+0x638C */
extern Sparkle sparkles[SPARKLES];     /* ovl+0x63DC */
extern MATRIX props_view;              /* ovl+0x648C the attacker's space to view */
extern Link trails[SPARKLES][TRAIL];   /* ovl+0x64AC */
extern Spark sparks[SPARKS];           /* ovl+0x66AC */
extern s16 props_phase_step;           /* ovl+0x6724 */
extern s16 props_phase;                /* ovl+0x6726 0 to 0x800 while the rings and sparkles circle */
extern s8 props_show;                  /* ovl+0x6728 SHOW_... */
extern s8 props_stage_told;            /* ovl+0x6729 1: stage 11 has answered the hit */
extern Sound kelly_sounds[3];          /* ovl+0x672C */
extern s8 kelly_sounds_on;             /* ovl+0x6738 1: the sounds' delays are counted */
extern s8 kelly_sounds_wait;           /* ovl+0x6739 frames until then */
extern RibbonLink ribbon[RIBBON];      /* ovl+0x673C */
extern SVECTOR ribbon_head_a;          /* ovl+0x689C the two edges at the hand, in the dancer's space */
extern SVECTOR ribbon_head_b;          /* ovl+0x68A4 */
extern u8 ribbon_on;                   /* ovl+0x68AC */

/* ---- routines, in retail's order ---- */
void Kelly_GetActors(Actor *a, Actor **out);                 /* ovl+0x01E4 */
void Kelly_SwapActors(Actor **actors);                       /* ovl+0x0260 */
void Kelly_AttackReset(void);                                /* ovl+0x0284 */
void Kelly_AttackStart(Actor *a, u32 frames, int value);     /* ovl+0x0300 */
void Kelly_Retarget(Actor *a);                               /* ovl+0x0694 */
void Kelly_AttackUpdate(Actor *a);                           /* ovl+0x0990 */
void Kelly_PropsUpdate(Actor *a);                            /* ovl+0x09E4 */
void Kelly_AttackJudge(Actor *a);                            /* ovl+0x1014 */
void Kelly_PropDraw(Actor *a, s16 i);                        /* ovl+0x1164 */
int Kelly_LineStep(s16 from_x, s16 from_y, s16 to_x, s16 to_y, SVECTOR *out, s16 steps); /* ovl+0x133C */
void Kelly_RingsInit(void);                                  /* ovl+0x1490 */
void Kelly_RingsUpdate(Actor *a);                            /* ovl+0x14EC */
void Kelly_RingDraw(Ring *r);                                /* ovl+0x1684 */
void Kelly_SparklesInit(void);                               /* ovl+0x1A10 */
void Kelly_SparklesUpdate(Actor *a);                         /* ovl+0x1B2C */
void Kelly_SparkleScatter(Actor *a);                         /* ovl+0x1EA8 */
void Kelly_SparkleFall(Actor *a);                            /* ovl+0x214C */
void Kelly_ChainInit(Link *link, SVECTOR *at, s16 count);    /* ovl+0x23B8 */
void Kelly_ChainFollow(SVECTOR *at, Link *link);             /* ovl+0x2440 */
void Kelly_SparksClear(void);                                /* ovl+0x24D8 */
void Kelly_SparkAt(s16 i, SVECTOR *at);                      /* ovl+0x2518 */
void Kelly_SparksDraw(void);                                 /* ovl+0x2564 */
void Kelly_SoundsInit(void);                                 /* ovl+0x26BC */
void Kelly_SoundsUpdate(void);                               /* ovl+0x2734 */
void Kelly_RibbonOff(Actor *a);                              /* ovl+0x27F8 */
void Kelly_RibbonStart(Actor *a);                            /* ovl+0x2814 */
void Kelly_RibbonUpdate(Actor *a);                           /* ovl+0x292C */
void Kelly_RibbonInit(void);                                 /* ovl+0x2A74 */
void Kelly_RibbonDraw(Actor *a);                             /* ovl+0x2B34 */
void Kelly_MatrixNormal(MATRIX *in, MATRIX *out);            /* ovl+0x2E6C assembly */
void Kelly_VecNormalize(void);                               /* ovl+0x2F7C assembly: takes t0..t2 */
void Kelly_HairTip(MATRIX *m, VECTOR *tip);                  /* ovl+0x3050 */
void Kelly_HairUpdate(Actor *a, int i);                      /* ovl+0x3154 */
void Kelly_PoseNodes(Node *node, MATRIX *parent, VECTOR *scale); /* ovl+0x38D4 */
void Kelly_Pose(Node *node, MATRIX *place, VECTOR *scale, MATRIX *root, s32 blend, VECTOR *pos); /* ovl+0x3AEC the executable calls it for her */
void Kelly_NodeMap(Actor *a);                                /* ovl+0x3DBC g_CharSetup[side][4] */
void Kelly_Event(Actor *a, unsigned code);                   /* ovl+0x3FE4 g_ActorEventHandlers[side][4] */
void Kelly_AttackEvent(Actor *a, int value, int frames);     /* ovl+0x4A70 g_CharAttackEventTable[side][4] */
void Kelly_Blink(Actor *a, int command);                     /* ovl+0x4A98 */
void Kelly_PrePose(Actor *a);                                /* ovl+0x4D1C g_CharPrePoseTable[side][4] */
void Kelly_PostPose(Actor *a);                               /* ovl+0x4D24 g_CharPostPoseTable[side][4] */
void Kelly_Setup(Actor *a);                                  /* ovl+0x4E1C g_CharInit[side][4] */

#endif
