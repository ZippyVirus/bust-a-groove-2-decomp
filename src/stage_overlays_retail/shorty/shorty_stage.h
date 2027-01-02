/* shorty_stage.h -- shared declarations of the readable C of BAG2 Shorty's stage overlay (stage kind 5; BUST2.BIN
 * entry 242 item 0: DBI_ body 0x91AB bytes at 801DB1B8, BSS 0x2476 bytes to 801E67D9; body sha256 07279604..8800). */
#ifndef SHORTY_STAGE_H
#define SHORTY_STAGE_H

typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;

typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;            /* PsyQ, 0x20 bytes */
typedef struct { s16 x, y, w, h; } RECT;

/* a TIM table row (0x30 bytes), as in main_executable_retail/tim_table_load.c */
typedef struct {
    char *name;
    s16 compressed;             /* +0x04 */
    s16 clut_x, clut_y;         /* +0x06 */
    s16 pixel_x, pixel_y;       /* +0x0A */
    u8 u, v;                    /* +0x0E texture-page origin */
    s16 w, h;                   /* +0x10 */
    u16 clut, tpage;            /* +0x14 */
    void *clut_data, *pixel_data;
    RECT clut_rect, pixel_rect; /* +0x20, +0x28 where the blocks went in VRAM */
} TimSprite;

typedef struct { s16 u, v, w, h; } ShortyRect;      /* a sprite rectangle inside a sheet */

/* PsyQ POLY_FT4 (0x28 bytes) */
typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
} POLY_FT4;

typedef struct {
    SVECTOR pt[2][32];          /* +0x000 the two rows */
    s16 shade[2][32];           /* +0x200 */
    s16 phase[32];              /* +0x280 */
} ShortyTrail;
extern ShortyTrail g_ShortyTrail;       /* 801E4AD4 the floor trail */

typedef struct {                /* 801E4F34, 0x60 bytes: a hinged two-quad panel */
    SVECTOR pos;                /* +0x00 */
    SVECTOR upper[2];           /* +0x08 the swinging pair */
    SVECTOR lower[4];           /* +0x18 (lower[0].vy is the hinge height) */
    SVECTOR rot;                /* +0x38 */
    SVECTOR swing;              /* +0x40 */
    VECTOR scale;               /* +0x48 */
    s16 phase;                  /* +0x58 */
    u8 pad5a[6];
} ShortyPanel;
extern ShortyPanel g_ShortyPanels[14];  /* 801E4F34 */

typedef struct {                /* 801E4394, a sprite of the flock, 0x38 bytes */
    POLY_FT4 *prim;             /* +0x00 this frame's packet (read by the next sprite) */
    SVECTOR base;               /* +0x04 start position */
    SVECTOR pos;                /* +0x0C */
    SVECTOR vel;                /* +0x14 */
    VECTOR scale;               /* +0x1C */
    SVECTOR rot;                /* +0x2C (vx is the y rotation) */
    s16 timer;                  /* +0x34 delay before the flight */
    s16 state;                  /* +0x36 */
} ShortySprite;

/* A stage model node (0xB0 bytes; Stage_BuildModel 80031740 builds the array at StageRecord.node). */
typedef struct {
    SVECTOR rot;                /* +0x00 local rotation (the overlay animates it, then 8001EEF8 rebuilds the matrix) */
    VECTOR scale;               /* +0x08 0x1000 = 1.0 */
    s32 pos[3];                 /* +0x18 file position (Stage_ResetObjects copies it into the matrix translation) */
    u8 pad24[4];
    MATRIX *local;              /* +0x28 local matrix */
    MATRIX world;               /* +0x2C built by Object_BuildMatrices 80013430 (last frame's) */
    MATRIX light;               /* +0x4C */
    MATRIX screen;              /* +0x6C */
    struct StageMesh *mesh;     /* +0x8C */
    u8 pad90[0x20];
} StageNode;

/* A node's mesh as far as the overlay reads it: +4 the vertex list (8-byte SVECTORs, model units x 4). Nodes 20 and
 * 21 carry no drawn polygons that matter here: their vertices are LOCATORS, the points the overlay places its
 * effects at (the ">> 2" everywhere converts them to world units). */
typedef struct StageMesh { u32 count; SVECTOR *v; } StageMesh;

typedef struct {
    u8 kind, roots, nodes, pad03;   /* +0x00 */
    u8 pad04[8];
    u8 *visible;                /* +0x0C per root object, this frame's on-screen result (Exe_FrameUpdateB) */
    s16 *ot_bias;               /* +0x10 per node, ordering-table bias in entries */
    u8 *draw;                   /* +0x14 per node, nonzero = Stage_DrawNode draws it */
    u8 pad18[8];
    StageNode *node;            /* +0x20 */
    MATRIX *local;              /* +0x24 per node: its local matrix */
    MATRIX *object;             /* +0x28 per root object: its matrix (translation = the object's origin) */
    VECTOR *origin;             /* +0x2C per root object: its place in the file */
    VECTOR *scale;              /* +0x30 per root object */
    MATRIX rig;                 /* +0x34 the stage rig: Camera_BuildView composes it in; t at +0x48 */
    u8 pad54[8];
    MATRIX light;               /* +0x5C light directions (g_LightSource) */
    MATRIX colour;              /* +0x7C light colours */
    u8 back[3];                 /* +0x9C ambient */
    u8 pad9f[0x0D];
    void **clip;                /* +0xAC motion clips of an animated object */
    u16 *clipFrames;            /* +0xB0 their lengths */
} StageRecordHead;

#define STAGE_REC(off, type) (*(type *)((u8 *)g_StageObject + (off)))
#define NODE(i)              (&g_StageObject->node[i])
#define LOCATOR(n, i)        (NODE(n)->mesh->v[i])          /* vertex i of the locator node n (20 or 21) */

/* ---- executable: globals ------------------------------------------------------------------------------------ */
extern StageRecordHead *g_StageObject;      /* 8008A2C8 */
extern u8 *g_PrimNext;                      /* 80052E10 packet allocator */
extern u32 *g_OrderingTable;                /* 8006EE88 */
extern u32 g_FrameStep;                     /* 8006EE8C vblanks since the last frame (1 or 2) */
extern s32 g_DisplayBuffer;                 /* 8006EE90 0/1 */
extern s16 g_GameType;                      /* 8005E6A4 4 = Dance View */
extern s16 g_SinTable[];                    /* 8004F800 4096-step sine (0x1000 = 1.0), cosine at +0x400 */
extern MATRIX g_CameraView;                 /* 8005E4D0 world -> screen, X row x 1.6 */
extern s32 g_CameraRoll;                    /* 8005E560 */
extern u8 g_CameraDistQuarter;              /* 8005E4C4 */
extern s32 g_StageObjectsReset;             /* 8005E6B4 (set 1 by Stage_ResetObjects and by the tunnel) */
extern MATRIX g_IdentityMatrix;             /* 80052000 */
extern TimSprite g_StageSheets[];           /* 80055244 the stage's texture sheets (TIM table rows) */
extern TimSprite g_EffectSheets[];          /* 80055FCC the shared effect sheets */

extern u8 g_StageEventCueChanged;           /* 8005FB64 */
extern s8 g_StageEventCue;                  /* 8005FB46 */
extern u8 g_StageEventShotType;             /* 8005FBA8 */
extern u8 g_StageEventShotSlot;             /* 8005FBA1 */
extern s16 g_StageEventShotLen;             /* 8005FBAA */
typedef struct { s16 x, y, z, on; } StageLook;
extern StageLook g_StageLookTarget;         /* 8005FBE0, "on" is 8005FBE6 */
extern s16 g_8005FB6E;                      /* 8005FB6E */
extern u8 g_StageRigOff;                    /* 8005FC14 */

/* sprite rectangles of this overlay (data) */
extern ShortyRect g_ShortyFxRects[];        /* 801E4004 */
extern ShortyRect g_ShortyRects[];          /* 801E4084 */

/* ---- executable: routines ---------------------------------------------------------------------------------- */
MATRIX *Node_RotMatrix(SVECTOR *r, MATRIX *m);                    /* 8001EEF8 */
MATRIX *RotMatrixX(s32 r, MATRIX *m);                             /* 80046AEC */
MATRIX *RotMatrixY(s32 r, MATRIX *m);                             /* 80046C8C */
MATRIX *RotMatrixZ(s32 r, MATRIX *m);                             /* 80046E2C */
MATRIX *ScaleMatrix(MATRIX *m, VECTOR *v);                        /* 80045E0C */
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v, VECTOR *r);           /* 8004588C */
MATRIX *CompMatrix(MATRIX *a, MATRIX *b, MATRIX *r);              /* 8004572C */
void SetRotMatrix(MATRIX *m);                                     /* 80045F4C */
void SetTransMatrix(MATRIX *m);                                   /* 80045FDC */
void SetLightMatrix(MATRIX *m);                                   /* 80045F7C */
s32 RotTransPers(SVECTOR *v, s32 *sxy, s32 *p, s32 *flag);        /* 800460AC */
s32 RotTransPers3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, /* 800460DC */
                  s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *p, s32 *flag);
s32 RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, /* 8004627C */
                  s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *flag);
s32 ratan2(s32 y, s32 x);                                         /* 8004765C */
MATRIX *RotMatrixYXZ_gte(SVECTOR *r, MATRIX *m);                  /* 8004745C */
MATRIX *Matrix_ScaleL(MATRIX *m, VECTOR *s);                      /* 8001F110 */
void PointList_Project(SVECTOR *v, s32 *sxy, s32 *sz, s32 n);     /* 8001F278 */
void Copy32Bytes(void *dst, void *src);                           /* 8001F0C8 */
void SetPolyFT4(void *p);                                         /* 8004AE6C */
void SetSemiTrans(void *p, s32 abe);                              /* 8004AD9C */
s32 MoveImage(RECT *r, s32 x, s32 y);                             /* 800482F4 */
s32 rand(void);                                                   /* 8004B5DC */
s32 Sfx_Play(s32 id, s32 l, s32 r, s32 pitch);                    /* 8002D230 */
void Light_Update(void);                                          /* 80022D48 */
void Light_SetStageLights(void *colours, void *matrices, void *params);   /* 80023504 */
void Stage_SetRigMatrix(MATRIX *m);                               /* 8002F0BC */
void Side_SetBaseMatrix(s32 side, MATRIX *m);                     /* 8002B63C */
void Sprite3D_DrawFT4(u8 r, u8 g, u8 b, SVECTOR *pos, /* 8002DDE4 */
     u8 u, u8 v, u16 clut, s32 w, s32 h, u16 tpage, s32 scale, s32 semi, u32 *ot);
void Sprite3D_DrawFT4Cam(u8 r, u8 g, u8 b, SVECTOR *pos, /* 8002DB48 */
     u8 u, u8 v, u16 clut, s32 w, s32 h, u16 tpage, s32 scale, s32 semi, u32 *ot);
void Sprite3D_DrawFT4Base(u8 r, u8 g, u8 b, SVECTOR *pos, /* 8002E2E4 */
     u8 u, u8 v, u16 clut, s32 w, s32 h, u16 tpage, s32 scale, s32 semi, u32 *ot);

/* Set a vector through a pointer of its own: retail forms the vector's address once and stores y and z through it. */
#define VEC_SET(type, vec, x, y, z) { type *vec_ = (vec); vec_->vx = (x); vec_->vy = (y); vec_->vz = (z); }

#define setVector(v, _x, _y, _z) (v)->vx = _x, (v)->vy = _y, (v)->vz = _z      /* PsyQ libgte.h */

/* angles are 4096 to the turn; the table holds a sine period and a quarter */
#define SIN(a) g_SinTable[(a) & 0xFFF]
#define COS(a) g_SinTable[((a) & 0xFFF) + 0x400]

/* take the next packet from the allocator: a post-increment through a pointer to the packet type */
#define NEXT_PRIM(type) ((*(type **)&g_PrimNext)++)

/* PsyQ libgpu.h: link packet p in front of the ordering-table entry *ot. The 24-bit addresses are bit fields, which
 * decides the order of the masks in the machine code. */
typedef struct { u32 addr : 24, len : 8; } P_TAG;
#define setaddr(p, a) (((P_TAG *)(p))->addr = (u32)(a))
#define getaddr(p) ((u32)((P_TAG *)(p))->addr)
#define addPrim(ot, p) (setaddr(p, getaddr(ot)), setaddr(ot, p))
#define ot_link(ot, p) addPrim(ot, p)

/* PsyQ libgpu.h */
#define setUVWH(p, _u, _v, _w, _h) \
    (p)->u0 = (_u), (p)->v0 = (_v), (p)->u1 = (_u) + (_w), (p)->v1 = (_v), (p)->u2 = (_u), (p)->v2 = (_v) + (_h), \
    (p)->u3 = (_u) + (_w), (p)->v3 = (_v) + (_h)
#define setXYWH(p, _x, _y, _w, _h) \
    (p)->x0 = (_x), (p)->y0 = (_y), (p)->x1 = (_x) + (_w), (p)->y1 = (_y), (p)->x2 = (_x), (p)->y2 = (_y) + (_h), \
    (p)->x3 = (_x) + (_w), (p)->y3 = (_y) + (_h)

#endif
