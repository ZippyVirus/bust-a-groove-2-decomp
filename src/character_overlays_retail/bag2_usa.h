/*
 * bag2_usa.h -- what a BAG2 USA character overlay sees of the BAG2 USA executable (SLUS_011.59), the mode overlay
 * (Game Flow) and the stage overlay.
 *
 * RETAIL RECONSTRUCTION SUPPORT (2026-12-05). The overlays in src/character_overlays_retail/<character>/ are readable C
 * reconstructions of BAG2's own character overlays (BUST2.BIN rows of CharOverlayRows 80056778, DBI_ child; body
 * loaded at 801CC510 for P1 and 801D3B64 for P2, the bss zeroed after it). They are not built into the disc:
 * tools/test_bag2_character_overlays.py links them with bag2_usa.ld (the addresses of everything declared here) and
 * runs each routine beside the untouched retail bytes in unicorn on the same memory.
 *
 * How a character overlay is entered (Confirmed: executable tables, words [side][id], 19 ids a side unless noted;
 * names from decomp/main_executable/annotations.json):
 *   g_CharSetup             80054964  once per model load: the node map (track list, root list, special nodes)
 *   g_CharInit              800549FC  at load and on every RETRY (Match_ReplayReset): node copies, effect resets
 *   g_ActorEventHandlers    800565DC  hand / face events of the clips (Actor_SendEvent 80030600), (actor, code)
 *   g_CharAttackEventTable  80056674  18 ids a side: the attack clip's event, (actor, value, frames)
 *   g_CharPrePoseTable      80052CE0  before the pose, (actor); dancers only (slots 0 and 1)
 *   g_CharPostPoseTable     80052D78  after the pose and the draw, (actor); dancers only
 * plus the executable's id-specific direct calls (notes/bag2_character_decomp_20261205/PLAN.md).
 *
 * Labels: Confirmed = read in the code and exercised by the differential tests; Likely = strong evidence;
 * Unknown = role not established (named by address).
 */
#ifndef BAG2_USA_H
#define BAG2_USA_H

typedef signed char s8;
typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;

typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;    /* PsyQ libgte */
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { s16 x, y, w, h; } RECT;

#define AT(p, off, type) (*(type *)((u8 *)(p) + (off)))

/*
 * OVL(off): this global lives at offset `off` of the overlay body (its data block or its bss). The overlays keep
 * their work memory and data as one global per field, as the original source did: retail code loads each field's
 * address with its own lui / addiu (notes/bag2_character_decomp_20261205/MATCHING_PILOT.md). The globals are defined
 * in offset order with every gap explicit, so the order alone places them; for the modern GCC build OVL gives each
 * one exactly the alignment its retail offset has (1, 2 or 4: MIPS GCC would otherwise raise arrays and structs to 4)
 * and tools/test_bag2_character_overlays.py checks every OVL global's address against its offset after the link
 * (-fno-toplevel-reorder keeps the order). For two-link overlays (Tsutomu, Kitty-N, Bi-O) the shared overlay.c
 * states P2 offsets; the suite moves them to P1 by the row's blocks.
 *
 * PSYQ_MATCH is set by tools/psyq_match.py --bag2-character, which compiles these sources with PsyQ's CC1PSX
 * (GCC 2.95.2) to compare them with the retail bytes: that compiler has no _Static_assert, and the check does not
 * link, so OVL is empty there.
 */
#ifdef PSYQ_MATCH
#define OVL(off)
#define _Static_assert(cond, msg) extern int bag2_static_assert_unused
#define __builtin_offsetof(type, member) ((unsigned long)&((type *)0)->member)
#else
#define OVL(off) __attribute__((aligned(((off) & 1) ? 1 : ((off) & 2) ? 2 : 4)))
#endif

/* ---- the actor work area (an Actor, 0x172x bytes, then its nodes; Confirmed fields only) ---- */
#define ACT_FLAGS       0x000   /* u8 [3]: active, shown, drawn; the first word & 0xFFFFFF == 0x10101 = all three */
#define ACT_ID          0x004   /* u8 character id (0 Heat .. 17 Hustle Kong, 18 the ending host) */
#define ACT_SIDE        0x005   /* u8 slot: 0 / 1 the dancers P1 / P2, 2 / 3 their companions */
#define ACT_COSTUME     0x006   /* u8 0 = costume 1, 1 = costume 2 */
#define ACT_CPU         0x007   /* u8 1 = played by the CPU (no vibration; Likely, Game Flow's jammer tests it) */
#define ACT_NODES       0x028   /* ModelNode * (0xB0 bytes each) */
#define ACT_TRACK_MAP   0x7CC   /* u8 [30]: model node -> clip track (0xFF none) */
#define ACT_ROOT_LIST   0x7EA   /* u8 []: the nodes the pose starts from */
#define ACT_NODE_A      0x80A   /* u8 four special nodes (+0x80A..+0x80D: head and hands for effects) */
#define ACT_NODE_B      0x80B
#define ACT_NODE_C      0x80C
#define ACT_NODE_D      0x80D
#define ACT_POS_X       0x810   /* s32 position on the stage; y +0x814, z +0x818 */
#define ACT_POS_Y       0x814
#define ACT_POS_Z       0x818
#define ACT_LIFT        0x14BC  /* s32 root offset y (the y of the root offset +0x14B8..+0x14C0) */
#define ACT_MATRIX      0x14C4  /* MATRIX the model's draw matrix (its translation +0x14D8..+0x14E0) */
#define ACT_SCALE_A_Y   0x14E8  /* s32 height factors: the drawn height is A * B * C >> 24 (Actor_PoseAndCallbacks) */
#define ACT_SCALE_B_Y   0x14F8
#define ACT_SCALE_C_Y   0x1508
#define ACT_HEIGHT      0x1518  /* s32 the character's normal height factor (what A returns to) */
#define ACT_FLOOR_Y     0x1528  /* s32 the root height at rest (spawn y) */
#define ACT_CLIP        0x154C  /* s32 the clip playing */

/* A model node, 0xB0 bytes (Confirmed for the fields used) */
#define NODE_SIZE       0xB0
#define NODE_XFORM      0x00    /* 40 bytes: the node's transform from the model file */
#define NODE_LOCAL      0x28    /* MATRIX *: the node's local matrix (rotation from the clip) */
#define NODE_WORLD      0x2C    /* MATRIX world matrix (translation at +0x40, +0x44, +0x48) */
#define NODE_CHILD      0x98    /* node *: the first child (posed from this node; hand swaps change it) */

/* ---- executable functions (addresses in bag2_usa.ld) ---- */
extern void *memset(void *dst, int c, unsigned int n);              /* 8004B5CC BIOS A(0x2B) */
extern int rand(void);                                               /* 8004B5DC BIOS A(0x2F): 0..0x7FFF */
extern int Sfx_PlayInSlot(int slot, int id, int vol_l, int vol_r, int pitch);  /* 8002D050 */
extern int Sfx_Play(int id, int vol_l, int vol_r, int pitch);        /* 8002D230: the first free of 14 slots */
extern int MoveImage(RECT *r, int x, int y);                         /* 800482F4 libgpu: VRAM to VRAM */
extern void SetPolyFT4(void *p);                                     /* 8004AE6C */
extern void SetPolyGT4(void *p);                                     /* 8004AEAC */
extern void SetSemiTrans(void *p, int abe);                          /* 8004AD9C */
extern s32 RotTransPers(SVECTOR *v, s32 *sxy, s32 *p, s32 *flag);    /* 800460AC: returns otz */
extern s32 RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, void *sxy0, void *sxy1, void *sxy2,
                         void *sxy3, s32 *p, s32 *flag);             /* 8004619C: returns otz */
extern SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);  /* 80045D7C */
extern MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);       /* 8004572C */
extern void SetRotMatrix(MATRIX *m);                                 /* 80045F4C */
extern void SetTransMatrix(MATRIX *m);                               /* 80045FDC */
extern MATRIX *RotMatrixY(s32 r, MATRIX *m);                         /* 80046C8C: rows 0 and 2 turned about y */
extern void Copy32Bytes(void *dst, const void *src);                 /* 8001F0C8: a MATRIX copy (0x20 bytes) */
extern void SetColorMatrix(MATRIX *m);                               /* 80045FAC */
extern void SetBackColor(s32 r, s32 g, s32 b);                       /* 8004603C */
extern void Object_BuildMatrices(u8 *nodes, MATRIX *m, s32 *scale);  /* 80013430: a node tree's matrices from m */
extern void ModelNode_DrawIfInFront(u8 *nodes);                      /* 80029D84 (Likely): draws the built tree */
extern void VectorNormal(VECTOR *v0, VECTOR *v1);                    /* 8004540C libgte: length 4096 */
extern MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);              /* 800462FC libgte */
extern s32 ratan2(s32 y, s32 x);                                     /* 8004765C libgte: 4096 = a turn */
extern MATRIX *MatrixNormal_1(MATRIX *m0, MATRIX *m1);               /* 800478BC libgte: orthonormal, from rows 1, 2 */
extern s32 Vector_Dot16(VECTOR *a, VECTOR *b);                       /* 80035C48: the low halves' dot product */
extern MATRIX *RotMatrixZYX(void *r, MATRIX *m);                     /* 8001EEF8: a node's local rotation from it */
extern void Exe_8001F110(MATRIX *m, VECTOR *v);                      /* 8001F110 (Unknown; Likely scales m by v) */
extern MATRIX *RotMatrixZ(s32 r, MATRIX *m);                         /* 80046E2C libgte */
extern VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);     /* 8004588C libgte */
extern int Sfx_StopVoice(int slot);                                  /* 8002D2DC (Likely) */
extern void Sprite3D_DrawFT4(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                             s32 scale, s32 semi, u32 *ot);          /* 8002DDE4: a billboard at a world point */
extern void PolyFT4_DrawScaledCentered_Exe(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 w, s16 h,
                                           u16 tpage, s32 scale, s32 semi, u32 *ot);   /* 8002D68C: a screen sprite */
extern void Tile_AddRect(const s16 *rect, const u8 *rgb, u32 *ot);   /* 8002E96C: a TILE */
extern void Effect_DancerPoint(void *point, void *out, int side);    /* 8002EFFC (name Speculative) */
extern SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, s32 *flag);    /* 80047BAC libgte */
extern MATRIX *RotMatrixX(s32 r, MATRIX *m);                         /* 80046AEC libgte */
extern void SetPolyG4(void *p);                                      /* 8004AE8C libgpu */
extern u16 GetTPage(int tp, int abr, int x, int y);                  /* 8004ACFC libgpu */
extern void SetDrawTPage(void *p, int dfe, int dtd, int tpage);      /* 8004AF6C libgpu */
extern void VectorNormalSS(SVECTOR *v0, SVECTOR *v1);                /* 8004543C libgte: length 4096, short in and out */
extern void PointList_Project(SVECTOR *p, s16 (*xy)[2], s32 *z, u32 n);   /* 8001F278: n points' SXY and depth */
extern void OuterProduct0(VECTOR *v0, VECTOR *v1, VECTOR *v2);      /* 80047B4C libgte: v2 = v0 x v1 */
extern MATRIX *ScaleMatrix(MATRIX *m, VECTOR *v);                   /* 80045E0C libgte */
extern void SetPolyGT3(void *p);                                     /* 8004AE2C libgpu */
extern void SetLineG2(void *p);                                      /* 8004AF2C libgpu */
extern int LoadImage(RECT *r, void *p);                              /* 80048234 libgpu: main RAM to VRAM */

/* ---- mode overlay (Game Flow, 8008F6C0) ---- */
extern void Dancer_StartVibration(u8 *actor);                        /* 800976AC (Likely) */
extern void GameFlow_Stub76D4(u8 *actor);                            /* 800976D4: empty in retail */
extern void GameFlow_Stub76DC(u8 *actor);                            /* 800976DC: empty in retail */

/* ---- stage overlay, stage 11 only (801DB1B8; BAG2 stage 11's helicopter / claw events) ---- */
extern void Stage11_Event3C1C(int what);                             /* 801E3C1C (Unknown role) */
extern int Stage11_Event3C78(int what, SVECTOR *pos, int a, int b);  /* 801E3C78 (Unknown role; returns 0 / 1) */

/* ---- data ---- (plain globals, not volatile: as the original declared them; a volatile g_FrameStep or g_MatchTimer
 * makes CC1PSX keep their addresses in other registers than retail does, e.g. in every PostPose blink loop) */
extern u8 *g_DancerObjects[2][2];      /* 80060E30 [side][0 dancer, 1 companion] */
extern u8 *CharTexSlots[2][19];        /* 800548CC [side][id] texture records of the character's model TIMs */
extern const s16 g_SinTable[];         /* 8004F800 sin at [a], cos at [a + 0x400] (a < 0x1000), 4096 = 1.0 */
extern const MATRIX g_IdentityMatrix;  /* 80052000 */
extern u32 g_MatchTimer;               /* 8006EE78 */
extern u32 g_FrameCount;               /* 8006EE80 Frame_Begin counts it */
extern u32 *g_OrderingTable;           /* 8006EE88 this frame's ordering table (0x1001 entries) */
extern s32 g_FrameStep;                /* 8006EE8C frames since the last update */
extern u8 *g_PrimNext;                 /* 80052E10 next free byte of the primitive buffer */
extern MATRIX g_CameraView;            /* 8005E4D0 world to view */
extern s32 g_CameraPos[3];             /* 8005E538 the camera's world position */
extern s32 g_CameraRollShake;          /* 8005E4C0 added to the camera roll (0x1000 = a quarter turn... read
                                        * by Camera_BuildView while an attack timer runs) */
extern u8 g_CamFlagE524;               /* 8005E524 (Unknown): set, character screen effects and camera rolls stop
                                        * unless g_StageEventShotType is set */
extern u8 g_StageEventShotType;            /* 8005FBA8 a stage event's camera shot (0 none) */
extern s16 g_GameType;                 /* 8005E6A4 1 normal 1P, 2 VS, 3 one-player practice, 4 Dance View, 5 ending */
extern s8 g_ActiveSide;                /* 8005FBB8 the side the 1P player dances on (Likely) */
extern u8 g_PauseFlag;                 /* 8005E7C4 */
extern s16 g_BarFrames;                /* 8005FC04 frames in the current bar */
extern u8 *g_StageObject;              /* 8008A2C8 the stage record; byte 0 = the stage kind (11 = stage 11) */
extern s8 g_Stage11Side;               /* 801EA08C stage 11's overlay: a side index (Unknown) */
extern u8 g_JudgeTick;                 /* 8005FBC8 1 only on the frame a bar is judged (Game Flow) */
extern MATRIX *g_LightSource;          /* 80060CB8 the light matrix Object_BuildMatrices multiplies by */
extern u8 *g_PropNodesP1;              /* 80060E20 P1's prop object nodes (model package child 2; 0 none) */
extern u8 *g_PropNodesP2;              /* 80060E28 P2's */
extern s16 g_BeatIndex;                /* 8005F7C0 the beat counter (Likely) */
extern s16 g_SfxSlots[14][4];          /* 8006EEE8 [slot]: [0] voice (-1 free), [3] sound id */
extern u8 g_SideAnimCtrl[2][0x98];     /* 80060CC8 per side; +0x44 s32 (Michael Doi reads it: > 0 while carried) */
extern u8 g_EffectTexP1[0x30];         /* 800542FC P1's / 8005438C P2's executable texture record for Michael Doi's
                                        * lights: +0xE u, +0xF v, +0x14 CLUT, +0x16 tpage (owner Unknown) */
extern u8 g_EffectTexP2[0x30];

/* g_MatchSide 8005FC18 + side * 0x32: the side's command / judgement record (decomp/game_flow/readable/
 * bag2_game_flow_types.h); the fields a character overlay reads */
extern u8 g_MatchSide[2][0x32];
#define MS_ATTACK_TIMER 0x1E    /* s16 two bars at launch, counted down by g_FrameStep (attack_timer) */
#define MS_BAR_TIMER    0x24    /* s16 one bar's frames while an attack is on, counted down (timer_0x24) */
#define MS_ATTACK_STATE 0x2C    /* u8 0 none, 1 launched, 2 countered */
#define MS_HIT          0x2D    /* u8 1 = this side was hit this bar (hit_flag_a) */

/* addPrim(ot, p): link primitive p in front of ordering-table entry ot */
#define ADD_PRIM(ot, p) do { u32 *ot_ = (u32 *)(ot); u32 *p_ = (u32 *)(p);                     \
                             *p_ = (*p_ & 0xFF000000) | (*ot_ & 0x00FFFFFF);                  \
                             *ot_ = (*ot_ & 0xFF000000) | ((u32)p_ & 0x00FFFFFF); } while (0)

/* PsyQ libgpu primitives */
typedef struct {                       /* POLY_FT4, 0x28 bytes */
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
} POLY_FT4;
typedef struct {                       /* POLY_GT4, 0x34 bytes */
    u32 tag;
    u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut;
    u8 r1, g1, b1, pad1; s16 x1, y1; u8 u1, v1; u16 tpage;
    u8 r2, g2, b2, pad2; s16 x2, y2; u8 u2, v2; u16 pad3;
    u8 r3, g3, b3, pad4; s16 x3, y3; u8 u3, v3; u16 pad5;
} POLY_GT4;

/* Texture records (CharTexSlots[side][id] -> 0x30 bytes per model TIM; Confirmed by use) */
#define TEX1_U          0x3E    /* record 1 (second model TIM): u, v, CLUT, tpage, VRAM x / y */
#define TEX1_V          0x3F
#define TEX1_CLUT       0x44
#define TEX1_TPAGE      0x46
#define TEX1_X          0x58
#define TEX1_Y          0x5A
#define TEX2_U          0x6E    /* record 2 (third model TIM): u, v, CLUT, tpage */
#define TEX2_V          0x6F
#define TEX2_CLUT       0x74
#define TEX2_TPAGE      0x76

#endif
