/*
 * helicopter.c -- who stands where on BAG2 Robo-Z Gold's stage (stage kind 11, BUST2.BIN entry 241 item 0,
 * body 801DB1B8..801E65CC, BSS to 801EA098): the set-up, the giant's and the rider's base matrices, the helicopter's
 * whole life (hover, fly-by, attack reactions), its smoke, its light presets and the stage callbacks.
 * RETAIL RECONSTRUCTION 2026-12-22 from the untouched USA bytes (Ghidra, task-owned project); compiled and run against
 * the retail bytes by BAG2CE's tools/test_stage11_helicopter_decomp.py.
 *
 * How it works
 * ------------
 * One side is a giant standing in the sea, the other a 1/14 size dancer on a helicopter. g_Stage11Side is the GIANT's
 * side; the rider is always side ^ 1. A dancer is drawn through its side's base matrix (Side_SetBaseMatrix), so
 * seating is two matrices a frame (Stage11_Place):
 *   giant  identity, y -0x1B8;
 *   rider  the helicopter's own matrix (node 0 rotation, root object 0 translation) turned a quarter left or right.
 *
 * The helicopter (g_Heli) is a three-state machine (Stage11_HeliUpdate):
 *   0 hover   y = 0x686 + sin(phase) * 15 / 2048 (30 units up and down, phase + 0x32 a frame, a period of 82 frames),
 *             x = the giant's x -/+ 1500 (cos 0 = 4096; 4096 * 0x177 >> 10 = 1500), z = the giant's z + 700. It walks
 *             there in straight steps (Heli_Approach, 45 units a frame) and then stays. It turns to the camera.
 *   1 fly-by  the rider's solo, or his Fever: follows a stage camera path (Path_Follow) and faces the giant; one of
 *             three paths per solo, the order drawn at random when the stage loads.
 *   2 held    an attack moves it: the character overlays call Stage11_AttackStart / Stage11_AttackStep.
 *
 * Path_Follow is a fixed-point clock: position = frame << 12, step = (frames << 12) / duration, so a path of 60 keys
 * played in 120 ticks advances 2048 = half a key per tick, and the keys on both sides are blended with weights
 * 4096 - f and f (f = the low 12 bits).
 */
typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;

typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;
typedef struct { s16 x, y, w, h; } RECT;

typedef struct {                /* a stage model node, 0xB0 bytes (shorty_stage.h) */
    u8 pad00[0x28];
    MATRIX *local;              /* +0x28 */
    MATRIX world;               /* +0x2C (translation +0x40) */
    u8 pad4c[0x64];
} StageNode;

typedef struct {                /* *g_StageObject */
    u8 kind, roots, nodes, pad03;
    u8 pad04[0x0C];
    s16 *ot_bias;               /* +0x10 per root object */
    u8 *draw;                   /* +0x14 per root object: 0 = not drawn */
    u8 pad18[8];
    StageNode *node;            /* +0x20 */
    u8 pad24[4];
    MATRIX *object;             /* +0x28 per root object */
    u8 pad2c[0x78];
    u16 **path;                 /* +0xA4 the stage's camera paths; path[0] = its key count */
} StageRecord;

typedef struct {                /* the parts of an actor the stage reads */
    u8 pad00[4];
    s8 id;                      /* +0x04 character id (11 = Robo-Z Gold) */
    u8 pad05[0x14D3];
    s32 base_x, base_y, base_z; /* +0x14D8 base matrix translation */
    u8 pad14e4[0x40];
    s32 spawn_x, spawn_y, spawn_z;   /* +0x1524 */
} Actor;

typedef struct { Actor *actor; s32 pad; } ActorSlot;

typedef struct {
    SVECTOR pos;                /* +0x00 */
    SVECTOR rot;                /* +0x08 pitch, yaw, 0xF800 */
    s32 scale[3];               /* +0x10 */
    u8 pad1c[4];
    s16 speed;                  /* +0x20 */
    s16 f22;
    s16 state;                  /* +0x24 0 hover, 1 fly-by, 2 held by an attack */
    s16 arrived;                /* +0x26 */
    u8 pad28[2];
    s16 f2a;
    u8 pad2c[2];
    s16 hit;                    /* +0x2E an attack is moving it */
    s16 smoke_count;            /* +0x30 */
    s16 lift;                   /* +0x32 height an attack takes back in 30 ticks */
    s16 fall;                   /* +0x34 upward speed of the knock-out arc */
} Heli;

typedef struct {                /* 0x18 bytes: a smoke puff */
    SVECTOR pos;                /* +0x00 */
    s16 vx, vy;                 /* +0x08 (attack smoke: step, palette) */
    s16 a, b;                   /* +0x0C (attack smoke: brightness, size) */
    s16 step;                   /* +0x10 */
    s16 bright;                 /* +0x12 (attack smoke: alive) */
    s16 size;                   /* +0x14 */
    s16 alive;                  /* +0x16 */
} Smoke;

typedef struct { u8 pad[0x0E]; u8 u, v; u8 pad10[4]; u16 clut; u16 tpage; u8 pad18[0x10]; s16 x, y; u8 pad2c[4]; } TimRow;
typedef struct { s16 u, v, w, h; } SmokeRect;
typedef struct { u8 b[8]; } Bytes8;

extern StageRecord *g_StageObject;      /* 8008A2C8 */
extern s16 g_GameType;                  /* 8005E6A4 */
extern s32 g_FrameStep;                 /* 8006EE8C */
extern u32 *g_OrderingTable;            /* 8006EE88 */
extern MATRIX g_CameraView;             /* 8005E4D0 */
extern s32 g_CameraPos[3];              /* 8005E538 */
extern MATRIX g_IdentityMatrix;         /* 80052000 */
extern s16 g_SinTable[0x1400];          /* 8004F800 */
extern ActorSlot g_Actors[2];           /* 80060E30 */
extern s8  g_ActiveSide;                /* 8005FBB8 */
extern s16 g_SectionBeat;               /* 8005F7C0 beat index of the section */
extern s16 g_BeatTime[1];               /* 8005F7E0 ticks at which each beat falls */
extern s16 g_SectionBeats;              /* 8005FB48 */
extern u8  g_SectionTurn;               /* 8005FB4A 0 intro, 1 side 0 solos, 2 side 1 solos, 3 both */
extern u8  g_SongTail;                  /* 8005FB5C */
extern u8  g_FeverSide;                 /* 8005FB89 side + 1 */
extern u8  g_SoloCount;                 /* 8005FBA0 */
extern u8  g_HoldFlag;                  /* 8005FBCA */
extern u8  g_ResultPhase;               /* 8005FC06 */
extern u8  g_StageFreeze;               /* 8005FC07 */
extern u8  g_Fever;                     /* 8005FC81 */

extern TimRow g_SmokeTim;               /* 80055FCC */
extern u16 g_SparkSmokeClut;            /* 80056070 */
extern s16 g_ScrollSrc[2];              /* 80055DDC */
extern s16 g_ScrollDst[2];              /* 80055E0C */
extern s16 g_WindowSrc[2];              /* 80055DD4 */
extern s16 g_WindowDst[2];              /* 80055E04 */

extern s8  g_Stage11Side;               /* 801EA08C the giant's side */
extern Heli g_Heli;                     /* 801E681C */
extern Smoke g_AttackSmoke[20];         /* 801E7AFC */
extern Smoke g_EngineSmoke[20];         /* 801E947C */
extern u16 g_SmokeParity;               /* 801E680E */
extern u16 g_SmokeNode;                 /* 801E6810 */
extern s32 g_FlyTime;                   /* 801E65D4 */
extern s16 g_FlyPath;                   /* 801E65D8 */
extern u16 g_HoverPhase;                /* 801E65DA */
extern u16 g_RotorAngle;                /* 801E65DC */
extern u16 g_EngineSmokeTick;           /* 801E65DE */
extern u8  g_S11Flags[14];              /* 801EA050 */
extern s8  g_HeliBurning;               /* 801EA05B */
extern s8  g_FlyStarted;                /* 801EA05C */
extern s8  g_FeverFlyStarted;           /* 801EA05D */
extern s8  g_LightRequest;              /* 801EA060 */
extern VECTOR g_PathPos;                /* 801EA06C */
extern u32 g_PathClock;                 /* 801EA07C */
extern s32 g_PathStep;                  /* 801EA080 */
extern s8  g_PathOn;                    /* 801EA084 */
extern s32 g_RiderYaw;                  /* 801EA088 */
extern s8  g_SoloPath[4];               /* 801EA090 path per solo; [3] = the Fever's */
extern u16 *g_PathKeys;                 /* 801EA094 */

extern const s16 k_FarNodes[5];         /* 801DB1BC 47, 46, 32, 34, 45 */
extern const u8  k_SoloOrders[18];      /* 801DB1C8 the six orders of {0, 1, 2} */
extern const s16 k_FlyPaths[5];         /* 801DB1DC 19..23 */
extern const SmokeRect k_SmokeRects[15];   /* 801E64B4 */
extern u32 *k_LightColour[3];           /* 801E65A8 */
extern u8  *k_LightMatrix[3];           /* 801E65B4 */
extern u32 *k_LightParam[3];            /* 801E65C0 */
extern u32 g_SideLightA[2];             /* 801E6340 */
extern u32 g_SideLightB[2][8];          /* 801E6368 */
extern u32 g_SideLightC[2][6];          /* 801E63C0 */
extern u8 k_LightsSide1_A[1];           /* 801E61D4 */
extern u8 k_LightsSide1_B[1];           /* 801E61E0 */
extern u8 k_LightsSide1_C[1];           /* 801E6240 */
extern u8 k_LightsSide0_A[1];           /* 801E6288 */
extern u8 k_LightsSide0_B[1];           /* 801E6294 */
extern u8 k_LightsSide0_C[1];           /* 801E62F4 */

extern u32 g_LightTargetParam[18];      /* 80060710 */
extern MATRIX g_LightTargetMatrix[3];   /* 80060758 */
extern u32 g_LightTimeA[3];             /* 800607B8 */
extern u32 g_LightTimeB[3];             /* 800607C8 */
extern u32 g_LightTargetColour[3];      /* 800607D8 */
extern u32 g_LightTimeC[3];             /* 800607E8 */
extern u32 g_LightElapsedA[3];          /* 800608A0 */
extern u32 g_LightElapsedB[3];          /* 800608B0 */
extern u32 g_LightElapsedC[3];          /* 800608D0 */

s32  rand(void);                                             /* 8004B5DC */
s32  ratan2(s32 y, s32 x);                                   /* 8004765C */
s32  SquareRoot0(s32 v);                                     /* 800452DC */
void RotMatrixX(s32 a, MATRIX *m);                           /* 80046AEC */
void RotMatrixY(s32 a, MATRIX *m);                           /* 80046C8C */
void SetRotMatrix(MATRIX *m);                                /* 80045F4C */
void SetTransMatrix(MATRIX *m);                              /* 80045FDC */
void LoadAverage12(VECTOR *a, VECTOR *b, s32 p, s32 q, VECTOR *out);   /* 800479DC */
s32  MoveImage(RECT *r, s32 x, s32 y);                       /* 800482F4 */
void Copy32Bytes(void *dst, const void *src);                /* 8001F0C8 */
void CameraPath_ReadKey(u16 *path, u32 key, void *pos, void *rot, void *extra, s32 mirror);   /* 80014124 */
void Side_SetBaseMatrix(s32 side, MATRIX *m);                /* 8002B63C */
void Light_Update(void);                                     /* 80022D48 */
void Light_SetStageLights(void *a, void *b, void *c);        /* 80023504 */
void Sprite3D_DrawFT4(u8 r, u8 g, u8 b, void *pos, u8 u0, u8 v0, u16 clut,   /* 8002DDE4 */
                      s16 u1, s16 v1, u16 tpage, s16 size, s32 abr, u32 *ot);

/* the rest of the overlay's set-up and effects, called through their interfaces (not reconstructed here) */
void S11_InitFlags(void);               /* 801DBD20 */
void S11_InitJets(void);                /* 801DCA94 */
void *S11_InitWaves(void *arena);       /* 801DED78 */
void S11_InitSlot(s32 i);               /* 801E0F24 */
void S11_Init0484(void);                /* 801E0484 */
void S11_InitDBA0(void);                /* 801DDBA0 */
void S11_Init257C(void);                /* 801E257C */
void S11_Init19A4(void);                /* 801E19A4 */
void S11_Init2FEC(void);                /* 801E2FEC */
void S11_Init3380(void);                /* 801E3380 */
void S11_Init4488(void);                /* 801E4488 */
void S11_Init4D18(void);                /* 801E4D18 */
void S11_Init57CC(void);                /* 801E57CC */
void Stage11_EffectsUpdate(void);       /* 801DB990 */

void *Stage11_Setup(StageRecord *stage, void *arena);        /* 801DB290 */
void Stage11_Place(StageRecord *stage);                      /* 801DB7CC */
void Stage11_PostDrawBody(void);                             /* 801DBD18 */
void Heli_Reset(void);                                       /* 801DC0E4 */
void Stage11_HeliUpdate(void);                               /* 801DC22C */
void AttackSmoke_Spawn(SVECTOR *pos, s8 light);              /* 801DD430 */
void AttackSmoke_Draw(void);                                 /* 801DD534 */
s32  Heli_Approach(s16 x, s16 z, s16 tx, s16 tz, s16 *out, s16 n);   /* 801DDA4C */
Bytes8 Heli_FaceCamera(SVECTOR *from, SVECTOR *to);          /* 801DFD84 */
void Heli_ScrollTextures(void);                              /* 801E1790 */
void Stage11_SetLightPreset(s8 preset, s32 frames);          /* 801E3A5C */
void Stage11_AttackStart(s32 what);                          /* 801E3C1C */
s32  Stage11_AttackStep(u8 what, SVECTOR *pos, s32 unused, u8 n);    /* 801E3C78 */
void EngineSmoke_Reset(void);                                /* 801E3F20 */
void EngineSmoke_Spawn(void);                                /* 801E4008 */
void EngineSmoke_Draw(void);                                 /* 801E40D8 */
s32  Path_Follow(u16 *path, s32 frames, u8 mirror);          /* 801E428C */
void Path_ReadKey(u16 *path, u32 key, u8 mirror);            /* 801E4450 */

#define SEAT_X ((g_SinTable[0x400] * 0x177) >> 10)      /* 1500 */
#define SEAT_Z ((g_SinTable[0] * 0x177) >> 10)          /* 0 */

/* ---- callbacks --------------------------------------------------------------------------------------------- */
void Stage11_UpdateCallback(StageRecord *stage) { Stage11_Place(stage); }          /* 801E6050 */
void Stage11_PreDrawCallback(void) { Stage11_EffectsUpdate(); Light_Update(); }    /* 801E6070 */
void Stage11_PostDrawCallback(void) { Stage11_PostDrawBody(); }                    /* 801E6098 */
void Stage11_PostDrawBody(void) { }

/* 801E612C: arena in, arena out */
void *Stage11_InitCallback(void *arena)
{
    arena = Stage11_Setup(g_StageObject, arena);
    if (g_Stage11Side == 1)
        Light_SetStageLights(k_LightsSide1_A, k_LightsSide1_B, k_LightsSide1_C);
    else
        Light_SetStageLights(k_LightsSide0_A, k_LightsSide0_B, k_LightsSide0_C);
    return arena;
}

/* ---- 801DB290: set-up ---------------------------------------------------------------------------------------- */
void *Stage11_Setup(StageRecord *stage, void *arena)
{
    void *end;
    s32 i;

    /* who is the giant: the CPU in a 1P match; in VS side 0 only when he alone is Robo-Z Gold; else the active side */
    g_Stage11Side = 1;
    if (g_GameType == 2) {
        if (g_Actors[0].actor->id == 11 && g_Actors[1].actor->id != 11)
            g_Stage11Side = 0;
    } else if (g_GameType < 3) {
        if (g_GameType == 1 && g_ActiveSide != 0)
            g_Stage11Side = 0;
    } else if (g_GameType < 5) {
        g_Stage11Side = g_ActiveSide;
    }

    S11_InitFlags();
    Heli_Reset();
    S11_InitJets();
    end = S11_InitWaves(arena);
    for (i = 0; i < 16; i++)
        S11_InitSlot(i);
    S11_Init0484();
    S11_InitDBA0();
    S11_Init257C();
    S11_Init19A4();
    S11_Init2FEC();
    S11_Init3380();
    S11_Init4488();
    S11_Init4D18();
    S11_Init57CC();
    for (i = 0; i < 14; i++)
        g_S11Flags[i] = 0;
    g_LightRequest = 0;
    g_RiderYaw = 0;

    if (g_GameType == 3 || g_GameType == 4) {           /* one dancer only: no helicopter */
        g_StageObject->draw[0] = 0;
        g_StageObject->draw[5] = 0;
        g_StageObject->draw[1] = 0;
    }
    for (i = 0; i < 5; i++)
        g_StageObject->ot_bias[k_FarNodes[i]] = 0x32;
    g_StageObject->ot_bias[42] = 0x32;
    g_StageObject->ot_bias[0] = 10;
    g_StageObject->ot_bias[5] = 10;
    g_StageObject->ot_bias[1] = 10;

    if (g_Stage11Side == 0) {                           /* the light set-ups are stored for a giant on side 1 */
        u32 t;

        t = g_SideLightA[0]; g_SideLightA[0] = g_SideLightA[1]; g_SideLightA[1] = t;
        for (i = 0; i < 8; i++) {
            t = g_SideLightB[0][i]; g_SideLightB[0][i] = g_SideLightB[1][i]; g_SideLightB[1][i] = t;
        }
        for (i = 0; i < 6; i++) {
            t = g_SideLightC[0][i]; g_SideLightC[0][i] = g_SideLightC[1][i]; g_SideLightC[1][i] = t;
        }
    }
    return end;
}

/* ---- 801DB7CC: the two base matrices, every frame ------------------------------------------------------------- */
void Stage11_Place(StageRecord *stage)
{
    MATRIX rider, giant;
    s32 rider_side;

    if ((u32)(g_GameType - 3) >= 2)
        Stage11_HeliUpdate();
    rider = g_IdentityMatrix;
    giant = g_IdentityMatrix;
    if ((u32)(g_GameType - 1) >= 2) {                   /* no rider: the giant alone */
        rider.t[1] = -0x1B8;
        Side_SetBaseMatrix(g_Stage11Side != 0, &rider);
        return;
    }
    *(s32 *)&rider.m[0][0] = *(s32 *)&stage->node[0].local->m[0][0];
    *(s32 *)&rider.m[0][2] = *(s32 *)&stage->node[0].local->m[0][2];
    *(s32 *)&rider.m[1][1] = *(s32 *)&stage->node[0].local->m[1][1];
    *(s32 *)&rider.m[2][0] = *(s32 *)&stage->node[0].local->m[2][0];
    *(s32 *)&rider.m[2][2] = *(s32 *)&stage->node[0].local->m[2][2];
    rider.t[0] = stage->object[0].t[0];
    rider.t[1] = stage->object[0].t[1];
    rider.t[2] = stage->object[0].t[2];
    giant.t[1] = -0x1B8;
    rider_side = g_Stage11Side != 1;
    RotMatrixY(g_RiderYaw + (rider_side ? 0xC00 : 0x400), &rider);
    Side_SetBaseMatrix(rider_side, &rider);
    Side_SetBaseMatrix(!rider_side, &giant);
}

/* ---- the helicopter ------------------------------------------------------------------------------------------- */
/* 801DC0E4 */
void Heli_Reset(void)
{
    s32 i, order;

    g_Heli.pos.vx = g_Heli.pos.vy = g_Heli.pos.vz = 0;
    g_Heli.rot.vx = g_Heli.rot.vy = g_Heli.rot.vz = 0;
    g_Heli.scale[0] = g_Heli.scale[1] = g_Heli.scale[2] = 0x1000;
    g_Heli.speed = 0x2D;
    g_Heli.f22 = 0;
    g_Heli.state = 0;
    g_Heli.hit = 0;
    g_Heli.arrived = 0;
    g_Heli.f2a = 0;
    order = rand() % 6;
    for (i = 0; i < 3; i++)
        g_SoloPath[i] = k_SoloOrders[order * 3 + i];
    g_SoloPath[3] = 3;
    EngineSmoke_Reset();
}

static void heli_beside_giant(s16 *x, s16 *z)
{
    Actor *giant = g_Stage11Side == 1 ? g_Actors[1].actor : g_Actors[0].actor;

    *x = g_Stage11Side == 1 ? giant->base_x - SEAT_X : giant->base_x + SEAT_X;
    *z = giant->base_z - SEAT_Z + 700;
}

static void copy_rotation(MATRIX *d)                    /* the five rotation words of the identity */
{
    s32 i;

    for (i = 0; i < 5; i++)
        ((u32 *)d)[i] = ((u32 *)&g_IdentityMatrix)[i];
}

/* 801DC22C */
void Stage11_HeliUpdate(void)
{
    SVECTOR to;
    s32 i, solo = 0, done;
    MATRIX *body;

    if (g_Fever == 1) {
        if (g_FeverFlyStarted == 0 && g_FeverSide - 1 == (s8)(g_Stage11Side ^ 1)) {   /* the rider's Fever */
            g_FeverFlyStarted = g_Fever;
            g_Heli.state = 1;
            g_FlyPath = g_SoloPath[3];
            g_PathOn = 0;
            g_FlyTime = g_BeatTime[g_SectionBeat + 45] - g_BeatTime[g_SectionBeat - 1];
        }
    } else {
        if (g_Stage11Side == 1)
            solo = g_SectionTurn == 1;
        else if (g_SectionTurn == 2)
            solo = 1;
        if (g_SectionTurn == 3 && g_FlyStarted == 0) {
            g_Heli.state = 0;
            if (g_Heli.hit == 1) {                      /* shot down before both dance again: it burns */
                g_HeliBurning = 1;
                g_Heli.state = 2;
            }
        }
        if (solo && g_FlyStarted == 0) {
            s32 start = g_BeatTime[g_SectionBeat - 1];

            g_FlyStarted = 1;
            g_Heli.state = 1;
            g_FlyPath = g_SoloPath[g_SoloCount - 1];
            g_FlyTime = g_BeatTime[g_SectionBeat + g_SectionBeats - 1] - start;
            if (g_SongTail != 0) {
                g_FlyPath = 4;
                g_FlyTime = g_BeatTime[g_SectionBeat + 31] - start;
            }
            g_PathOn = 0;
        }
    }

    if (g_Heli.state == 0) {
        s16 x, z;

        g_RiderYaw = 0x800;
        g_Heli.pos.vy = (g_SinTable[g_HoverPhase & 0xFFF] * 15 >> 11) + 0x686;
        g_HoverPhase = (g_HoverPhase + 0x32) & 0xFFF;
        heli_beside_giant(&x, &z);
        if (g_Heli.arrived == 0 && g_HoldFlag == 0)
            g_Heli.arrived = Heli_Approach(g_Heli.pos.vx, g_Heli.pos.vz, x, z, &g_Heli.pos.vx, g_Heli.speed);
        if (g_HoldFlag == 0 && (g_SectionTurn == 3 || g_SectionTurn == 0 || g_ResultPhase == 0)) {
            to.vx = g_CameraPos[0];
            to.vy = g_CameraPos[1];
            to.vz = g_CameraPos[2];
            *(Bytes8 *)&g_Heli.rot = Heli_FaceCamera(&g_Heli.pos, &to);
            body = g_StageObject->node[0].local;
            Copy32Bytes(body, &g_IdentityMatrix);
            RotMatrixY((g_Stage11Side == 1 ? 0x800 : 0x1000) - g_Heli.rot.vy, body);
        }
    } else if (g_Heli.state == 1) {
        Actor *giant;

        done = 0;
        g_RiderYaw = 0;
        if (g_StageFreeze != 1)
            done = Path_Follow(g_StageObject->path[k_FlyPaths[g_FlyPath]], g_FlyTime, g_Stage11Side ^ 1);
        giant = g_Actors[g_Stage11Side].actor;
        g_Heli.pos.vx = g_PathPos.vx;
        g_Heli.pos.vz = g_PathPos.vz;
        g_Heli.pos.vy = g_PathPos.vy;
        to.vx = giant->spawn_x;
        to.vy = giant->spawn_y;
        to.vz = giant->spawn_z;
        *(Bytes8 *)&g_Heli.rot = Heli_FaceCamera(&g_Heli.pos, &to);
        body = g_StageObject->node[0].local;
        Copy32Bytes(body, &g_IdentityMatrix);
        RotMatrixY((g_Stage11Side == 1 ? -0x800 : 0) - g_Heli.rot.vy, body);
        if (done == 1) {
            heli_beside_giant(&g_Heli.pos.vx, &g_Heli.pos.vz);
            g_Heli.pos.vy = 0x6A4;
            g_Heli.state = 0;
            g_FlyStarted = 0;
        }
        g_Heli.arrived = 0;
    }

    g_StageObject->object[0].t[0] = g_Heli.pos.vx;
    g_StageObject->object[0].t[1] = g_Heli.pos.vy;
    g_StageObject->object[0].t[2] = g_Heli.pos.vz;
    copy_rotation(g_StageObject->node[5].local);        /* the main rotor turns about Y, the tail rotor about X */
    RotMatrixY((s16)g_RotorAngle, g_StageObject->node[5].local);
    copy_rotation(g_StageObject->node[1].local);
    RotMatrixX((s16)g_RotorAngle, g_StageObject->node[1].local);
    g_RotorAngle = (g_RotorAngle + g_FrameStep * 0x20) & 0xFFF;
    if (g_HeliBurning == 1) {
        g_EngineSmokeTick = (g_EngineSmokeTick + 1) & 3;
        if (g_EngineSmokeTick == 0)
            for (i = 0; i < 2; i++)
                EngineSmoke_Spawn();
    }
    EngineSmoke_Draw();
    Heli_ScrollTextures();
    AttackSmoke_Draw();
}

/* 801DDA4C: n unit steps along the straight line to (tx, tz), a Bresenham walk; 1 when the longer axis is done */
s32 Heli_Approach(s16 x, s16 z, s16 tx, s16 tz, s16 *out, s16 n)
{
    s16 dx = tx - x, dz = tz - z, sx = 1, sz = 1, err = 0, i;

    if (dx < 0) { sx = -1; dx = -dx; }
    if (dz < 0) { sz = -1; dz = -dz; }
    for (i = 0; i < n; i++) {
        if (dx < dz) {
            if (i <= dz) {
                z += sz;
                err += dx;
                if (err >= dz) { x += sx; err -= dz; }
            }
        } else if (i <= dx) {
            x += sx;
            err += dz;
            if (err >= dx) { z += sz; err -= dx; }
        }
    }
    out[0] = x;
    out[2] = z;
    return i >= dz && i >= dx;
}

/* 801DFD84: the pitch and yaw that look from `from` to `to` */
Bytes8 Heli_FaceCamera(SVECTOR *from, SVECTOR *to)
{
    s16 dx = to->vx - from->vx, dz = to->vz - from->vz, dy = to->vy - from->vy;
    SVECTOR r;

    r.vx = -ratan2(dy, SquareRoot0(dx * dx + dz * dz));
    r.vy = ratan2(dz, dx);
    r.vz = 0xF800;
    return *(Bytes8 *)&r;
}

/* 801E1790: the sea's reflection on the hull and the window strip: two VRAM copies picked by the heading */
void Heli_ScrollTextures(void)
{
    RECT a, b;

    a.w = 14;
    a.h = 35;
    a.x = (((0x1000 - (g_Heli.rot.vy & 0xFFF)) * 199) >> 14) + g_ScrollSrc[0];
    a.y = g_ScrollSrc[1] + 0xAF;
    MoveImage(&a, g_ScrollDst[0], g_ScrollDst[1] + 0xBD);
    b.w = 16;
    b.h = 1;
    b.y = g_WindowSrc[1] + 6;
    b.x = g_WindowSrc[0];
    MoveImage(&b, g_WindowDst[0], g_WindowDst[1] + 7);
}

/* ---- attacks on the rider (called from the character overlays) ------------------------------------------------- */
/* 801E3C1C */
void Stage11_AttackStart(s32 what)
{
    Heli *h = &g_Heli;

    switch (what) {
    case 0:
        break;
    case 1:
        h->fall = 100;
        break;
    case 2:
        h->lift = 100;
        h->fall = 0;
        break;
    case 4:
        h->smoke_count = 0;
        break;
    }
}

/* 801E3C78: one frame of the reaction; 1 when it is over */
s32 Stage11_AttackStep(u8 what, SVECTOR *pos, s32 unused, u8 n)
{
    switch (what) {
    case 0:
        g_Heli.scale[0] = g_Heli.scale[1] = g_Heli.scale[2] = 0x1000;
        g_Heli.arrived = 0;
        g_Heli.hit = 0;
        return 0;
    case 1: {                                           /* knocked away: a thrown arc, spinning */
        MATRIX *body = g_StageObject->node[0].local;

        Copy32Bytes(body, &g_IdentityMatrix);
        g_Heli.pos.vx += g_Stage11Side == 1 ? -50 : 50;
        g_Heli.pos.vy -= g_Heli.fall;
        g_Heli.fall -= g_FrameStep * 2;
        g_Heli.rot.vy += 0x80;
        RotMatrixY(-g_Heli.rot.vy, body);
        g_SmokeParity = (g_SmokeParity + 1) & 1;
        if (g_SmokeParity == 0)
            AttackSmoke_Spawn(&g_Heli.pos, 0);
        g_Heli.hit = 1;
        if (g_Heli.pos.vy <= 0x6A4)
            return 0;
        g_Heli.arrived = 0;
        g_Heli.hit = 0;
        return 1;
    }
    case 2:                                             /* pulled to a height, then back up in 30 ticks */
        g_Heli.state = 2;
        g_Heli.hit = 1;
        if (n == 0) {
            g_Heli.pos.vy = pos->vy;
            g_Heli.lift = g_Heli.pos.vy - 0x6A4;
        } else {
            g_Heli.pos.vy -= g_Heli.lift * g_FrameStep / 30;
            if ((s16)g_SmokeParity == 0)
                g_Heli.fall++;
            if (g_Heli.pos.vy < 0x6A4) {
                g_Heli.arrived = 0;
                g_Heli.hit = 0;
                return 1;
            }
        }
        g_SmokeParity = (g_SmokeParity + 1) & 1;
        if (g_SmokeParity == 0)
            AttackSmoke_Spawn(&g_Heli.pos, 0);
        return 0;
    case 4:                                             /* n puffs of smoke, one every second frame */
        g_Heli.hit = 1;
        g_SmokeParity = (g_SmokeParity + 1) & 1;
        if (g_SmokeParity != 0)
            return 0;
        AttackSmoke_Spawn(&g_Heli.pos, 0);
        g_Heli.smoke_count++;
        if (g_Heli.smoke_count < n)
            return 0;
        g_Heli.hit = 0;
        g_Heli.smoke_count = 0;
        return 1;
    }
    return 0;
}

/* ---- smoke ----------------------------------------------------------------------------------------------------- */
/* 801DD430 */
void AttackSmoke_Spawn(SVECTOR *pos, s8 light)
{
    s32 i;

    for (i = 0; i < 20; i++) {
        Smoke *p = &g_AttackSmoke[i];

        if (p->bright != 0)
            continue;
        p->pos.vx = pos->vx + (rand() & 0x1FF);
        p->pos.vy = pos->vy + (rand() & 0x1FF);
        p->pos.vz = pos->vz + (rand() & 0x1FF);
        p->a = 0x82;
        p->b = 0x118;
        p->vx = 0;
        p->vy = 0;
        p->bright = 1;
        g_LightRequest = light;
        if (light == 1) {
            Stage11_SetLightPreset(2, 1);
            g_LightRequest = 2;
        }
        return;
    }
}

static void draw_smoke(Smoke *p, u8 c, s32 step, u16 clut, s16 size)
{
    const SmokeRect *r = &k_SmokeRects[step];

    Sprite3D_DrawFT4(c, c, c, p, g_SmokeTim.u + (u8)r->u, g_SmokeTim.v + (u8)r->v, clut,
                     g_SmokeTim.u + (u16)r->w, g_SmokeTim.v + (u16)r->h, g_SmokeTim.tpage, size, 2,
                     g_OrderingTable - 0x40);
}

/* 801DD534 */
void AttackSmoke_Draw(void)
{
    s32 i;

    if (g_LightRequest == 2) {
        Stage11_SetLightPreset(g_Stage11Side ^ 1, 0x20);
        g_LightRequest = 0;
    }
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 20; i++) {
        Smoke *p = &g_AttackSmoke[i];

        if (p->bright != 1)
            continue;
        draw_smoke(p, p->a, p->vx, g_SmokeTim.clut + p->vy * 0x40, p->b);
        p->vx++;
        p->vy++;
        p->a -= 8;
        p->b++;
        if (p->vx == 15)
            p->bright = 0;
    }
}

/* 801E3F20 */
void EngineSmoke_Reset(void)
{
    s32 i;

    for (i = 0; i < 15; i++) {
        Smoke *p = &g_EngineSmoke[i];
        s32 a;

        p->pos.vx = p->pos.vy = p->pos.vz = 0;
        a = (rand() % 64 - 32) & 0xFFF;
        p->bright = 0x80;
        p->a = 0;
        p->step = 0;
        p->size = 0xFF;
        p->alive = 0;
        p->vx = g_SinTable[a] * 15 >> 12;
        p->vy = g_SinTable[a + 0x400] * 15 >> 12;
    }
}

/* 801E4008: from the two rotor hubs in turn */
void EngineSmoke_Spawn(void)
{
    s32 i;

    for (i = 0; i < 20; i++) {
        Smoke *p = &g_EngineSmoke[i];

        if (p->alive == 0) {
            MATRIX *hub = &g_StageObject->node[g_SmokeNode == 0 ? 5 : 3].world;

            p->pos.vx = hub->t[0];
            p->pos.vy = hub->t[1];
            p->pos.vz = hub->t[2];
            p->step = 0;
            p->bright = 100;
            p->size = 0x20;
            p->alive = 1;
            g_SmokeNode = (g_SmokeNode + 1) & 1;
            return;
        }
    }
}

/* 801E40D8 */
void EngineSmoke_Draw(void)
{
    s32 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 15; i++) {
        Smoke *p = &g_EngineSmoke[i];

        if (p->alive != 1)
            continue;
        draw_smoke(p, p->bright, p->step, g_SparkSmokeClut + 0x2C0, p->size);
        p->pos.vx += p->vx;
        p->pos.vy += p->vy;
        p->step++;
        p->size += 2;
        p->bright -= 4;
        if (p->bright < 0)
            p->bright = 0;
        if (p->step == 15)
            p->alive = 0;
    }
}

/* ---- lights ---------------------------------------------------------------------------------------------------- */
/* 801E3A5C: fade the three stage lights to a preset in `frames` */
void Stage11_SetLightPreset(s8 preset, s32 frames)
{
    s32 i, j;

    for (i = 0; i < 3; i++) {
        Copy32Bytes(&g_LightTargetMatrix[i], k_LightMatrix[preset] + i * 0x20);
        for (j = 0; j < 6; j++)
            g_LightTargetParam[i * 6 + j] = k_LightParam[preset][i * 6 + j];
        g_LightTargetColour[i] = k_LightColour[preset][i];
        g_LightElapsedC[i] = 0;
        g_LightTimeC[i] = frames;
        g_LightElapsedA[i] = 0;
        g_LightTimeA[i] = frames;
        g_LightElapsedB[i] = 0;
        g_LightTimeB[i] = frames;
    }
}

/* ---- the camera path player ------------------------------------------------------------------------------------- */
/* 801E4450: a key's position into g_PathPos (its rotation and lens are not used) */
void Path_ReadKey(u16 *path, u32 key, u8 mirror)
{
    s32 rot[4], extra[2];

    CameraPath_ReadKey(path, key, &g_PathPos, rot, extra, mirror);
}

/* 801E428C: 1 on the call that ends the path */
s32 Path_Follow(u16 *path, s32 frames, u8 mirror)
{
    u32 f;

    if (g_PathOn == 0) {
        if (path != 0) {
            g_PathClock = 0;
            g_PathStep = frames > 0 ? (s32)((u32)*path << 12) / frames : -frames;
            g_PathOn = 1;
            g_PathKeys = path;
        }
    } else if (g_PathOn != 1) {
        return 0;
    }
    f = g_PathClock & 0xFFF;
    if (f == 0 || (g_PathClock >> 12) >= (u32)(*g_PathKeys - 1)) {
        Path_ReadKey(g_PathKeys, g_PathClock >> 12, mirror);
    } else {
        VECTOR prev;

        Path_ReadKey(g_PathKeys, g_PathClock >> 12, mirror);
        prev = g_PathPos;
        Path_ReadKey(g_PathKeys, (g_PathClock >> 12) + 1, mirror);
        LoadAverage12(&prev, &g_PathPos, 0x1000 - f, f, &g_PathPos);
    }
    g_PathClock += g_PathStep * g_FrameStep;
    if ((g_PathClock >> 12) >= *g_PathKeys) {
        g_PathKeys = 0;
        g_PathOn = 0;
        return 1;
    }
    return 0;
}
