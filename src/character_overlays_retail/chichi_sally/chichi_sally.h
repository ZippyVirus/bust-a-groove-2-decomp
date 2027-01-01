/*
 * chichi_sally.h -- Chichi and Sally's overlay (character id 14): its types, its variables and its routines, with their
 * offsets. They are two dancers: Chichi is the side's dancer, Sally its companion, and both have this id.
 *
 * One source for both sides: P1's copy is loaded at 801CC510 and P2's at 801D3B64. "ovl+" counts from there, and the
 * tools add the base of the copy they build. The bss (from ovl+0x42B0) is cleared by the loader.
 */
#ifndef CHICHI_SALLY_H
#define CHICHI_SALLY_H

#include "../character.h"
#include "../shared/ufo.h"

/* what the shared files ask for */
#define OWN(name) ChichiSally_##name
#define UFO_SFX(n) (0x1E00 + (n))
#define BEAM_TEX (&g_ChichiSallyTex[P2][1])
/* the same node as in the first routine: the executable calls one of them in one place and the other in another */
#define TREE_B_NEARER(number) \
    if ((number) == 4) \
        g_OrderingTable -= 16

#define SET_WHOLE(scale) ((scale).vx = 0x1000, (scale).vy = 0x1000)

#define CHICHI_SALLY 14
#define CHICHI 0
#define SALLY 1

extern TexRecord g_ChichiSallyTex[2][3]; /* 800541AC the executable's texture records for character 14, both sides */

typedef struct {                       /* the motion of a head, 8 bytes */
    s16 phase;                         /* +0x00 2048 = half a turn of the sine, one motion */
    s16 speed;                         /* +0x02 16 or 32 a frame */
    s16 code;                          /* +0x04 the event that started it, -1 = none */
    u8 state;                          /* +0x06 HEAD_... */
} Head;

/* Head.state */
#define HEAD_STILL 0
#define HEAD_MOVES 1
#define HEAD_HELD 2                    /* stays at the far end */
#define HEAD_STOPS 99                  /* moves on to the end of this motion */

typedef struct {                       /* a head's light, 4 bytes */
    s16 level;                         /* +0x00 0..128 */
    u8 on, was_on;                     /* +0x02 now and the frame before */
} Light;

/* ---- data (data.c) ---- */
extern RECT beam_picture;              /* ovl+0x3558 the beam in its texture page */
extern s16 beam_palette[14];           /* ovl+0x3560 the palette row of each frame */
extern VECTOR ufo_scale;               /* ovl+0x357C set again for each drawing */
extern SVECTOR light_place[2];         /* ovl+0x358C Chichi's and Sally's light, from their first node */

/* ---- bss ---- */
extern s16 beam_frame;                 /* ovl+0x42B0 0..13 */
extern s16 ufo_turn;                   /* ovl+0x42B2 the saucer spins */
extern s32 plate_depth;                /* ovl+0x42B4 */
extern s32 plate_p;                    /* ovl+0x42B8 */
extern s32 plate_flag;                 /* ovl+0x42BC */
extern s32 plate_tpage;                /* ovl+0x42C0 */
extern VECTOR plate_scale;             /* ovl+0x42D0 */
extern u8 chichi_sally_blinks;         /* ovl+0x42E0 1 = a blink runs */
extern u8 chichi_sally_blink_time;     /* ovl+0x42E1 its frames so far */
extern u8 chichi_sally_eye;            /* ovl+0x42E2 0 open, 1 half shut, 2 shut */
extern s16 ufo_missed;                 /* ovl+0x42E4 1 = the attack missed */
extern s16 ufo_on;                     /* ovl+0x42E6 1 = an attack runs */
extern UfoAttack ufo_attack;           /* ovl+0x42F0 */
extern Link beam[BEAM_LINKS];          /* ovl+0x4310 the beam hangs from the saucer like a chain */
extern SVECTOR beam_point[BEAM_LINKS]; /* ovl+0x4550 what is drawn of it: the saucer, then its links from 1 on */
extern Ufo ufo;                        /* ovl+0x45E0 */
extern Actor *attack_actors[4];        /* ovl+0x4600 attacker, its companion, target, its companion */
extern s16 ufo_power;                  /* ovl+0x4610 the attack's power when it was last judged */
extern Link plates[PLATES];            /* ovl+0x4620 the plates that trail the saucer */
extern MATRIX ufo_view;                /* ovl+0x4760 camera x the target's matrix */
extern s16 ufo_hum;                    /* ovl+0x4780 the sound slot of the beam's hum */
extern s16 ufo_judged;                 /* ovl+0x4782 1 = the hit has been decided */
extern s8 stage_told;                  /* ovl+0x4784 stage 11's answer, 0 = not yet */
extern Head heads[2];                  /* ovl+0x4790 Chichi's, Sally's */
extern Light lights[2];                /* ovl+0x47A0 */

/* ---- routines, in retail's order ---- */
void ChichiSally_GetActors(Actor *a, Actor **out); /* ovl+0x00A8 */
void ChichiSally_SwapActors(Actor **actors); /* ovl+0x0124 */
void ChichiSally_AttackReset(void); /* ovl+0x0148 */
void ChichiSally_AttackStart(Actor *a, u32 frames, int value); /* ovl+0x0198 */
void ChichiSally_AttackUpdate(Actor *a); /* ovl+0x0328 */
void ChichiSally_UfoUpdate(Actor *a); /* ovl+0x037C */
void ChichiSally_AttackJudge(Actor *a); /* ovl+0x1000 */
void ChichiSally_BeamReset(void); /* ovl+0x1224 */
void ChichiSally_BeamUpdate(Actor *a); /* ovl+0x1294 */
void ChichiSally_ChainInit(Link *link, SVECTOR *at, s16 count); /* ovl+0x14B0 */
void ChichiSally_ChainFollow(SVECTOR *at, Link *link); /* ovl+0x1554 */
void ChichiSally_BeamDraw(void); /* ovl+0x15EC */
void ChichiSally_LineDraw(SVECTOR *from, SVECTOR *to, int r0, int g0, int b0, int r1, int g1, int b1); /* ovl+0x18C0 */
void ChichiSally_UfoArrive(Actor *a); /* ovl+0x1A34 */
void ChichiSally_UfoCircleIn(Actor *a); /* ovl+0x1C08 */
void ChichiSally_UfoCircleOut(Actor *a); /* ovl+0x1E80 */
void ChichiSally_UfoDraw(Actor *a); /* ovl+0x20BC */
void ChichiSally_PlateDraw(Actor *a, Link *plate, s16 number); /* ovl+0x22C8 */
void ChichiSally_HeadReset(Actor *a);                    /* ovl+0x2610 */
void ChichiSally_HeadEvent(Actor *a, s16 code);          /* ovl+0x26A0 */
void ChichiSally_HeadsUpdate(Actor *a);                  /* ovl+0x2744 */
void ChichiSally_LightIfShown(Actor *a, s16 who);        /* ovl+0x27AC */
void ChichiSally_HeadUpdate(Actor *a, int who);          /* ovl+0x27F0 */
void ChichiSally_DrawLight(Actor *a, int which);         /* ovl+0x2A58 */
void ChichiSally_NodeMap(Actor *a);                      /* ovl+0x2E08 g_CharSetup[side][14] */
void ChichiSally_Event(Actor *a, unsigned code);         /* ovl+0x2EA8 g_ActorEventHandlers[side][14] */
void ChichiSally_AttackEvent(Actor *a, int value, int frames); /* ovl+0x2FCC g_CharAttackEventTable[side][14] */
void ChichiSally_Blink(Actor *a, int command);           /* ovl+0x2FF4 */
void ChichiSally_PrePose(Actor *a);                      /* ovl+0x3138 g_CharPrePoseTable[side][14] */
void ChichiSally_PostPose(Actor *a);                     /* ovl+0x3158 g_CharPostPoseTable[side][14] */
void ChichiSally_CompanionPost(Actor *a);                /* ovl+0x320C the executable calls it for the companion */
void ChichiSally_Setup(Actor *a);                        /* ovl+0x322C g_CharInit[side][14] */
/* ChichiSally_TreeWalkA(Node *n) is nested in the next one; ovl+0x3280 */
void ChichiSally_DrawTreeA(Node *root);                  /* ovl+0x33A4 the executable draws the model with it */
/* ChichiSally_TreeWalkB(Node *n) is nested in the next one; ovl+0x33EC */
void ChichiSally_DrawTreeB(Node *root);                  /* ovl+0x3510 */

#endif
