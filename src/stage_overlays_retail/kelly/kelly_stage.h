/* kelly_stage.h -- shared declarations of BAG2 Kelly's stage overlay, the city street (stage kind 4; BUST2.BIN entry 236
 * item 0, at 801DB1B8). The stage record, the packets and the executable's routines are shared with Shorty's stage; the
 * mover, the steps of an effect and the sparks are built like those of Tsutomu's stage. */
#ifndef KELLY_STAGE_H
#define KELLY_STAGE_H

#include "../shorty/shorty_stage.h"
#include "../../character_overlays_retail/shared/copy_rotation.h"

typedef struct { u8 r, g, b, cd; } CVECTOR;          /* PsyQ */
typedef struct { s16 vx, vy; } DVECTOR;
typedef struct { SVECTOR a, b, c; } LightParam;

extern u32 g_MatchFrameCount;               /* 8006EE80 */
extern s8 g_HypeLevel;                      /* 8005FB70 */
extern TimSprite g_KellySheets[];           /* 800550F4 the stage's texture sheets (TIM table rows) */

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);                         /* 8004633C */
s32 SquareRoot0(s32 v);                                           /* 800452DC */
void RotTransSV(SVECTOR *in, SVECTOR *out, s32 *flag);            /* 80047BAC */
void *memset(void *p, s32 value, s32 bytes);                      /* 8004B5CC */
s32 RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, /* 8004619C */
                  s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *flag);
void Sprite3D_DrawFT4Rotated(u8 r, u8 g, u8 b, SVECTOR *pos, /* 8002E580 */
     u8 u, u8 v, u16 clut, s32 w, s32 h, u16 tpage, s32 scale, u16 angle, s32 semi, u32 *ot);

/* This stage's vector macros end in VEC_SET: sums are formed from the vector itself and stored through its address. */
#define VEC_ADD(type, v, x, y, z) VEC_SET(type, &(v), (v).vx + (x), (v).vy + (y), (v).vz + (z))
#define VEC_SUB(type, v, x, y, z) VEC_SET(type, &(v), (v).vx - (x), (v).vy - (y), (v).vz - (z))
#define MAT_PLACE(mat, x, y, z) { MATRIX *mat_ = (mat); mat_->t[0] = (x); mat_->t[1] = (y); mat_->t[2] = (z); }
#define MAT_MOVE(mat, x, y, z) MAT_PLACE(&(mat), (mat).t[0] + (x), (mat).t[1] + (y), (mat).t[2] + (z))

#define LOCATORS 16             /* the locator node: its vertices are the points the effects are placed at */

/* a command of a script that moves an object (kelly_mover.c) */
typedef struct {                /* 0x14 bytes */
    s32 op;                     /* +0x00 */
    s32 time;                   /* +0x04 the picture it starts in */
    s32 length;                 /* +0x08 pictures */
    SVECTOR v;                  /* +0x0C pad: a duration as a power of two */
} KellyCommand;

/* the state of the thing a script moves */
typedef struct {                /* 0x68 bytes */
    s32 time;                   /* +0x00 */
    s32 next;                   /* +0x04 the command that comes next */
    MATRIX m;                   /* +0x08 its rotation and place */
    SVECTOR vel;                /* +0x28 */
    SVECTOR rot;                /* +0x30 */
    SVECTOR spin;               /* +0x38 */
    SVECTOR way;                /* +0x40 what is left of a glide */
    SVECTOR force;              /* +0x48 */
    SVECTOR drag;               /* +0x50 */
    KellyCommand *forceBy;      /* +0x58 the commands that are still at work, or the empty one */
    KellyCommand *glideBy;      /* +0x5C */
    KellyCommand *dragBy;       /* +0x60 */
    KellyCommand *spinBy;       /* +0x64 */
} KellyMover;

/* a spark; its age / 2 chooses the picture (g_KellySparkRects) */
typedef struct {                /* 0x18 bytes */
    SVECTOR pos, vel;
    s16 age;                    /* +0x10 */
    s16 semi;                   /* +0x12 how it mixes with what is behind it, as in Sprite3D_Draw */
    s16 on;                     /* +0x14 */
    s16 unused16;
} KellySpark;

/* a light that swells and fades: brightness = base * (1 + cos(phase)) */
typedef struct {                /* 0x14 bytes */
    SVECTOR pos;                /* +0x00 */
    s16 phase;                  /* +0x08 */
    s16 speed;                  /* +0x0A added to the phase each vblank */
    s16 size;                   /* +0x0C */
    u8 rgb[3];                  /* +0x0E this picture's colour */
    u8 base[3];                 /* +0x11 */
} KellyGlow;

typedef struct {                /* 0x1C bytes: a lit sign between two locators */
    SVECTOR pos;                /* +0x00 its middle */
    SVECTOR end;                /* +0x08 the second locator */
    s16 phase;                  /* +0x10 */
    s16 w, h;                   /* +0x12 */
    u8 rgb[3];                  /* +0x16 */
    u8 base[3];                 /* +0x19 */
} KellySign;

/* a point of the path that runs round the stage (kelly_path.c) */
typedef struct KellyPathPoint { /* 0x1C bytes */
    s32 length;                 /* +0x00 to the next point */
    s16 angle;                  /* +0x04 of the way there */
    s16 pad06;
    s32 start;                  /* +0x08 the lengths before it */
    SVECTOR pos;                /* +0x0C */
    struct KellyPathPoint *before, *behind;     /* +0x14 */
} KellyPathPoint;

extern KellyPathPoint g_KellyPath[19];      /* 801E7114 */
extern KellyCommand g_KellyNoCommand;       /* 801E6F74 */
extern u32 g_KellyFlags;                    /* 801E6970 which effects run (KS_*) */
extern KellySpark g_KellySparks[64];        /* 801E7C74 */
extern KellyGlow g_KellyGlows[8];           /* 801E7074 */
extern KellySign g_KellySigns[8];           /* 801E6F94 */

s32 KellyMover_Init(KellyMover *a);                               /* 801DB708 */
s32 KellyMover_Run(KellyMover *a, KellyCommand *c);               /* 801DB784 */
SVECTOR *KellyStage_Aim(SVECTOR *out, SVECTOR *from, SVECTOR *to);        /* 801E5D90 */
s32 KellySpark_Add(SVECTOR *pos, s32 vx, s32 vy, s32 vz, s8 semi);        /* 801E51E4 */
s32 KellySparks_Draw(void);                                       /* 801E527C */
s32 KellyGlows_Init(void);                                        /* 801DC638 */
s32 KellyGlows_Draw(void);                                        /* 801DC7C4 */
s32 KellySigns_Init(void);                                        /* 801DC940 */
s32 KellySigns_Draw(void);                                        /* 801DCB90 */
void KellyFloor_Draw(void);                                       /* 801DB3E4 */
u8 *KellyFloor_Init(u8 *arena);                                   /* 801E6254 */
s32 KellyFloor_DrawFar(void);                                     /* 801E5E2C */
void KellySprite_Draw(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, /* 801DE7A8 */
                      s32 xscale, s32 yscale, s32 semi, s32 bias, u32 *ot);
s32 KellyWall_Draw(u8 r, u8 g, u8 b, SVECTOR *from, SVECTOR *to, u8 u, u8 v, u16 clut, s16 uw, s16 vh, u16 tpage, /* 801E5620 */
                   s32 semi, s32 bias, u32 *ot);
s32 KellyPanel_Draw(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 uw, s16 vh, u16 tpage, /* 801E588C */
                    s32 w, s32 h, s32 semi, s32 bias, u32 *ot);
void KellySprite_DrawH(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, /* 801E5AF8 */
                       s32 scale, s32 semi, s32 bias, u32 *ot);

#endif
