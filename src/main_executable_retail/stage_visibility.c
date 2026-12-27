/*
 * stage_visibility.c -- stage object visibility: Exe_FrameUpdateB 8002F1EC..8002F527 (Main Executable). Field
 * names are ours (Likely); the operations are read off the instructions.
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/stage_visibility.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Per frame, while a stage is loaded (also paused, and in overlay 3): the stage's colour state, its PRE step, an
 * on-screen test of every stage object's ORIGIN, then each visible object's matrices and node draw, then its POST step.
 *
 * g_StageObject (8008A2C8) points at the active stage record:
 *   +0x00 u8  stage kind (index into the per-stage tables below)
 *   +0x01 u8  object count n
 *   +0x08 u8* node counts per object (used when an object is skipped)
 *   +0x0C u8* per-object visibility result  (readable at runtime: the result of this routine)
 *   +0x10 s16* / +0x14 u8* node lists handed to Stage_DrawNodeList
 *   +0x20     first root object, next root at +0x9C
 *   +0x28 MATRIX[n], 0x20 bytes each  (translation at +0x14/+0x18/+0x1C, low halves)
 *   +0x30 per-object 0x10-byte records
 *   +0x5C draw parameters (g_DrawParamPtr), +0x7C colour matrix, +0x9C..+0x9E far colour
 */
typedef unsigned char  u8;
typedef signed char    s8;
typedef short          s16;
typedef unsigned short u16;
typedef int            s32;
typedef unsigned int   u32;
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef void (*StageStep)(u8 *object);

extern u8 *g_StageObject;                    /* 8008A2C8 */
extern u32 g_StageCullScale[];               /* 80052E1C: 0xC0000, stage 5 = 0x240000 */
extern StageStep g_StagePreDraw[];           /* 80052F44 [kind] */
extern StageStep g_StagePostDraw[];          /* 80052F78 [kind] */
extern s8  g_ShortyTunnelPhase;              /* 801E67D8, Shorty's stage overlay (steps 11..14) */
extern u8  g_Stage6Flag;                     /* 801E53C7 */
extern u8 *g_DrawParamPtr;                   /* 80060CB8 */
extern u8  g_CameraView[32];                 /* 8005E4D0 MATRIX */

void Stage_BeginFrame(u8 *stage);            /* 8002FC80 (Speculative name) */
void SetBackColor(int r, int g, int b);      /* 8004603C */
void SetColorMatrix(void *m);                /* 80045FAC */
void SetRotMatrix(void *m);                  /* 80045F4C */
void SetTransMatrix(void *m);                /* 80045FDC */
s32  RotTransPers(SVECTOR *v, s16 *sxy, s32 *p, s32 *flag);   /* 800460AC (GTE) */
void Stage_SetObjectMatrix(void *obj, void *matrix, void *record);   /* 80013430 (Speculative name) */
int  Stage_DrawNodeList(void *obj, s16 *nodes, u8 *flags);    /* 80029F04 (readable/mesh_draw.c) */

#define OBJ        g_StageObject
#define PTR(o)     (((struct { u8 at[o]; u8 *p; } *)OBJ)->p)

/* NONMATCHING (CC1PSX 2.95.2 -O2): 48 of 207 words, 20 bytes shorter. */
void Exe_FrameUpdateB(void)
{
    union { u8 b[0x60]; u32 w[0x18]; } vis;  /* sp+0x10 */
    s16 sxy[2];                              /* sp+0x70 */
    SVECTOR p;                               /* sp+0x78 */
    s32 depth, flag;                         /* sp+0x80, sp+0x84 */
    u32 K, otz, r, i, nodes;
    u8 *obj, *m;

    Stage_BeginFrame(OBJ);
    SetBackColor(OBJ[0x9C], OBJ[0x9D], OBJ[0x9E]);           /* far colour */
    SetColorMatrix(OBJ + 0x7C);
    g_StagePreDraw[OBJ[0]](OBJ);                /* the stage's own per-frame step (Shorty: 801DB430) */
    SetRotMatrix(g_CameraView);
    SetTransMatrix(g_CameraView);
    K = g_StageCullScale[OBJ[0]];

    for (i = 0; i < OBJ[1]; i++) {
        vis.b[i] = 0;
                      /* the object's ORIGIN, nothing else */
        p.vx = *(s16 *)(i * 32 + (u32)PTR(0x28) + 0x14);
        p.vy = *(s16 *)(i * 32 + (u32)PTR(0x28) + 0x18);
        p.vz = *(s16 *)(i * 32 + (u32)PTR(0x28) + 0x1C);
        otz = RotTransPers(&p, sxy, &depth, &flag);   /* with the camera loaded */
        if (otz - 0x60 >= 0x1000)            /* 8002F300: view z outside 96..4191 (OT units) */
            continue;
        if (flag < 0)                        /* 8002F318: ANY GTE error bit, see below */
            continue;
        r = K / otz;                         /* 8002F320: radius allowance */
        if (-(s32)r < sxy[0] && sxy[0] < (s32)(r + 0x200) &&
            -(s32)r < sxy[1] && sxy[1] < (s32)(r + 0xF0))
            vis.b[i] = 1;
    }
    switch (OBJ[0]) {
    case 5:                                  /* 8002F3D8: Shorty's tunnel, objects 4..7 */
        if (g_ShortyTunnelPhase)
            vis.w[1] = 0x01010101;
        break;
    case 6:                                  /* 8002F3F4 */
        if (g_Stage6Flag)
            { vis.b[1] = 1; vis.b[2] = 1; }
        break;
    case 12:                                 /* 8002F414 */
        vis.b[0] = 1;
        break;
    }

    i = 0;
    nodes = 0;
    for ( obj = PTR(0x20); obj; obj = *(u8 **)(obj + 0x9C), i++) {
        PTR(0x0C)[i] = vis.b[i];             /* 8002F44C */
        if (vis.b[i]) {
            g_DrawParamPtr = OBJ + 0x5C;
            Stage_SetObjectMatrix(obj, PTR(0x28) + i * 32, PTR(0x30) + i * 16);
            nodes += Stage_DrawNodeList(obj, (s16 *)PTR(0x10) + nodes, PTR(0x14) + nodes);
        } else {
            nodes += PTR(0x08)[i];
        }
    }
    g_StagePostDraw[OBJ[0]](OBJ);
}

/* The GTE FLAG test at 8002F318.
 *
 * RotTransPers returns the FLAG register in flag. Bit 31 is the OR of bits 30..23 and 18..13, so `flag < 0` rejects
 * an object for: x/y saturation (bits 14/13: the projected origin is beyond +-1024 and was clamped), IR1/IR2
 * saturation, SZ3 saturation, divide overflow (bit 17: view z under H/2) and MAC overflows. NOT for IR0 saturation
 * (bit 12) or IR3 (bit 22): corrected 2026-11-25 from retail bytes and the live retail trace, where most ACCEPTED
 * objects carry bit 12.
 * Inside the depth window (SZ3 >= 384 > H/2 = 192) the divide cannot overflow, so in practice the test rejects
 * origins whose projection left -1024..1023.
 *
 * Retail quirks kept: the visibility buffer is 0x60 bytes of the frame; an object count above it would overwrite the
 * frame's other locals (no stage has that many objects), and objects past the count in the root chain read
 * uninitialised bytes (the chain and the count agree on every stage).
 */
