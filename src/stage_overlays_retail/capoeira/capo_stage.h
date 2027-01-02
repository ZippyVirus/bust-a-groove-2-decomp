/* capo_stage.h -- shared declarations of BAG2 Capoeira's stage overlay (BUST2.BIN entry 232 item 0: DBI_ body 0x7EB7
 * bytes at 801DB1B8). The stage record, the packets and the executable's routines are shared with Shorty's stage. */
#ifndef CAPO_STAGE_H
#define CAPO_STAGE_H

#include "../shorty/shorty_stage.h"
#include "../../character_overlays_retail/shared/copy_rotation.h"

typedef struct { u8 r, g, b, cd; } CVECTOR;          /* PsyQ */
typedef struct { s16 vx, vy; } DVECTOR;

/* three sums into a vector; the first store waits for all three */
#define VEC_ADD(type, v, x, y, z) VEC_SET(type, &(v), (v).vx + (x), (v).vy + (y), (v).vz + (z))
#define VEC_SUB(type, v, x, y, z) VEC_SET(type, &(v), (v).vx - (x), (v).vy - (y), (v).vz - (z))
#define addVector(a, b) (a)->vx += (b)->vx, (a)->vy += (b)->vy, (a)->vz += (b)->vz          /* PsyQ libgte.h */
#define MAT_PLACE(mat, x, y, z) { MATRIX *mat_ = (mat); mat_->t[0] = (x); mat_->t[1] = (y); mat_->t[2] = (z); }
#define MAT_MOVE(mat, x, y, z) MAT_PLACE(&(mat), (mat).t[0] + (x), (mat).t[1] + (y), (mat).t[2] + (z))

/* ---- PsyQ packets ------------------------------------------------------------------------------------------- */
typedef struct {                /* 0x20 bytes */
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
} POLY_FT3;
typedef struct {                /* 0x24 bytes */
    u32 tag;
    u8 r0, g0, b0, code; s16 x0, y0;
    u8 r1, g1, b1, p1; s16 x1, y1;
    u8 r2, g2, b2, p2; s16 x2, y2;
    u8 r3, g3, b3, p3; s16 x3, y3;
} POLY_G4;
typedef struct {                /* 0x34 bytes */
    u32 tag;
    u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut;
    u8 r1, g1, b1, p1; s16 x1, y1; u8 u1, v1; u16 tpage;
    u8 r2, g2, b2, p2; s16 x2, y2; u8 u2, v2; u16 pad2;
    u8 r3, g3, b3, p3; s16 x3, y3; u8 u3, v3; u16 pad3;
} POLY_GT4;
#define setRGB0(p, _r, _g, _b) (p)->r0 = (_r), (p)->g0 = (_g), (p)->b0 = (_b)
#define setRGB1(p, _r, _g, _b) (p)->r1 = (_r), (p)->g1 = (_g), (p)->b1 = (_b)
#define setRGB2(p, _r, _g, _b) (p)->r2 = (_r), (p)->g2 = (_g), (p)->b2 = (_b)
#define setRGB3(p, _r, _g, _b) (p)->r3 = (_r), (p)->g3 = (_g), (p)->b3 = (_b)
#define setRECT(r, _x, _y, _w, _h) (r)->x = (_x), (r)->y = (_y), (r)->w = (_w), (r)->h = (_h)
#define setUV3(p, _u0, _v0, _u1, _v1, _u2, _v2) \
    (p)->u0 = (_u0), (p)->v0 = (_v0), (p)->u1 = (_u1), (p)->v1 = (_v1), (p)->u2 = (_u2), (p)->v2 = (_v2)
#define setUV4(p, _u0, _v0, _u1, _v1, _u2, _v2, _u3, _v3) \
    setUV3(p, _u0, _v0, _u1, _v1, _u2, _v2), (p)->u3 = (_u3), (p)->v3 = (_v3)
#define setXY3(p, _x0, _y0, _x1, _y1, _x2, _y2) \
    (p)->x0 = (_x0), (p)->y0 = (_y0), (p)->x1 = (_x1), (p)->y1 = (_y1), (p)->x2 = (_x2), (p)->y2 = (_y2)
#define setXY4(p, _x0, _y0, _x1, _y1, _x2, _y2, _x3, _y3) \
    (p)->x0 = (_x0), (p)->y0 = (_y0), (p)->x1 = (_x1), (p)->y1 = (_y1), \
    (p)->x2 = (_x2), (p)->y2 = (_y2), (p)->x3 = (_x3), (p)->y3 = (_y3)

/* ---- moves along key frames --------------------------------------------------------------------------------- */
typedef struct {                /* 0x14 bytes */
    s32 kind;                   /* +0x00 see CapoMover_Step */
    s32 time;                   /* +0x04 the vblank it starts at */
    s32 end;                    /* +0x08 its last vblank, or its length */
    s16 x, y, z;                /* +0x0C */
    s16 shift;                  /* +0x12 a glide takes 1 << shift vblanks */
} CapoKey;
typedef struct {                /* 0x68 bytes */
    s32 time;                   /* +0x00 */
    s32 key;                    /* +0x04 the next key */
    MATRIX m;                   /* +0x08 the result */
    SVECTOR vel;                /* +0x28 */
    SVECTOR rot;                /* +0x30 */
    SVECTOR spin;               /* +0x38 */
    SVECTOR left;               /* +0x40 the way a glide still has to go */
    SVECTOR accel;              /* +0x48 */
    SVECTOR drag;               /* +0x50 */
    CapoKey *accelKey;          /* +0x58 the keys that still work, or g_CapoNoKey */
    CapoKey *glideKey;          /* +0x5C */
    CapoKey *dragKey;           /* +0x60 */
    CapoKey *spinKey;           /* +0x64 */
} CapoMover;
extern CapoKey g_CapoWalkKeys[];            /* 801E2980 from post to post */
extern CapoKey g_CapoHopKeys[];             /* 801E2B38 one step: up and down */
extern CapoKey g_CapoNoKey;                 /* 801E3070 all zero */

/* the animal on four legs that walks through the stage */
typedef struct {                /* 0xD4 bytes */
    CapoMover walk;             /* +0x00 */
    CapoMover hop;              /* +0x68 */
    s16 side;                   /* +0xD0 1 or -1: which legs are in front */
    s16 eyes;                   /* +0xD2 1 open */
} CapoWalker;
extern CapoWalker g_CapoWalker;             /* 801E3090 */

/* ---- state --------------------------------------------------------------------------------------------------- */
extern s32 g_CapoTick;                      /* 801E3084 counts pictures */
extern u32 g_CapoFlags;                     /* 801E3088 */
#define CAPO_WALKER    0x0001               /* the animal walks */
#define CAPO_TURN      0x0002               /* the stage turns */
#define CAPO_OPENING   0x0004               /* the walls open */
#define CAPO_CLOSING   0x0008               /* the walls close */
#define CAPO_OPEN      0x0010               /* the walls are open and not drawn */
#define CAPO_CLOSED    0x0020               /* the walls are closed */
#define CAPO_SKY       0x0040               /* the jungle outside; one of five views */
#define CAPO_TUNNEL    0x0100               /* the flight through the tunnel */
#define CAPO_APPROACH  0x0200               /* the visitor comes nearer in the tunnel */
#define CAPO_ARRIVED   0x0400               /* the visitor in front of the pictures */
#define CAPO_VIEWS     0x07C0
#define CAPO_METEOR    0x0800
#define CAPO_FLYERS    0x1000
#define CAPO_READY     0x4000               /* the first camera shot may come */
#define CAPO_SIDEWAYS  0x8000               /* the stage is turned a quarter, give or take 22 degrees */

/* the things this overlay builds once for each of the two display buffers */
typedef struct {                /* 0x1D40 bytes */
    POLY_FT3 centre[8];         /* +0x000 the floor's middle */
    SVECTOR floor[17][8];       /* +0x100 its points: [0][0] the middle, then 16 rings */
    SVECTOR tunnel[16][8];      /* +0x540 the tunnel's points, 16 rings */
    POLY_FT4 ring[16][8];       /* +0x940 the floor's rings */
} CapoBuffer;
extern CapoBuffer *g_CapoBuffers[2];        /* 801E3440 */
extern CapoBuffer *g_CapoBuffer;            /* 801E346C this picture's */

/* a wall segment */
typedef struct {                /* 0x70 bytes */
    SVECTOR pt[10];             /* +0x00 see CapoDoors_Init */
    SVECTOR normal[4];          /* +0x50 */
} CapoDoor;
extern CapoDoor g_CapoDoors[6];             /* 801E3170 */
typedef struct { s16 side, post, top, pad; } CapoDoorMove;   /* how far out each part is, 0..0x80 */
extern CapoDoorMove g_CapoDoorMoves[6];     /* 801E3410 */
extern SVECTOR g_CapoDoorNormals[4];        /* 801E2BB0 */
extern u8 g_CapoDoorsSeen[4];               /* 801E2BD0 per quarter turn of the camera: a bit per wall in view */

typedef struct {                /* 0x1C bytes */
    SVECTOR pos;                /* +0x00 */
    SVECTOR vel;                /* +0x08 */
    s16 unused10[2];
    s16 unused14;               /* +0x14 set to 0 */
    s16 state;                  /* +0x16 0 comes, 1 falls, 2 leaves */
    s32 time;                   /* +0x18 */
} CapoMeteor;
extern CapoMeteor g_CapoMeteor;             /* 801E3450 */
extern s32 (*g_CapoMeteorSteps[3])(void);   /* 801E2BD4 */

extern s32 g_CapoSkyTime;                   /* 801E3470 vblanks since the start */
extern s32 g_CapoAngle;                     /* 801E3474 how far the stage has turned */

typedef struct {                /* 0x18 bytes */
    SVECTOR pos;                /* +0x00 */
    SVECTOR vel;                /* +0x08 */
    SVECTOR *goal;              /* +0x10 a point of the tunnel */
    s8 frame;                   /* +0x14 */
    s8 state;                   /* +0x15 0 free, 1 flies along the tunnel, 2 flies a loop */
    s16 tick;                   /* +0x16 */
} CapoFlyer;
extern CapoFlyer g_CapoFlyers[8];           /* 801E3480 */
extern s16 g_CapoFlyerFrames[];             /* 801E2BE0 the order of its pictures */

extern s32 g_CapoGates[2];                  /* 801E3540 how far each gate is open, right and left */
extern SVECTOR g_CapoSway;                  /* 801E3548 taken off the visitor's place */
extern s32 g_CapoVisitorTime;               /* 801E3550 counts pictures */
extern s32 g_CapoBlinkTime;                 /* 801E3554 counts pictures */
extern s32 g_CapoHum;                       /* 801E3558 the sound slot of the hum, -1 = silent */
extern u16 g_CapoFaces[16];                 /* 801E3050 */

/* ---- the sky ------------------------------------------------------------------------------------------------ */
typedef struct { s32 u, v, w, h; s16 clut, pad; } CapoPicture;       /* 0x14 bytes */
extern CapoPicture g_CapoPictures[];        /* 801E2BF0 */
typedef struct {                /* 0x14 bytes; a list ends with picture 999 */
    s32 x, y;                   /* +0x00 x: 1,024 steps to a quarter turn; y: height */
    s32 w, h;                   /* +0x08 */
    s16 picture;                /* +0x10 */
    s16 pad;
} CapoSkyPiece;
extern CapoSkyPiece g_CapoSkyNear[];        /* 801E2CE0 */
extern CapoSkyPiece g_CapoSkyMiddle[];      /* 801E2D6C */
extern CapoSkyPiece g_CapoSkyFar[];         /* 801E2E84 */
extern CapoSkyPiece g_CapoSkyFarthest[];    /* 801E2F9C */

/* ---- lights ------------------------------------------------------------------------------------------------- */
typedef struct { SVECTOR a, b, c; } CapoLightParam; /* 0x18 bytes */
/* one preset is three lights; `light` being an array inside a structure decides the operand order of two additions */
typedef struct { CVECTOR light[3]; } CapoLightColours;
typedef struct { MATRIX light[3]; } CapoLightMatrices;
typedef struct { CapoLightParam light[3]; } CapoLightParams;
extern CapoLightColours *g_CapoLightColours[5];       /* 801E2B74 */
extern CapoLightMatrices *g_CapoLightMatrices[5];      /* 801E2B88 */
extern CapoLightParams *g_CapoLightParams[5];         /* 801E2B9C */
extern CVECTOR g_CapoColour0[3];            /* 801E262C */
extern MATRIX g_CapoMatrix0[3];             /* 801E2638 */
extern CapoLightParam g_CapoParam0[3];      /* 801E2698 */
extern CapoLightParam g_LightTargetParam[]; /* 80060710 */
extern MATRIX g_LightTargetMatrix[];        /* 80060758 */
extern s32 g_LightTimeA[];                  /* 800607B8 */
extern s32 g_LightTimeB[];                  /* 800607C8 */
extern CVECTOR g_LightTargetColour[];       /* 800607D8 */
extern s32 g_LightTimeC[];                  /* 800607E8 */
extern s32 g_LightElapsedA[];               /* 800608A0 */
extern s32 g_LightElapsedB[];               /* 800608B0 */
extern s32 g_LightElapsedC[];               /* 800608D0 */

/* ---- executable --------------------------------------------------------------------------------------------- */
extern TimSprite g_CapoSheets[7];           /* 80055BD4 the stage's texture sheets (TIM table rows) */
extern MATRIX g_CameraRot;                  /* 8005E500 the camera's rotation before its x row is widened */
extern SVECTOR g_CameraAngle;               /* 8005E530 vy: 4,096 to a turn */
extern VECTOR g_CameraPos;                  /* 8005E538 the camera's place */
extern s32 g_CameraShake;                   /* 8005E4C8 */
extern u8 g_StageEventCamBusy;              /* 8005E524 */
extern u8 g_SectionTurn;                    /* 8005FB4A */
extern s8 g_HypeLevel;                      /* 8005FB70 */
extern s32 g_PlayerCharacter[2];            /* 8005FB90 */
extern s8 g_HypeShotLevel;                  /* 8005FBBF */
extern u8 g_8005FBC4;                      /* 8005FBC4 */
extern s8 g_StageFeverCueKind;              /* 8005FC03 */
extern u8 g_StageFeverCue;                  /* 8005FC82 */
extern u8 g_HypeVoiceTick;                  /* 8005FC91 */
extern s8 g_HypeShotRequest;                /* 8005FC93 */
extern u8 g_8005FCA0;                      /* 8005FCA0 */
extern s32 g_FrameCounter;                  /* 8006EE78 */
extern u16 g_SfxSlots[24][4];               /* 8006EEE8 [slot]: [0] 0xFFFF = free, [3] the number of its sound */

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);                         /* 8004633C */
void SetColorMatrix(MATRIX *m);                                   /* 80045FAC */
void NormalColorCol(SVECTOR *n, CVECTOR *in, CVECTOR *out);       /* 80047ACC */
void RotTransSV(SVECTOR *v, SVECTOR *out, s32 *flag);             /* 80047BAC */
s32 VectorNormal(VECTOR *v, VECTOR *out);                         /* 8004540C */
s32 RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, /* 8004619C */
    s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *flag);
void *memset(void *p, s32 c, u32 n);                              /* 8004B5CC */
void AddPrim(void *ot, void *p);                                  /* 8004AD5C */
void SetPolyFT3(void *p);                                         /* 8004ADEC */
void SetPolyG4(void *p);                                          /* 8004AE8C */
void SetPolyGT4(void *p);                                         /* 8004AEAC */
s32 Sfx_PlayInSlot(s32 slot, s32 sound, s32 l, s32 r, s32 pitch); /* 8002D050 */
void Sfx_SetSlotVolume(s16 slot, s32 l, s32 r);                   /* 8002D3C0 */
void Sfx_StopVoice(s16 slot);                                     /* 8002D2DC */

/* ---- this overlay ------------------------------------------------------------------------------------------- */
s32 CapoMover_Reset(CapoMover *m);                                /* 801DB24C */
s32 CapoMover_Step(CapoMover *m, CapoKey *key);                   /* 801DB2C8 */
s32 CapoStage_EventCamera(void);                                  /* 801DC334 */
s32 CapoStage_Step(void);                                         /* 801DBCC8 */
s32 CapoWalker_Blink(void);                                       /* 801DC594 */
s32 CapoWalker_Step(void);                                        /* 801DC688 */
s32 CapoGate_Open(s32 *gate);                                     /* 801DCC38 */
s32 CapoGate_Close(s32 *gate);                                    /* 801DCC64 */
s32 CapoStage_SetLightPreset(s8 preset, s32 frames);              /* 801DCC8C */
s32 CapoGates_Draw(void);                                         /* 801DCE50 */
s32 CapoStage_Turn(s32 step);                                     /* 801DD75C */
s32 CapoDoors_Init(void);                                         /* 801DD9D4 */
s32 CapoDoors_Open(CapoDoorMove *move);                           /* 801DDE74 */
s32 CapoDoors_Close(CapoDoorMove *move);                          /* 801DDF9C */
s32 CapoDoor_Open(CapoDoorMove *move, u8 seen);                   /* 801DE0C8 */
s32 CapoDoor_Close(CapoDoorMove *move, u8 seen);                  /* 801DE1A0 */
s32 CapoDoor_DrawMoving(s16 i);                                   /* 801DE284 */
s32 CapoDoor_DrawClosed(s16 i);                                   /* 801DE970 */
s32 CapoVisitor_Twinkle(void);                                    /* 801DEE88 */
s32 CapoVisitor_SetFace(s8 eyes, s8 mouth);                       /* 801DEF5C */
s32 CapoTex_PulseLamps(void);                                     /* 801DF03C */
s32 CapoTex_PulseWalker(void);                                    /* 801DF0C8 */
s32 CapoMeteor_Step(void);                                        /* 801DF15C */
s32 CapoMeteor_Place(s16 x, s16 y, s16 z, s16 speed);             /* 801DF570 */
s32 CapoMeteor_Move(void);                                        /* 801DF5E8 */
s32 CapoFlyer_Add(s16 x, s16 y, s16 z, s16 point);                /* 801DF730 */
s32 CapoFlyers_Move(void);                                        /* 801DF844 */
s32 CapoFlyers_Draw(void);                                        /* 801DFA58 */
s32 CapoSky_Draw(s32 time);                                       /* 801DFB9C */
s32 CapoVisitor_Arrive(void);                                     /* 801E01B0 */
s32 CapoVisitor_Blink(void);                                      /* 801E04F4 */
s32 CapoVisitor_Approach(void);                                   /* 801E0558 */
s32 CapoBackdrop_Draw(s16 x, s16 y);                              /* 801E0714 */
s32 CapoTunnel_Draw(void);                                        /* 801E091C */
s32 CapoTunnel_DrawPiece(DVECTOR *a, DVECTOR *b, DVECTOR *c, DVECTOR *d, u8 shade);   /* 801E0B3C */
s32 CapoTunnel_Init(CapoBuffer *buffer);                          /* 801E0DB8 */
s32 CapoPrim_FT4(u8 r, u8 g, u8 b, s32 x0, s32 y0, s32 x1, s32 y1, /* 801E0FA0 */
    s32 x2, s32 y2, s32 x3, s32 y3, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 semi, u32 *ot);
s32 CapoPrim_G4(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2, u8 r3, u8 g3, u8 b3, /* 801E1150 */
    s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 x3, s32 y3, u32 *ot);
s32 CapoPrim_GT4(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2, u8 r3, u8 g3, u8 b3, /* 801E12E8 */
    s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 x3, s32 y3, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, u32 *ot);
s32 CapoQuad_FT4(u8 r, u8 g, u8 b, SVECTOR *p0, SVECTOR *p1, SVECTOR *p2, SVECTOR *p3, /* 801E1504 */
    u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 semi, s32 bias, u32 *ot);
void CapoSprite_Draw(u8 r, u8 g, u8 b, SVECTOR *pos, /* 801E1724 */
    u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, s32 semi, u32 *ot);
s32 CapoQuad_GT4(CVECTOR *c0, CVECTOR *c1, CVECTOR *c2, CVECTOR *c3, /* 801E196C */
    SVECTOR *p0, SVECTOR *p1, SVECTOR *p2, SVECTOR *p3,
    u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 semi, s32 bias, u32 *ot);
s32 CapoTex_Scroll(s32 x, s32 y, s32 w, s32 h, s32 step);         /* 801E1C18 */
s32 CapoFloor_Draw(void);                                         /* 801E1CD8 */
s32 CapoFloor_Init(CapoBuffer *buffer);                           /* 801E21CC */

#endif
