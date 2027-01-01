/*
 * capoeira.h -- Capoeira's overlay (character id 10): its types, its variables and its routines, with their offsets.
 *
 * One source for both sides: P1's copy is loaded at 801CC510 and P2's at 801D3B64. "ovl+" counts from there, and the
 * tools add the base of the copy they build. The bss (from ovl+0x39A4) is cleared by the loader.
 */
#ifndef CAPOEIRA_H
#define CAPOEIRA_H

#include "../character.h"
#include "../shared/ufo.h"

/* what the shared files ask for */
#define OWN(name) Capoeira_##name
#define UFO_SFX(n) (0x1A00 + (n))
#define BEAM_TEX (&g_CapoeiraTex[P2][1])

#define SET_WHOLE(scale) ((scale).vy = 0x1000, (scale).vx = 0x1000)

#define CAPOEIRA 10

extern TexRecord g_CapoeiraTex[2][3];  /* 80053CCC the executable's texture records for character 10, both sides */

/* ---- data (data.c) ---- */
extern RECT beam_picture;              /* ovl+0x2D60 the beam in its texture page */
extern s16 beam_palette[14];           /* ovl+0x2D68 the palette row of each frame */
extern VECTOR ufo_scale;               /* ovl+0x2D84 set again for each drawing */

/* ---- bss ---- */
extern s16 beam_frame;                 /* ovl+0x39A4 0..13 */
extern s16 ufo_turn;                   /* ovl+0x39A6 the saucer spins */
extern s32 plate_depth;                /* ovl+0x39A8 */
extern s32 plate_p;                    /* ovl+0x39AC */
extern s32 plate_flag;                 /* ovl+0x39B0 */
extern s32 plate_tpage;                /* ovl+0x39B4 */
extern VECTOR plate_scale;             /* ovl+0x39C4 */
extern s16 ufo_missed;                 /* ovl+0x39D4 1 = the attack missed */
extern s16 ufo_on;                     /* ovl+0x39D6 1 = an attack runs */
extern UfoAttack ufo_attack;           /* ovl+0x39E4 */
extern Link beam[BEAM_LINKS];          /* ovl+0x3A04 the beam hangs from the saucer like a chain */
extern SVECTOR beam_point[BEAM_LINKS]; /* ovl+0x3C44 what is drawn of it: the saucer, then its links from 1 on */
extern Ufo ufo;                        /* ovl+0x3CD4 */
extern Actor *attack_actors[4];        /* ovl+0x3CF4 attacker, its companion, target, its companion */
extern s16 ufo_power;                  /* ovl+0x3D04 the attack's power when it was last judged */
extern Link plates[PLATES];            /* ovl+0x3D14 the plates that trail the saucer */
extern MATRIX ufo_view;                /* ovl+0x3E54 camera x the target's matrix */
extern s16 ufo_hum;                    /* ovl+0x3E74 the sound slot of the beam's hum */
extern s16 ufo_judged;                 /* ovl+0x3E76 1 = the hit has been decided */
extern s8 stage_told;                  /* ovl+0x3E78 stage 11's answer, 0 = not yet */
extern u8 capoeira_flashes;            /* ovl+0x3E79 1 = his palette flashes */
extern u16 capoeira_palette[16];       /* ovl+0x3E84 */
extern s8 capoeira_rgb[3];             /* ovl+0x3EA4 its one colour, 5 bits each */
/* the nodes that draw his hands now; the executable reads them (Actor_RequestClip) */
extern u8 capoeira_hand_a;             /* ovl+0x3EA7 */
extern u8 capoeira_hand_b;             /* ovl+0x3EA8 */

/* ---- routines, in retail's order ---- */
void Capoeira_GetActors(Actor *a, Actor **out);          /* ovl+0x0064 */
void Capoeira_SwapActors(Actor **actors);                /* ovl+0x00E0 */
void Capoeira_AttackReset(void);                         /* ovl+0x0104 */
void Capoeira_AttackStart(Actor *a, u32 frames, int value); /* ovl+0x0154 */
void Capoeira_AttackUpdate(Actor *a);                    /* ovl+0x02E4 */
void Capoeira_UfoUpdate(Actor *a);                       /* ovl+0x0338 */
void Capoeira_AttackJudge(Actor *a);                     /* ovl+0x0FBC */
void Capoeira_BeamReset(void);                           /* ovl+0x11E0 */
void Capoeira_BeamUpdate(Actor *a);                      /* ovl+0x1250 */
void Capoeira_ChainInit(Link *link, SVECTOR *at, s16 count); /* ovl+0x146C */
void Capoeira_ChainFollow(SVECTOR *at, Link *link);      /* ovl+0x1510 */
void Capoeira_BeamDraw(void);                            /* ovl+0x15A8 */
void Capoeira_LineDraw(SVECTOR *from, SVECTOR *to, int r0, int g0, int b0, int r1, int g1, int b1); /* ovl+0x187C */
void Capoeira_UfoArrive(Actor *a);                       /* ovl+0x19F0 */
void Capoeira_UfoCircleIn(Actor *a);                     /* ovl+0x1BC4 */
void Capoeira_UfoCircleOut(Actor *a);                    /* ovl+0x1E3C */
void Capoeira_UfoDraw(Actor *a);                         /* ovl+0x2078 */
void Capoeira_PlateDraw(Actor *a, Link *plate, s16 number); /* ovl+0x2284 */
void Capoeira_FlashOff(Actor *a);                        /* ovl+0x25CC */
void Capoeira_PaletteEvent(Actor *a, int code);          /* ovl+0x25D8 */
void Capoeira_PaletteCycle(Actor *a);                    /* ovl+0x2708 */
void Capoeira_NodeMap(Actor *a);                         /* ovl+0x283C g_CharSetup[side][10] */
void Capoeira_Event(Actor *a, unsigned code);            /* ovl+0x294C g_ActorEventHandlers[side][10] */
void Capoeira_AttackEvent(Actor *a, int value, int frames); /* ovl+0x2B54 g_CharAttackEventTable[side][10] */
void Capoeira_PrePose(Actor *a);                         /* ovl+0x2B7C g_CharPrePoseTable[side][10] */
void Capoeira_PostPose(Actor *a);                        /* ovl+0x2B9C g_CharPostPoseTable[side][10] */
void Capoeira_Setup(Actor *a);                           /* ovl+0x2BBC g_CharInit[side][10] */

#endif
