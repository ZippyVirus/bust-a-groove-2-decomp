/*
 * story_effects.h -- the one-off effects of a story ending, as the winners whose routines lie in the ending TV studio's
 * overlay use them (BUST2.BIN entry 245 item 0, 801DB1B8): Comet, Hiro, Kelly, Pander and Shorty. Shared by story_comet.c,
 * story_hiro.c, story_kelly.c, story_pander.c and story_shorty.c. Retail reconstruction.
 *
 * The endings overlay calls a winner's handler with each event of the script (g_EndingHandler 80099900, by character id).
 * The handler sets requests in g_StoryEffects, and the winner's frame routine carries them out. No call of a frame routine
 * and no pointer to one was found in the executable, the endings overlay or BUST2.BIN, so that they run once a frame is
 * taken from what they do (Likely).
 */
#ifndef STORY_EFFECTS_H
#define STORY_EFFECTS_H

typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;

typedef struct StoryNode {      /* a part of a model, 0xB0 bytes */
    u8 pad00[0x2C];
    MATRIX world;               /* +2C */
    u8 pad4C[0x4C];
    struct StoryNode *child;    /* +98: what the part holds */
    u8 pad9C[0x14];
} StoryNode;

typedef struct {                /* a dancer, as far as this code uses it */
    u8 active;
    u8 pad001[0x27];
    StoryNode *nodes;           /* +28 */
    u8 pad02C[0x7E4];
    VECTOR pos;                 /* +810 */
    u8 pad820[0xC84];
    MATRIX root;                /* +14A4 */
    u8 pad14C4[0x20];
    VECTOR scale;               /* +14E4 */
    u8 pad14F4[0x20];
    VECTOR scaleBase;           /* +1514 */
} StoryActor;

typedef struct {                /* plays the clips of a dancer, 0x4C bytes */
    StoryActor *actor;
    u8 pad04[0x24];
    s32 origin[3];              /* +28 */
    u8 pad34[4];
    s32 value38;                /* meaning Unknown */
    u8 pad3C[0x10];
} StoryController;

typedef struct {                /* a texture as it lies in video memory */
    u8 pad00[0x0E];
    u8 u, v;                    /* +0E its corner in the texture page */
    s16 w, h;
    u16 clut, tpage;            /* +14 */
} StorySheet;

typedef struct { u8 u, v; s16 w, h; } StoryRect;
typedef struct { s16 x, y, z; } StoryPoint;

typedef struct {                /* moves up and down, for Ending_Wave */
    s16 angle;
    s16 speed;
    s16 height;
    s16 turn;                   /* -1 or 1: the wave has just passed one of its ends (Likely) */
} StoryWave;

typedef struct {                /* one thing in the scene, 0x74 bytes */
    u8 kind;
    u8 step;                    /* 0 set it up, 1 falling, 2 bouncing away */
    u8 f02, f03;                /* for Ending_PropMove: f03 gets the strength of the bounce (Likely) */
    s16 direction;              /* 1 down, -1 up */
    s16 shown;
    u8 pad08[2];
    u16 index;
    u16 time;
    u16 delay;                  /* frames until it starts */
    StoryWave wave;             /* +10 */
    VECTOR scale;               /* +18: 0x1000 = 1.0 */
    SVECTOR pos;                /* +28 */
    StoryNode *node;            /* +30: the part of a dancer it belongs to */
    MATRIX matrix;              /* +34 */
    SVECTOR reach;              /* +54: `offset`, turned like the part */
    SVECTOR offset;             /* +5C */
    u8 f64;
    s8 back;                    /* the pictures run backwards now */
    u8 f66;
    s8 picture;                 /* +67 */
    u8 pad68[4];
    void *f6C, *f70;
} StoryProp;

typedef struct {                /* 8009A338; 0 = request not made */
    u8 flags;
    u8 second;                  /* +1 and +4: effects of the winner's own */
    u8 f02;
    u8 fall;                    /* +3: the thing that falls on the host */
    u8 own;
    u8 f05;
    s16 f06;
    u16 frames;
    u16 time;                   /* +0A: of the winner's own effect */
    StorySheet *sheet;          /* +0C */
    StoryRect *rect;            /* +10 */
    u8 pad14[0x0C];
    StoryProp prop[16];         /* +20 */
} StoryEffects;

enum { WINNER, HOST };
#define HEAD 12                 /* the part the things fall on */

extern StoryEffects g_StoryEffects;             /* 8009A338 */
extern StoryActor *g_EndingActors[2][2];        /* 80060E30: winner and host, each with a companion */
extern StoryNode *g_EndingModels;               /* 80060E28: the things, one part each */
extern StoryController g_ActorControllers[2][2];        /* 80060CC8 */
extern u32 *g_OrderingTable;                    /* 8006EE88 */
extern s16 g_SinTable[];                        /* 8004F800: 4096 steps a turn, 4096 = 1.0 */
extern s16 g_XaTrackPlaying;                    /* 8008A350: -1 = none */
extern u16 g_MusicVolume;                       /* 80080BA0 */
extern u8 g_EndingHostHand;                     /* 801D9341: the number of the host's hand */

extern void Ending_ObjectInit(StoryEffects *s);                         /* 80090980 */
extern void Ending_PropEnd(StoryProp *p);                               /* 80090A08 */
extern void Ending_PropMove(StoryProp *p);                              /* 80090A64 */
extern s32 Ending_Wave(StoryWave *w, s32 end);                          /* 80090B3C */
extern void Object_BuildMatrices(StoryNode *node, MATRIX *m, VECTOR *scale);    /* 80013430 */
extern void ModelNode_DrawIfInFront(StoryNode *node);                   /* 80029D84 */
extern MATRIX *RotMatrixZYX(SVECTOR *turn, MATRIX *m);                  /* 8001EEF8 */
extern MATRIX *RotMatrixX(s32 turn, MATRIX *m);                         /* 80046AEC */
extern MATRIX *RotMatrixZ(s32 turn, MATRIX *m);                         /* 80046E2C */
extern SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v, SVECTOR *to);      /* 80045D7C */
extern MATRIX *ScaleMatrix(MATRIX *m, VECTOR *scale);                   /* 80045E0C */
extern int Sfx_Play(int id, int left, int right, int pitch);            /* 8002D230 */
extern void Sound_SetMixLevel(s32 left, s32 right);                     /* 8002D574 */
extern void Sprite3D_DrawFT4Base(u8 r, u8 g, u8 b, SVECTOR *pos,        /* 8002E2E4 */
     u8 u, u8 v, u16 clut, s32 w, s32 h, u16 tpage, s32 scale, s32 semi, u32 *ot);

void StoryComet_DrawFall(StoryProp *p);                                 /* 801DC21C */
void StoryComet_DrawSprite(StoryProp *p);                               /* 801DC508 */
void StoryHiro_DrawFall(StoryProp *p);                                  /* 801DC884 */
void StoryKelly_DrawFall(StoryProp *p);                                 /* 801DCBC0 */
void StoryShorty_DrawFall(StoryProp *p);                                /* 801DD004 */
void StoryShorty_HoldCompanion(StoryProp *p);                           /* 801DD210 */
void StoryShorty_DrawSprite(StoryProp *p);                              /* 801DD6F0 */

#endif
