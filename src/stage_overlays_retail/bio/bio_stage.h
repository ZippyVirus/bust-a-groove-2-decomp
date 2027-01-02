/* bio_stage.h -- shared declarations of BAG2 Bi-O's stage overlay (BUST2.BIN entry 231 item 0: DBI_ body 0x7D57 bytes
 * at 801DB1B8). The stage record, the packets and the executable's routines are shared with Shorty's stage. */
#ifndef BIO_STAGE_H
#define BIO_STAGE_H

#include "../shorty/shorty_stage.h"
#include "../../character_overlays_retail/shared/copy_rotation.h"

typedef struct { u8 r, g, b, cd; } CVECTOR;          /* PsyQ */
typedef struct { s16 vx, vy; } DVECTOR;

/* a dancer's record as far as this overlay uses it */
typedef struct {
    u8 pad0000[0x14B8];
    VECTOR spot;                /* +0x14B8 where the dance brings the dancer back to */
    u8 pad14c8[0x10];
    s32 place[3];               /* +0x14D8 */
    u8 pad14e4[0x40];
    VECTOR start;               /* +0x1524 */
} BioDancer;
extern BioDancer *g_DancerObjects[4];       /* 80060E30 [side * 2 + (0 = dancer, 1 = companion)] */

extern TimSprite g_BioSheets[];             /* 800559F4 the stage's texture sheets (TIM table rows) */
extern ShortyRect g_BioFlameRects[4];       /* 801E2828 */
extern ShortyRect g_BioRects[];             /* 801E2848 */

/* one of the two people who stroll about behind the dancers */
typedef struct {                /* 0x20 bytes */
    SVECTOR pos;                /* +0x00 */
    SVECTOR vel;                /* +0x08 */
    SVECTOR push;               /* +0x10 added to the speed each frame, fades by 10 */
    s16 angle;                  /* +0x18 */
    s16 timer;                  /* +0x1A frames left in this state */
    s16 turns;                  /* +0x1C */
    s16 state;                  /* +0x1E 0 walks, 1 stands, 2 turns */
} BioWalker;
extern BioWalker g_BioWalkers[2];           /* 801E2F20 */

typedef struct {                /* 0x0C bytes: a flame */
    s16 frame;                  /* +0x00 picture, 0..3 */
    s16 tick;                   /* +0x02 */
    s16 r, g, b;                /* +0x04 */
    s16 phase;                  /* +0x0A of the flicker */
} BioFlame;
extern BioFlame g_BioFlames[10];            /* 801E3010 */

typedef struct { s32 angle; s16 speed, gain; } BioDoors;
extern BioDoors g_BioDoors;                 /* 801E3BD0 */

/* a beam of light: a flat piece that turns about its narrow end */
typedef struct {                /* 0x40 bytes */
    SVECTOR pos;                /* +0x00 */
    SVECTOR corner[4];          /* +0x08 two at the lamp, two at the far end */
    CVECTOR colour[4];          /* +0x28 (only the lamp's two are ever set) */
    SVECTOR rot;                /* +0x38 */
} BioBeam;
typedef struct {
    s32 angle;                  /* +0x00 */
    s16 unused04;
    s16 state;                  /* +0x06 0 opens, 1 open */
    BioBeam beam[3];            /* +0x08 */
} BioLid;
extern BioLid g_BioLid;                     /* 801E3BE0 */

typedef struct { s16 fall, speed, state; } BioDrop;
extern BioDrop g_BioDancerDrop;             /* 801E3CA8 the dancers fall through the open doors */

typedef struct {
    RECT rect;                  /* +0x00 */
    u8 colour[4];               /* +0x08 */
    s16 shade;                  /* +0x0C */
    s16 tick;                   /* +0x0E */
} BioFade;
extern BioFade g_BioFade;                   /* 801E4560 */

typedef struct {
    VECTOR scale;               /* +0x00 */
    s16 phase;                  /* +0x10 */
    s16 unused12;
    s16 beat;                   /* +0x14 */
} BioPulse;
extern BioPulse g_BioPulse;                 /* 801E4770 */

typedef struct {
    s32 time;                   /* +0x00 frames before the view changes */
    s16 result;                 /* +0x04 of the fade */
    s16 state;                  /* +0x06 0 fades out, 1 waits, 2 fades in, 3 over */
} BioFall;
extern BioFall g_BioFall;                   /* 801E3CB0 */

extern s16 g_BioScene;                      /* 801E2824 0 before the fall, 1 falling, 2 down below */
extern u8 g_BioBelow;                       /* 801E4A4C */

/* a piece of the sky; a list of them ends with picture 999 */
typedef struct {                /* 0x18 bytes */
    s32 x, y;                   /* +0x00 x: 1,024 steps to the turn; y: height above the horizon */
    s32 w, h;                   /* +0x08 */
    s16 picture;                /* +0x10 */
    s16 top, bottom;            /* +0x12 shades of the two edges */
    s16 semi;                   /* +0x16 */
} BioSkyPiece;
extern BioSkyPiece g_BioBolts[4];           /* 801E2C6C */
extern BioSkyPiece g_BioClouds[3];          /* 801E2CCC */
extern BioSkyPiece g_BioClouds0[2];         /* 801E2D14 the values to start from */
extern BioSkyPiece g_BioBolts0[3];          /* 801E2D5C */

typedef struct {
    s16 step[4];                /* +0x00 how far each palette has faded back after a flash */
    s16 tick;                   /* +0x08 */
    s16 state;                  /* +0x0A 0 sets the lights, 1 runs */
    s16 flash;                  /* +0x0C 1 starts a flash */
    s16 mask;                   /* +0x0E a flash comes when rand() & mask is 0 */
    s16 r, g, b;                /* +0x10 */
} BioStorm;
extern BioStorm g_BioStorm;                 /* 801E4570 */
extern s16 g_BioRaining;                    /* 801E4A38 */
extern s16 g_BioDusk;                       /* 801E4A42 the sky darkens */
extern s16 g_BioStormOn;                    /* 801E4A44 */

/* three plain stores */
#define SET_VECTOR(v, x, y, z) (v).vx = (x), (v).vy = (y), (v).vz = (z)

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code; s16 x0, y0;
    u8 r1, g1, b1, p1; s16 x1, y1;
    u8 r2, g2, b2, p2; s16 x2, y2;
    u8 r3, g3, b3, p3; s16 x3, y3;
} POLY_G4;
typedef struct { u32 tag, code[1]; } DR_TPAGE;
u16 GetTPage(s32 mode, s32 blend, s32 x, s32 y);                  /* 8004ACFC */
void SetDrawTPage(DR_TPAGE *p, s32 dfe, s32 dtd, s32 tpage);      /* 8004AF6C */
void SetPolyG4(POLY_G4 *p);                                       /* 8004AE8C */
MATRIX *RotMatrixYXZ(SVECTOR *r, MATRIX *m);                      /* 8004725C */
void Tile_AddRect(RECT *rect, void *rgb, u32 *ot);                /* 8002E96C */

/* copy one palette (16 colours) from a row of a sheet's palettes to a row of another's */
#define COPY_CLUT(from, row, to, row2) { \
    r.x = (from)->clut_rect.x; \
    r.y = (from)->clut_rect.y + row; \
    r.w = 16; \
    r.h = 1; \
    MoveImage(&r, (to)->clut_rect.x, (to)->clut_rect.y + row2); }
/* the same with the source row given as a fixed row plus a step */
#define COPY_CLUT_STEP(from, row, step, to, row2) { \
    s32 row_ = (row); \
    COPY_CLUT(from, row_ + step, to, row2) }

s32 BioStage_ResetBias(void);                                     /* 801E0018 */
void BioWalkers_Init(void);                                       /* 801DBA18 */
void BioWalkers_Step(StageRecordHead *stage);                     /* 801DBB6C */
void BioDoors_Init(void);                                         /* 801DC004 */
s32 BioDoors_Open(void);                                          /* 801DC0E4 */
void BioPulse_Init(void);                                         /* 801DC1D0 */
void BioPulse_Step(void);                                         /* 801DC1FC */
void BioLid_Init(void);                                           /* 801DC320 */
void BioLid_Step(void);                                           /* 801DC3A4 */
void BioFlames_Init(void);                                        /* 801DC7F4 */
void BioFlames_Draw(void);                                        /* 801DC8CC */
void BioWaves_Init(void);                                         /* 801DCB98 */
void BioWaves_Step(void);                                         /* 801DCF1C */
void BioRain_Init(s16 i);                                         /* 801DD860 */
void BioRain_Step(void);                                          /* 801DDA04 */
void BioTex_Scroll(TimSprite *sheet, s32 x, s32 y, s32 w, s32 h, s32 n, s32 a, s32 b, s32 dir); /* 801DDCB4 */
void BioFade_Init(void);                                          /* 801DDEC8 */
s32 BioFade_Step(s8 way);                                         /* 801DDF08 */
void BioTex_Cycle(void);                                          /* 801DE03C */
void BioBeam_Draw(BioBeam *beam, u32 *ot);                        /* 801DE4D8 */
void BioSprite_DrawCam(u8 r, u8 g, u8 b, SVECTOR *pos, /* 801DE784 */
     u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, s32 semi, u32 *ot);
s32 BioFall_Step(void);                                           /* 801DE9F4 */
void BioCurtains_Init(void);                                      /* 801DEB44 */
void BioCurtains_Step(void);                                      /* 801DECEC */
void BioBanners_Init(void);                                       /* 801DF1F0 */
void BioBanners_Step(void);                                       /* 801DF444 */
void BioSky_Init(void);                                       /* 801DF7D4 */
void BioStage_ShowNodes(s16 below);                               /* 801DB7C4 */
void BioWave_Divide(SVECTOR *corner, SVECTOR *out, s16 nx, s16 ny);       /* 801DD094 */
void BioSky_Step(void);                                          /* 801DF8A4 */
void BioSprite_DrawFlip(u8 r, u8 g, u8 b, SVECTOR *pos, /* 801E0118 */
     u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, s32 semi, u32 *ot, s16 flip);
void BioStage_SetLightPreset(s8 preset, s32 frames);              /* 801E03B4 */
void BioStorm_Init(void);                                          /* 801E0574 */
void BioStorm_Step(void);                                          /* 801E07F0 */
void BioDrips_Init(void);                                          /* 801E0AD8 */
void BioDrips_Add(s8 from);                                      /* 801E0B30 */
void BioDrips_Step(void);                                          /* 801E0CB0 */
void BioGhosts_Init(void);                                          /* 801E0E4C */
void BioGhosts_Step(void);                                        /* 801E0F88 */
void BioStage_EventCamera(void);                                          /* 801E1218 */
void BioSpirits_Init(void);                                          /* 801E133C */
void BioSpirits_Step(void);                                          /* 801E1464 */
void BioFloor_Draw(void);                                          /* 801E1F00 */

#endif
