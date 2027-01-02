/*
 * character.h -- what a character overlay of BAG2 USA sees of the rest of the game: the dancers' records, the
 * executable (SLUS_011.59), Game Flow, and stage 11's overlay.
 *
 * Every whole character under src/character_overlays_retail/<name>/ includes this header. The address in the comment
 * behind a declaration is used by the tools: overlay_score.py and overlay_copies_diff.py link the C against it. Keep a
 * declaration and its address on one line.
 *
 * Fields are Confirmed by the exact routines that use them; the names say what those routines do with them (Likely).
 * The same records as the main program sees them: src/main_executable_retail/dancer.h.
 */
#ifndef CHARACTER_H
#define CHARACTER_H

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

/* ---- PsyQ ---- */
typedef struct { s16 m[3][3]; s32 t[3]; } MATRIX;
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s16 x, y, w, h; } RECT;
typedef struct { u8 r, g, b, code; } CVECTOR;
typedef struct { s16 vx, vy; } DVECTOR;

typedef struct { unsigned addr : 24, len : 8; } P_TAG;
typedef struct {                       /* 0x28 bytes */
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
} POLY_FT4;
typedef struct {                       /* 0x24 bytes */
    u32 tag;
    u8 r0, g0, b0, code; s16 x0, y0;
    u8 r1, g1, b1, pad1; s16 x1, y1;
    u8 r2, g2, b2, pad2; s16 x2, y2;
    u8 r3, g3, b3, pad3; s16 x3, y3;
} POLY_G4;
typedef struct {                       /* 0x28 bytes */
    u32 tag;
    u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut;
    u8 r1, g1, b1, pad1; s16 x1, y1; u8 u1, v1; u16 tpage;
    u8 r2, g2, b2, pad2; s16 x2, y2; u8 u2, v2; u16 pad3;
} POLY_GT3;
typedef struct {                       /* 0x34 bytes */
    u32 tag;
    u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut;
    u8 r1, g1, b1, pad1; s16 x1, y1; u8 u1, v1; u16 tpage;
    u8 r2, g2, b2, pad2; s16 x2, y2; u8 u2, v2; u16 pad3;
    u8 r3, g3, b3, pad4; s16 x3, y3; u8 u3, v3; u16 pad5;
} POLY_GT4;
typedef struct {                       /* 0x14 bytes */
    u32 tag;
    u8 r0, g0, b0, code; s16 x0, y0;
    u8 r1, g1, b1, pad1; s16 x1, y1;
} LINE_G2;
typedef struct { u32 tag; u32 code[1]; } DR_TPAGE;

/* links primitive p in front of the ordering table's entry ot */
#define addPrim(ot, p) \
    (((P_TAG *)(p))->addr = ((P_TAG *)(ot))->addr, ((P_TAG *)(ot))->addr = (u32)(p))

/* PsyQ's macros (libgpu.h) */
#define setVector(v, _x, _y, _z) (v)->vx = _x, (v)->vy = _y, (v)->vz = _z
#define setRGB0(p, r, g, b) ((p)->r0 = (r), (p)->g0 = (g), (p)->b0 = (b))
#define setRGB1(p, r, g, b) ((p)->r1 = (r), (p)->g1 = (g), (p)->b1 = (b))
#define setRGB2(p, r, g, b) ((p)->r2 = (r), (p)->g2 = (g), (p)->b2 = (b))
#define setRGB3(p, r, g, b) ((p)->r3 = (r), (p)->g3 = (g), (p)->b3 = (b))
#define setUV4(p, ua, va, ub, vb, uc, vc, ud, vd) \
    ((p)->u0 = (ua), (p)->v0 = (va), (p)->u1 = (ub), (p)->v1 = (vb), \
     (p)->u2 = (uc), (p)->v2 = (vc), (p)->u3 = (ud), (p)->v3 = (vd))
#define setXY4(p, xa, ya, xb, yb, xc, yc, xd, yd) \
    ((p)->x0 = (xa), (p)->y0 = (ya), (p)->x1 = (xb), (p)->y1 = (yb), \
     (p)->x2 = (xc), (p)->y2 = (yc), (p)->x3 = (xd), (p)->y3 = (yd))

/* ---- the dancers ---- */
typedef struct {                       /* a node's first 40 bytes, as the model file has them */
    SVECTOR turn;                      /* +0x00 */
    VECTOR scale;                      /* +0x08 0x1000 = 1.0 */
    VECTOR place;                      /* +0x18 from its parent, in the parent's axes */
} NodeBind;

typedef struct Node {                  /* 0xB0 bytes; an actor's nodes are an array of these */
    NodeBind bind;                     /* +0x00 */
    MATRIX *local;                     /* +0x28 this frame's rotation, from the clip */
    MATRIX world;                      /* +0x2C */
    MATRIX light;                      /* +0x4C */
    MATRIX screen;                     /* +0x6C camera x world */
    void *mesh;                        /* +0x8C */
    struct Node *parent;               /* +0x90 */
    struct Node *sibling;              /* +0x94 */
    struct Node *child;                /* +0x98 the events hang a hand's shape here */
    struct Node *next;                 /* +0x9C */
    u32 type;                          /* +0xA0 what there is to draw, 0 = nothing (Likely) */
    u32 unkA4;
    u8 *packets[2];                    /* +0xA8 its packets, one set for each display buffer */
} Node;

/* node d of `n` starts as node s does */
#define COPY_POSE(n, d, s) ((n)[d].local = (n)[s].local, (n)[d].bind = (n)[s].bind)

typedef struct Actor {
    u8 active, shown_a, shown_b;       /* +0x000 */
    u8 posed;                          /* +0x003 */
    u8 id;                             /* +0x004 character id */
    u8 side;                           /* +0x005 0 = P1, 1 = P2; 2 / 3 = their companions */
    u8 costume;                        /* +0x006 0 = the first */
    u8 no_vibration;                   /* +0x007 nonzero: the vibration events do nothing (meaning Unknown) */
    u8 unk008[0x20];
    Node *nodes;                       /* +0x028 */
    u8 unk02C[0x7A0];
    u8 channel[30];                    /* +0x7CC model node -> clip channel, 0xFF = none */
    u8 part[0x20];                     /* +0x7EA body part -> node */
    u8 head, chest, hand_a, hand_b;    /* +0x80A nodes the camera and the effects look for */
    u8 unk80E[2];
    VECTOR pos;                        /* +0x810 world position */
    u8 unk820[0xC84];
    MATRIX root;                       /* +0x14A4 its t is the place the clip starts from */
    MATRIX draw;                       /* +0x14C4 */
    VECTOR scale_a;                    /* +0x14E4 three scales, multiplied */
    VECTOR scale_b;                    /* +0x14F4 */
    VECTOR scale_c;                    /* +0x1504 */
    VECTOR scale_base;                 /* +0x1514 the scale at the start */
    VECTOR spawn;                      /* +0x1524 */
    VECTOR bind;                       /* +0x1534 */
    u16 squash;                        /* +0x1544 height scale of the pose, 0x1000 = 1.0; 0 = not squashed yet (Likely) */
    u16 blend, tween;                  /* +0x1546 */
    u8 squashes;                       /* +0x154A squashing attacks that hit it and are not over (Likely) */
    u8 shrinks;                        /* +0x154B shrinking attacks that hit it and are not over (Likely) */
    u32 clip;                          /* +0x154C the clip playing */
    u8 unk1550[0x0C];
    MATRIX light;                      /* +0x155C light directions */
    MATRIX color;                      /* +0x157C light colours */
    u8 back_r, back_g, back_b;         /* +0x159C ambient colour */
    u8 unk159F;
} Actor;                               /* the first 0x15A0 bytes */

typedef struct TexRecord {             /* 0x30 bytes per texture of the character's model; one array per side */
    u8 unk00[0x0E];
    u8 u, v;                           /* +0x0E place in its texture page */
    u8 unk10[4];
    u16 clut, tpage;                   /* +0x14 */
    u8 unk18[8];
    s16 clut_x, clut_y;                /* +0x20 VRAM place of the palette */
    u8 unk24[4];
    s16 x, y;                          /* +0x28 VRAM place of the picture */
    u8 unk2C[4];
} TexRecord;

typedef struct MatchSide {             /* 0x32 bytes: a side's command and judgement record (Game Flow) */
    u8 unk00[0x1E];
    s16 attack_timer;                  /* +0x1E two bars at launch, counted down */
    u8 unk20[4];
    s16 bar_timer;                     /* +0x24 one bar's frames while an attack is on */
    s16 attack_power;                  /* +0x26 1 at launch, 1 more for each counter */
    u8 unk28[4];
    u8 attack_state;                   /* +0x2C 0 none, 1 launched, 2 countered */
    u8 hit;                            /* +0x2D 1 = this side was hit in this bar */
    u8 unk2E[4];
} MatchSide;

typedef struct Stage {
    u8 kind;                           /* +0x00 11 = the stage with the giant claw */
    u8 unk01[3];
    s16 scale;                         /* +0x04 a quarter of the dancers' scale there */
    u8 unk06[0x2E];
    MATRIX matrix;                     /* +0x34 */
    union {
        s16 v[4];                      /* +0x54 x, y, z */
        s32 xy;                        /*       x and y at once */
    } wind;
    u8 unk5C[0x40];
    u8 back_r, back_g, back_b;         /* +0x9C ambient colour */
} Stage;

/* Which side's copy is built: OVL_BASE, which the tools set, is its address. */
#define P2 (OVL_BASE == 0x801D3B64u)

/* the stage with the giant claw treats the two sides differently; its overlay is only there then */
#define ON_STAGE_11 (g_StageObject->kind == 11)

/* ---- the executable's data ---- */
extern Actor *g_DancerObjects[2][2];       /* 80060E30 [side][0 dancer, 1 companion] */
extern TexRecord *CharTexSlots[2][19];     /* 800548CC [side][character id] */
extern MATRIX g_IdentityMatrix;            /* 80052000 */
extern MATRIX g_CameraView;                /* 8005E4D0 world to view */
extern VECTOR g_CameraPos;                 /* 8005E538 where the camera is */
extern MATRIX *g_LightSource;              /* 80060CB8 light directions for the next model drawn */
extern Node *g_PropNodesP1;                /* 80060E20 the third model of P1's package, 0 = none */
extern Node *g_PropNodesP2;                /* 80060E28 and of P2's */
extern s16 g_SinTable[];                   /* 8004F800 sine * 4096, 4096 entries a turn; [a + 0x400] is the cosine */
extern u8 *g_PrimNext;                     /* 80052E10 next free byte of the packet buffer */
extern u32 *g_OrderingTable;               /* 8006EE88 this frame's */
extern u32 g_MatchTimer;                   /* 8006EE78 */
extern u32 g_FrameCount;                   /* 8006EE80 */
extern s32 g_DisplayBuffer;                /* 8006EE90 0 or 1: the one that is drawn into */
extern s32 g_FrameStep;                    /* 8006EE8C frames since the last update */
extern Stage *g_StageObject;               /* 8008A2C8 */
extern s16 g_GameType;                     /* 8005E6A4 1 = 1P, 2 = VS, 3 = practice, 4 = Dance View, 5 = ending */
extern u8 g_PauseFlag;                     /* 8005E7C4 nonzero = paused */
extern u8 g_JudgeTick;                     /* 8005FBC8 1 in the frame in which a bar is judged */
extern u8 g_CamFlagE524;                   /* 8005E524 set: no screen effects, unless the next one is set (Unknown) */
extern u8 g_StageEventShotType;            /* 8005FBA8 a stage event's camera shot, 0 = none */
extern MatchSide g_MatchSide[2];           /* 8005FC18 */
extern u16 g_SfxSlots[24][4];              /* 8006EEE8 [slot]: [0] 0xFFFF = free, [3] the number of its sound */

/* ---- the executable's functions ---- */
int Sfx_Play(int id, int left, int right, int pitch);                       /* 8002D230 */
int Sfx_PlayInSlot(int slot, int id, int left, int right, int pitch);       /* 8002D050 */
int Sfx_StopVoice(int slot);                                                /* 8002D2DC */
void PolyFT4_DrawScaledCentered_Exe(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, s32 semi, u32 *ot); /* 8002D68C */
void Sprite3D_DrawFT4(u8 r, u8 g, u8 b, SVECTOR *at, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, s32 semi, u32 *ot); /* 8002DDE4 */
void Tile_AddRect(RECT *rect, CVECTOR *color, u32 *ot);                     /* 8002E96C */
void Effect_DancerPoint(SVECTOR *in, SVECTOR *out, int side);               /* 8002EFFC */
void Object_BuildMatrices(Node *nodes, MATRIX *m, s32 *scale);              /* 80013430 a model's matrices from its root's */
void ModelNode_DrawIfInFront(Node *nodes);                                  /* 80029D84 */
u8 *Mesh_Draw(void *mesh, u8 *packets, MATRIX *m, u32 *seam_xy, u16 *seam_z, u32 *lit); /* 80029588 */
void Matrix_ScaleColumns(MATRIX *m, VECTOR *scale);                          /* 8001F110 */
int Gte_Dot(VECTOR *a, VECTOR *b);                                          /* 80035C48 */
void PointList_Project(SVECTOR *points, DVECTOR *screen, s32 *z, int count); /* 8001F278 */
void Copy32Bytes(MATRIX *dst, MATRIX *src);                                 /* 8001F0C8 */
MATRIX *RotMatrixZYX(Node *node, MATRIX *m);                                /* 8001EEF8 a node's rotation, the game's own */

/* ---- PsyQ library ---- */
void *memset(void *at, int value, int size);                                /* 8004B5CC */
int rand(void);                                                             /* 8004B5DC */
MATRIX *CompMatrix(MATRIX *a, MATRIX *b, MATRIX *out);                      /* 8004572C */
MATRIX *ScaleMatrix(MATRIX *m, VECTOR *scale);                              /* 80045E0C */
void SetRotMatrix(MATRIX *m);                                               /* 80045F4C */
void SetLightMatrix(MATRIX *m);                                             /* 80045F7C */
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v, VECTOR *out);                   /* 8004588C */
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v, SVECTOR *out);                /* 80045D7C */
void SetTransMatrix(MATRIX *m);                                             /* 80045FDC */
MATRIX *RotMatrix(SVECTOR *turn, MATRIX *m);                                /* 8004633C */
MATRIX *RotMatrixYXZ(SVECTOR *turn, MATRIX *m);                             /* 800465CC */
MATRIX *RotMatrixX(int angle, MATRIX *m);                                   /* 80046AEC */
MATRIX *RotMatrixY(int angle, MATRIX *m);                                   /* 80046C8C */
MATRIX *RotMatrixZ(int angle, MATRIX *m);                                   /* 80046E2C */
void SetColorMatrix(MATRIX *m);                                             /* 80045FAC */
void SetBackColor(int r, int g, int b);                                     /* 8004603C */
int VectorNormal(VECTOR *in, VECTOR *out);                                  /* 8004540C length 4096 */
void VectorNormalSS(SVECTOR *in, SVECTOR *out);                             /* 8004543C the same for a short one */
void OuterProduct0(VECTOR *a, VECTOR *b, VECTOR *out);                      /* 80047B4C the cross product a x b */
MATRIX *TransposeMatrix(MATRIX *in, MATRIX *out);                           /* 800462FC */
MATRIX *MatrixNormal_1(MATRIX *in, MATRIX *out);                            /* 800478BC orthonormal, from rows 1 and 2 */
int ratan2(int y, int x);                                                   /* 8004765C 4096 = a turn */
int RotTransPers(SVECTOR *v, DVECTOR *screen, s32 *p, s32 *flag);           /* 800460AC */
int RotTransPers4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *d, DVECTOR *sa, DVECTOR *sb, DVECTOR *sc, DVECTOR *sd, s32 *p, s32 *flag); /* 8004619C */
void RotTransSV(SVECTOR *in, SVECTOR *out, s32 *flag);                      /* 80047BAC */
int LoadImage(RECT *rect, void *pixels);                                    /* 80048234 */
int MoveImage(RECT *rect, int x, int y);                                    /* 800482F4 */
u16 GetTPage(int mode, int blend, int x, int y);                            /* 8004ACFC */
void SetSemiTrans(void *prim, int on);                                      /* 8004AD9C */
void SetPolyGT3(POLY_GT3 *prim);                                            /* 8004AE2C */
void SetPolyFT4(POLY_FT4 *prim);                                            /* 8004AE6C */
void SetPolyG4(POLY_G4 *prim);                                              /* 8004AE8C */
void SetPolyGT4(POLY_GT4 *prim);                                            /* 8004AEAC */
void SetLineG2(LINE_G2 *prim);                                              /* 8004AF2C */
void SetDrawTPage(DR_TPAGE *prim, int dfe, int dtd, int tpage);             /* 8004AF6C */

/* ---- Game Flow ---- */
void Dancer_StartVibration(Actor *a);                                       /* 800976AC */
void GameFlow_Empty76D4(Actor *a);                                          /* 800976D4 does nothing in retail */
void GameFlow_Empty76DC(Actor *a);                                          /* 800976DC does nothing in retail */

/* ---- stage 11's overlay (only there while g_StageObject->kind is 11) ---- */
extern s8 g_Stage11Side;                   /* 801EA08C the side its event is about (Likely) */
void Stage11_Event3C1C(int what);                                           /* 801E3C1C (Unknown) */
int Stage11_Event3C78(int what, SVECTOR *at, VECTOR *unused, int kind);     /* 801E3C78 one frame of the stage's reaction; 1 = over */

#if __GNUC__ >= 4                      /* CC1PSX 2.95 has no _Static_assert */
#define AT_OFFSET(type, field, offset) _Static_assert(__builtin_offsetof(type, field) == offset, #field)
AT_OFFSET(Node, local, 0x28);
AT_OFFSET(Node, child, 0x98);
AT_OFFSET(Node, packets, 0xA8);
AT_OFFSET(Actor, nodes, 0x28);
AT_OFFSET(Actor, channel, 0x7CC);
AT_OFFSET(Actor, part, 0x7EA);
AT_OFFSET(Actor, pos, 0x810);
AT_OFFSET(Actor, scale_a, 0x14E4);
AT_OFFSET(Actor, clip, 0x154C);
AT_OFFSET(MatchSide, hit, 0x2D);
AT_OFFSET(Actor, squashes, 0x154A);
AT_OFFSET(Actor, shrinks, 0x154B);
AT_OFFSET(Actor, back_r, 0x159C);
AT_OFFSET(Stage, matrix, 0x34);
AT_OFFSET(Stage, wind, 0x54);
AT_OFFSET(Stage, back_r, 0x9C);
_Static_assert(sizeof(Node) == 0xB0 && sizeof(TexRecord) == 0x30 && sizeof(MatchSide) == 0x32, "strides");
#endif

#endif
