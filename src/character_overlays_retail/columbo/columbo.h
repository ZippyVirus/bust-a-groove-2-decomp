/*
 * columbo.h -- Columbo's overlay (character id 12): its types, its variables and its routines, with their offsets.
 *
 * One source for both sides: P1's copy is loaded at 801CC510 and P2's at 801D3B64. "ovl+" counts from there, and the
 * tools add the base of the copy they build. The bss (from ovl+0x2448) is cleared by the loader.
 */
#ifndef COLUMBO_H
#define COLUMBO_H

#include "../character.h"
#include "../shared/columbo.h"

/* what the shared files ask for */
#define OWN(name) Columbo_##name
#define COLUMBO(name) Columbo_##name
#define PLAIN(name) Columbo_##name
#define SQUASH_SFX 0x1C07
#define PLAIN_BLINK columbo_blink
#define PLAIN_TIME columbo_blink_time
#define PLAIN_FRAME columbo_blink_frame
#define PLAIN_EVENT 101                /* the events 101..103 show his eye open, half shut and shut */

typedef struct {                       /* what falls on the target, 0x62 bytes */
    VECTOR from;                       /* +0x00 after a counter: where it turned back, */
    VECTOR way;                        /* +0x10 and the way from there */
    VECTOR pos;                        /* +0x20 */
    VECTOR scale;                      /* +0x30 */
    VECTOR rest_scale;                 /* +0x40 the scale it wobbles round */
    s16 angle;                         /* +0x50 0x400..0x800 while it falls, 0..0x400 on the way back */
    s16 wobble;                        /* +0x52 0..0x800 for each wobble */
    s16 step;                          /* +0x54 what one frame adds to the angle */
    s16 wide, high;                    /* +0x56 how much wider the first wobble makes it, and how much lower */
    s16 height;                        /* +0x5A where it falls from */
    s32 wobbles;                       /* +0x5C how many are over, 0..3 */
    u8 on;                             /* +0x60 1 = it moves and is drawn */
    u8 phase;                          /* +0x61 PROP_... */
} Prop;

/* ---- bss ---- */
extern u8 columbo_eye;                 /* ovl+0x2448 the eye picture shown, 0xFF = none yet */
extern u8 columbo_blink;               /* ovl+0x2449 1 = a blink runs */
extern u8 columbo_blink_time;          /* ovl+0x244A frames since it started */
extern u8 columbo_blink_frame;         /* ovl+0x244B 0 open, 1 half shut, 2 shut */
/* the attack */
extern Actor *attack_actors[4];        /* ovl+0x2458 attacker, its companion, target, its companion */
extern Attack attack;                  /* ovl+0x2468 */
extern Prop prop;                      /* ovl+0x2478 what falls on the target */
extern SquashSpring squash;            /* ovl+0x24E8 */
extern u8 prop_whistled;               /* ovl+0x24F2 1 = the sound of the fall has been played */
extern u8 stage_hit;                   /* ovl+0x24F3 1 = stage 11 has to be told about the hit */
extern u8 stage_hit_told;              /* ovl+0x24F4 its answer, 0 = not yet */

/* ---- routines, in retail's order ---- */
void Columbo_GetActors(Actor *a, Actor **out);           /* ovl+0x0004 */
void Columbo_SwapActors(Actor **actors);                 /* ovl+0x0080 */
void Columbo_AttackReset(void);                          /* ovl+0x00A4 */
void Columbo_AttackStart(Actor *a, u32 frames, int value); /* ovl+0x00C0 */
void Columbo_PropRetarget(Actor *a);                     /* ovl+0x036C */
void Columbo_AttackUpdate(Actor *a);                     /* ovl+0x0600 */
void Columbo_SquashUpdate(Actor *a);                     /* ovl+0x0694 */
void Columbo_PropUpdate(Actor *a);                       /* ovl+0x0C5C */
void Columbo_PropFlyBack(void);                          /* ovl+0x0CF4 */
void Columbo_PropFall(void);                             /* ovl+0x0DD8 */
void Columbo_PropBounce(void);                           /* ovl+0x0F34 */
void Columbo_PropDraw(Actor *a);                         /* ovl+0x1040 */
void Columbo_NodeMap(Actor *a);                          /* ovl+0x113C g_CharSetup[side][12] */
void Columbo_Event(Actor *a, unsigned code);             /* ovl+0x11F0 g_ActorEventHandlers[side][12] */
void Columbo_AttackEvent(Actor *a, int value, int frames); /* ovl+0x154C g_CharAttackEventTable[side][12] */
void Columbo_Blink(Actor *a, int command);               /* ovl+0x1574 */
void Columbo_PrePose(Actor *a);                          /* ovl+0x1698 g_CharPrePoseTable[side][12] */
void Columbo_PostPose(Actor *a);                         /* ovl+0x16A0 g_CharPostPoseTable[side][12] */
void Columbo_Setup(Actor *a);                            /* ovl+0x1748 g_CharInit[side][12] */

#endif
