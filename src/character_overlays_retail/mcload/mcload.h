/*
 * mcload.h -- McLoad's overlay (character id 16): his types, his variables and his routines, with their offsets.
 *
 * One source for both sides: P1's copy is loaded at 801CC510 and P2's at 801D3B64. "ovl+" counts from there, and the
 * tools add the base of the copy they build. The bss (from ovl+0x3B94) is cleared by the loader.
 */
#ifndef MCLOAD_H
#define MCLOAD_H

#include "../character.h"
#include "../shared/props.h"
#include "../shared/copy_rotation.h"

/* what the shared files ask for */
#define OWN(name) McLoad_##name
#define PLAIN(name) McLoad_##name
#define PROP_MODEL (P2 ? g_PropNodesP2 : g_PropNodesP1)
#define RING_TEX (&g_McLoadTex[P2][2])
#define SPARK_TEX (&g_McLoadTex[P2][1])
#define RETARGET_LIFT 100              /* how far over the new attacker's head a counter starts the props */
#define PLAIN_BLINK mcload_blink
#define PLAIN_TIME mcload_blink_time
#define PLAIN_FRAME mcload_blink_frame
#define PLAIN_EVENT 101                /* the events 101..103 show his face with the eyes open, half shut and shut */

#define MCLOAD 16

/* ---- types ---- */
typedef struct {                       /* a sparkle round him, 0x1C bytes */
    SVECTOR pos;                       /* +0x00 */
    s16 angle;                         /* +0x08 its two angles on the sphere round his head */
    s16 height;                        /* +0x0A */
    s16 size;                          /* +0x0C 32, growing to 80 */
    s16 dx, dy;                        /* +0x0E its speed once the sparkles fly apart */
    s16 unk12;                         /* +0x12 set to 0, never read */
    s16 unk14;
    s16 delay;                         /* +0x16 frames until it flies */
    s16 frame;                         /* +0x18 picture 0..3 */
    s16 unk1A;                         /* +0x1A set to 0, never read */
} Sparkle;

typedef struct {                       /* one of the attack's three sounds */
    s16 delay;                         /* +0x00 frames until it plays, counted once the first prop is off */
    s16 played;                        /* +0x02 */
} Sound;

typedef struct {                       /* the head shake */
    s16 phase;                         /* +0x00 0x800 = there and back */
    s16 speed;                         /* +0x02 */
    u8 state;                          /* +0x04 SHAKE_... */
} Shake;

enum { SHAKE_OFF, SHAKE_ON, SHAKE_ENDS };

/* the executable's texture records for character 16, for each side */
extern TexRecord g_McLoadTex[2][4];    /* 800543EC */

/* ---- data (data.c) ---- */
extern Cell ring_cell[4];              /* ovl+0x2E0C */
extern Cell spark_cell[4];             /* ovl+0x2E2C */
extern Cell sparkle_cell[4];           /* ovl+0x2E4C the first one is the trail's too */
extern s16 mcload_sfx[3];              /* ovl+0x2E6C */

/* ---- bss ---- */
extern SVECTOR props_target;           /* ovl+0x3B94 the opponent's head, which the props fly to */
extern s16 ring_radius;                /* ovl+0x3B9C */
extern s32 ring_depth;                 /* ovl+0x3BA0 */
extern s32 ring_p;                     /* ovl+0x3BA4 */
extern s32 ring_flag;                  /* ovl+0x3BA8 */
extern VECTOR ring_scale;              /* ovl+0x3BB4 */
extern s16 sparkle_radius;             /* ovl+0x3BC4 */
extern u8 mcload_face;                 /* ovl+0x3BC6 the picture his face shows, 0xFF = none yet */
extern u8 mcload_blink;                /* ovl+0x3BC7 1 = a blink runs */
extern u8 mcload_blink_time;           /* ovl+0x3BC8 frames since it started */
extern u8 mcload_blink_frame;          /* ovl+0x3BC9 0 open, 1 half shut, 2 shut */
extern Actor *props_actor[4];          /* ovl+0x3BD4 attacker, its companion, target, its companion */
extern Prop props[PROPS];              /* ovl+0x3BE4 */
extern s16 props_on;                   /* ovl+0x3CC4 */
extern s32 props_frames;               /* ovl+0x3CC8 how long the way back takes */
extern s8 props_missed;                /* ovl+0x3CCC 0 a hit, 1 a miss, 2 countered */
extern s16 props_power;                /* ovl+0x3CCE the attack power when a bar was last judged */
extern Ring rings[RINGS];              /* ovl+0x3CD4 */
extern Sparkle sparkles[SPARKLES];     /* ovl+0x3D24 */
extern MATRIX props_view;              /* ovl+0x3DF4 the attacker's space to view */
extern Link trails[SPARKLES][TRAIL];   /* ovl+0x3E14 */
extern Spark sparks[SPARKS];           /* ovl+0x4014 */
extern s16 props_phase_step;           /* ovl+0x408C */
extern s16 props_phase;                /* ovl+0x408E 0 to 0x800 while the rings and sparkles circle */
extern s8 props_show;                  /* ovl+0x4090 SHOW_... */
extern s8 props_stage_told;            /* ovl+0x4091 1: stage 11 has answered the hit */
extern Sound mcload_sounds[3];         /* ovl+0x4094 */
extern Shake mcload_shake;             /* ovl+0x40A4 */

/* ---- routines, in retail's order ---- */
void McLoad_GetActors(Actor *a, Actor **out);                 /* ovl+0x0064 */
void McLoad_SwapActors(Actor **actors);                       /* ovl+0x00E0 */
void McLoad_AttackReset(void);                                /* ovl+0x0104 */
void McLoad_AttackStart(Actor *a, u32 frames, int value);     /* ovl+0x0180 */
void McLoad_Retarget(Actor *a);                               /* ovl+0x04D8 */
void McLoad_AttackUpdate(Actor *a);                           /* ovl+0x07D4 */
void McLoad_PropsUpdate(Actor *a);                            /* ovl+0x0828 */
void McLoad_AttackJudge(Actor *a);                            /* ovl+0x0E20 */
void McLoad_PropDraw(Actor *a, s16 i);                        /* ovl+0x0F70 */
int McLoad_LineStep(s16 from_x, s16 from_y, s16 to_x, s16 to_y, SVECTOR *out, s16 steps); /* ovl+0x1148 */
void McLoad_RingsInit(void);                                  /* ovl+0x129C */
void McLoad_RingsUpdate(Actor *a);                            /* ovl+0x12F8 */
void McLoad_RingDraw(Ring *r);                                /* ovl+0x1490 */
void McLoad_SparklesInit(void);                               /* ovl+0x181C */
void McLoad_SparklesUpdate(Actor *a);                         /* ovl+0x1920 */
void McLoad_SparkleScatter(Actor *a);                         /* ovl+0x1CF4 */
void McLoad_SparkleFall(Actor *a);                            /* ovl+0x1F98 */
void McLoad_ChainInit(Link *link, SVECTOR *at, s16 count);    /* ovl+0x222C */
void McLoad_ChainFollow(SVECTOR *at, Link *link);             /* ovl+0x22B4 */
void McLoad_SparksClear(void);                                /* ovl+0x234C */
void McLoad_SparkAt(s16 i, SVECTOR *at);                      /* ovl+0x238C */
void McLoad_SparksDraw(void);                                 /* ovl+0x23D8 never called */
void McLoad_SoundsInit(void);                                 /* ovl+0x2530 */
void McLoad_SoundsUpdate(void);                               /* ovl+0x2598 */
void McLoad_ShakeOff(Actor *a);                               /* ovl+0x2658 */
void McLoad_ShakeEvent(Actor *a, s16 code);                   /* ovl+0x2664 */
void McLoad_ShakeIfOn(Actor *a);                              /* ovl+0x26CC */
void McLoad_Shake(Actor *a);                                  /* ovl+0x26F8 */
void McLoad_NodeMap(Actor *a);                                /* ovl+0x27DC g_CharSetup[side][16] */
void McLoad_Event(Actor *a, unsigned code);                   /* ovl+0x28FC g_ActorEventHandlers[side][16] */
void McLoad_AttackEvent(Actor *a, int value, int frames);     /* ovl+0x2BB4 g_CharAttackEventTable[side][16] */
void McLoad_Blink(Actor *a, int command);                     /* ovl+0x2BDC */
void McLoad_PrePose(Actor *a);                                /* ovl+0x2D00 g_CharPrePoseTable[side][16] */
void McLoad_PostPose(Actor *a);                               /* ovl+0x2D20 g_CharPostPoseTable[side][16] */
void McLoad_Setup(Actor *a);                                  /* ovl+0x2DC8 g_CharInit[side][16] */

#endif
