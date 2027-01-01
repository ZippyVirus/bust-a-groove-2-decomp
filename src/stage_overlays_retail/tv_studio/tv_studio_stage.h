/*
 * tv_studio_stage.h -- records, data and routines of the ending TV studio as a stage (stage 12, BUST2.BIN entry 245
 * item 0, 801DB1B8). Shared by tv_studio_stage.c, tv_studio_lights.c, tv_studio_audience.c and tv_studio_cone.c.
 * Retail reconstruction.
 */
#ifndef TV_STUDIO_STAGE_H
#define TV_STUDIO_STAGE_H

typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { u8 r, g, b, cd; } CVECTOR;
typedef struct { s16 x, y, w, h; } RECT;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;

typedef struct { SVECTOR a, b, c; } LightParam;
typedef struct { MATRIX matrix[3]; LightParam param[3]; CVECTOR colour[3]; } LightPreset;      /* 0xB4 bytes */

typedef struct { u32 count; SVECTOR *v; } StageMesh;     /* v: the corners, in quarter units */
typedef struct { u8 pad[0x8C]; StageMesh *mesh; u8 pad90[0x20]; } StageNode;     /* 0xB0 bytes */

typedef struct {                /* the head of the stage record, as far as this overlay uses it */
    u8 kind, pad1, nodeCount, pad3[0x0D];
    s16 *nodeBias;              /* +10 per node: how many entries nearer or farther it is sorted */
    u8 *nodeShown;              /* +14 per node: not 0 = drawn */
    u8 pad18[8];
    StageNode *node;            /* +20 */
    u8 pad24[4];
    MATRIX *object;             /* +28 per movable object: where it stands */
    u8 pad2C[0x30];
    MATRIX light;               /* +5C */
} StageRecordHead;

typedef struct {                /* one swinging angle: from low to high and back */
    s16 mode;                   /* 0 still, 1 swing, else turn with the frame count */
    s16 back;                   /* which way it goes now */
    s16 angle, step, end, start;        /* end: the limit while back is 0, start: the limit while it is 1 */
} Swing;

typedef struct {                /* 801E8EB4 */
    u8 crane, pad1[3];          /* 0 rest, 1 start, 2 rising, 3 put back */
    s32 craneRest;              /* the node's height before it rose */
    s16 audience;               /* 0 none, 1..3 the pose commands 2..4 choose */
    s16 dark;
    s16 lamps;
    s16 cones;                  /* 0 off, 1 or 2 which cone */
    CVECTOR *tint;
    s16 f14, f16, f18, pad1A;
    u8 bobRest[50], bobWait[50];        /* 50 people: frames between two steps of the bob, frames left */
    u8 person[50];                      /* which picture set */
    u8 bobDown[50];                     /* 0 stretching, 1 shrinking */
    s16 bob[50];                        /* 0..0x400, added to a height of 0xC00 */
    s16 ring[50];                       /* which of the rings the person stands on */
    union { Swing swing; s16 v[6]; } body[50], head[50];
} StudioState;

typedef struct {                /* a texture of the set as it lies in video memory, 0x30 bytes */
    u8 pad0[0x0E];
    u8 u, v;                    /* +0E its corner in the texture page */
    s16 w, h;
    u16 clut, tpage;            /* +14 */
    u8 pad18[8];
    s16 clutX, clutY;           /* +20 */
    u8 pad24[0x0C];
} SpriteRecord;

extern StageRecordHead *g_StageObject;  /* 8008A2C8 */
extern SpriteRecord g_StageSprites[];   /* 80055EA4 */
extern u8 g_BeatRunning;                /* 8005FBF6 */
extern s16 g_BeatFirst;                 /* 8005FBCC */
extern s16 g_BeatNow;                   /* 8005FBDA */
extern s32 g_FrameStep;                 /* 8006EE8C */

extern LightParam g_LightTargetParam[]; /* 80060710 */
extern MATRIX g_LightTargetMatrix[];    /* 80060758 */
extern s32 g_LightTimeA[];              /* 800607B8 */
extern s32 g_LightTimeB[];              /* 800607C8 */
extern CVECTOR g_LightTargetColour[];   /* 800607D8 */
extern s32 g_LightTimeC[];              /* 800607E8 */
extern s32 g_LightElapsedA[];           /* 800608A0 */
extern s32 g_LightElapsedB[];           /* 800608B0 */
extern s32 g_LightElapsedC[];           /* 800608D0 */

extern LightPreset g_StudioLightStart;  /* 801E7890 */
extern LightPreset g_StudioLightDance;  /* 801E7944 */
extern LightPreset g_StudioLightDark;   /* 801E79F8 */
extern LightPreset g_StudioLightShow[]; /* 801E7AAC */
extern CVECTOR g_StudioTintStart;       /* 801E7CC8 */
extern CVECTOR g_StudioTintDark;        /* 801E7CCC */
extern CVECTOR g_StudioTintShow[];      /* 801E7CD0 */
extern s8 g_StudioShow;                 /* 801E7CDC */
extern s16 g_StudioRingHeight[];        /* 801E7D6C */
extern s16 g_StudioRingRadius[];        /* 801E831C */
extern s16 g_StudioRingSeats[];         /* 801E8324: per person, how many stand on that ring */
extern s16 g_StudioSeat[];              /* 801E8388: per person, the place on the ring */
extern s16 g_SinTable[];                /* 8004F800: 4096 steps a turn, 4096 = 1.0; cosine from +0x400 */
extern volatile s32 g_FrameCount;                /* 8006EE78 */
extern StudioState g_Studio;            /* 801E8EB4 */
extern u8 g_CreditLines[];              /* 801E85D8 */
extern s32 g_CreditsTime;               /* 801E9514 */
extern s32 g_CreditsPhase;              /* 801E9518 */
extern s32 g_CreditsHold;               /* 801E951C */

extern int rand(void);                                                  /* 8004B5DC */
extern int MoveImage(RECT *rect, int x, int y);                         /* 800482F4 */
extern void Light_Update(void);                                         /* 80022D48 */
extern void Light_SetStageLights(CVECTOR *colour, MATRIX *matrix, LightParam *param);   /* 80023504 */
extern void Studio_AudiencePose1(void);                                 /* 801DE970 */
extern void Studio_AudiencePose2(void);                                 /* 801DEB24 */
extern void Studio_AudiencePose3(void);                                 /* 801DEBE8 */
extern void Studio_DrawLamps(void);                                     /* 801DE2A4 */
extern void Studio_DrawBulbs(void);                                     /* 801DE4D0 */
extern void Studio_DrawPerson(s32 person, SVECTOR *at, VECTOR *scale, s32 turn, SVECTOR *body, SVECTOR *head);   /* 801DECD8 */
extern void Studio_DrawCone(VECTOR *at, SVECTOR *turn, CVECTOR *colour, s32 size);      /* 801DF948 */
extern s32 Stage12_DrawCredits(void *lines, s32 left, s32 scroll);      /* 801E08C4 */

void Studio_SetLight(LightPreset *p, s32 elapsedB, s32 timeB, s32 elapsedA, s32 timeA, s32 elapsedC, s32 timeC);
void Studio_SetPalette(s16 row);

void Studio_ResetState(StudioState *st);
void Studio_ResetAudience(void);
void Studio_StepCrane(void);
void Studio_DrawAudienceFront(void);

/* ---- drawing: packets, the main program's data and routines ---- */
typedef struct { s16 vx, vy; } DVECTOR;
typedef struct {                /* a textured four-cornered piece, 10 words */
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
} POLY_FT4;
typedef struct {                /* shaded from corner to corner, 9 words */
    u32 tag;
    u8 r0, g0, b0, code; s16 x0, y0;
    u8 r1, g1, b1, pad1; s16 x1, y1;
    u8 r2, g2, b2, pad2; s16 x2, y2;
    u8 r3, g3, b3, pad3; s16 x3, y3;
} POLY_G4;
typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0, x1, y1, x2, y2; } POLY_F3;           /* 5 words */
typedef struct { u32 tag, code; } DR_TPAGE;                                                     /* 2 words */
typedef struct { u32 addr : 24, len : 8; } P_TAG;       /* the first word of every packet */

extern u8 *g_PrimNext;                  /* 80052E10 */
extern u32 *g_OrderingTable;            /* 8006EE88 */
extern MATRIX g_CameraView;             /* 8005E4D0 */
extern MATRIX g_IdentityMatrix;         /* 80052000 */

extern void CopyMatrix(MATRIX *to, MATRIX *from);                       /* 8001F0C8 */
extern MATRIX *RotMatrixZYX(SVECTOR *turn, MATRIX *m);                  /* 8001EEF8 */
extern MATRIX *RotMatrixY(s32 turn, MATRIX *m);                         /* 80046C8C */
extern MATRIX *Matrix_ScaleRows(MATRIX *m, VECTOR *scale);              /* 8001F1C4 */
extern MATRIX *CompMatrix(MATRIX *a, MATRIX *b, MATRIX *to);            /* 8004572C */
extern void SetRotMatrix(MATRIX *m);                                    /* 80045F4C */
extern void SetTransMatrix(MATRIX *m);                                  /* 80045FDC */
extern s32 RotTransPers(SVECTOR *v, s32 *sxy, s32 *p, s32 *flag);       /* 800460AC */
extern s32 RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, /* 8004619C */
                         s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *flag);
extern void RotTrans(SVECTOR *v, VECTOR *to, s32 *flag);                /* 8004613C */
extern s32 NormalClip(s32 sxy0, s32 sxy1, s32 sxy2);                    /* 8004616C */
extern void PointList_Project(SVECTOR *v, s32 *sxy, s32 *sz, s32 n);    /* 8001F278 */
extern void SetPolyFT4(void *p);                                        /* 8004AE6C */
extern void SetPolyG4(void *p);                                         /* 8004AE8C */
extern void SetPolyF3(void *p);                                         /* 8004ADCC */
extern void SetSemiTrans(void *p, s32 on);                              /* 8004AD9C */
extern void SetDrawTPage(DR_TPAGE *p, s32 dfe, s32 dtd, s32 tpage);     /* 8004AF6C */
extern void Sprite3D_DrawFT4(u8 r, u8 g, u8 b, SVECTOR *pos, /* 8002DDE4 */
     u8 u, u8 v, u16 clut, s32 w, s32 h, u16 tpage, s32 scale, s32 semi, u32 *ot);
extern void Studio_UnitFall(VECTOR *v);                                 /* 801DF85C */
extern void Studio_ClipToFloor(SVECTOR *from, SVECTOR *to);             /* 801DF8B8 */

/* PsyQ's libgpu.h: put packet p in front of the list at ot */
#define setaddr(p, a) (((P_TAG *)(p))->addr = (u32)(a))
#define getaddr(p) ((u32)((P_TAG *)(p))->addr)
#define addPrim(ot, p) (setaddr(p, getaddr(ot)), setaddr(ot, p))

#endif
