/*
 * movers.c -- everything that moves by itself on Robo-Z Gold's stage (stage kind 11; BUST2.BIN entry 241
 * item 0, DBI_ body at 801DB1B8): runners, cars, the siren car, hovering craft, missile ships and their missiles,
 * search beams, lights, falling debris, planes, the launch that breaks the ground open, and its rings of light.
 * RETAIL RECONSTRUCTION. Behaviour checked against the retail bytes on generated states (README.md in this folder).
 * Byte-exact with CC1PSX 2.95.2 -O2 -G0: HoverCraft,
 * MissileShips, LightRings, Runner_Start, SearchBeams, Cars, DebrisFires, PlaneSmoke. NONMATCHING (best words of all):
 * Missiles 26/123, MissileSmoke 3/133, Launch 3/350, Runners 4/259, SceneryLights 5/184, SirenCar 12/405, Debris 54/116,
 * Planes 29/210; registers and instruction order differ.
 *
 * How it works
 * ------------
 * The pre-draw pass 801DB990 calls these routines once per picture. Each owns a small table of records and steps them: a
 * walk towards a point (Heli_Approach: n unit steps per call), a fall whose speed grows by a constant, a phase into the
 * 4096-step sine table. Things with a model of their own only write its place; the executable draws it later. The others
 * add their sprites here. Nearly all steps are "per picture", not "per refresh": only what is multiplied by g_FrameStep
 * keeps its speed at another picture rate.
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
typedef struct { s16 vx, vy, vz, pad; } Turn;                   /* returned in memory: pitch, yaw, 0xF800 */

typedef struct { u8 pad00[4]; SVECTOR *vertex; } Mesh;
typedef struct {                /* 0xB0: one object of the stage's model */
    u8 pad00[0x28];
    MATRIX *turn;               /* +0x28 */
    u8 pad2c[0x14];
    s32 at[3];                  /* +0x40 where it was drawn last */
    u8 pad4c[0x40];
    Mesh *mesh;                 /* +0x8C */
    u8 pad90[0x20];
} StageNode;
typedef struct {
    u8 pad00[0x14];
    u8 *shown;                  /* +0x14 one byte per object */
    u8 pad18[8];
    StageNode *node;            /* +0x20 */
    u8 pad24[4];
    MATRIX *place;              /* +0x28 */
    VECTOR *start;              /* +0x2C where a place was at the start */
} StageRecord;

typedef struct { u8 pad00[0xE]; u8 u, v; u8 pad10[4]; u16 clut, tpage; } StageTexture;
typedef struct { u16 u0, v0, w, h; } TextureRect;

typedef struct {                /* 0x20 */
    SVECTOR at;
    u8 pad08[8];
    s16 speed;                  /* +0x10 */
    s16 fall;                   /* +0x12 */
    s16 palette;                /* +0x14 */
    s16 shown;                  /* +0x16 */
    s16 image;                  /* +0x18 */
    s16 from, to;               /* +0x1A points of the path mesh */
    s16 state;                  /* +0x1E 0 waits, 1 runs, 2 runs for the hole, 3 gone */
} Runner;
typedef struct { SVECTOR at; u8 r, g, b, pad; s32 phase; } SceneryLight;                         /* 0x10 */
typedef struct {                /* 0x44 */
    u8 pad00[0x20];
    u8 r, g, b, pad23;
    u8 pad24[8];
    s16 f2c, turn, tilt;        /* +0x2C */
    u8 pad32[6];
    s32 length;                 /* +0x38 */
    u8 pad3c[8];
} SearchBeam;
typedef struct { SearchBeam beam[4]; u16 phase[4], speed[4]; s16 state; } SearchBeams;  /* +0x110, +0x118, +0x120 */
typedef struct {                /* 0x1C */
    SVECTOR at;
    s16 f08, speed, fall, f0e;  /* +0x08 */
    s16 object, place;          /* +0x10 */
    s16 alive, pad16;           /* +0x14 */
    s16 state, pad1a;           /* +0x18 */
} Car;
typedef struct {                /* 0x1C */
    SVECTOR at;
    s16 f08, speed, fall, f0e;  /* +0x08 */
    s16 object, place;          /* +0x10 */
    s16 alive, wait;            /* +0x14 */
    s16 state, volume;          /* +0x18 */
} SirenCar;
typedef struct {                /* 0x18 */
    SVECTOR at;
    s16 speed, pad0a;           /* +0x08 */
    s16 state, shake;           /* +0x0C */
    s16 pad10, object, place, pad16;    /* +0x10 */
} MissileShip;
typedef struct {                /* 0x38 */
    SVECTOR at;
    Turn turn;                  /* +0x08 */
    u8 pad10[8];
    s32 f18;
    s16 speed, gain;            /* +0x1C */
    u8 pad20[6];
    s16 state;                  /* +0x26 */
    SVECTOR target;             /* +0x28 */
    s16 place, object;          /* +0x30 */
    s16 rumble, f36;            /* +0x34 */
} Missile;
typedef struct {                /* 0x18 */
    SVECTOR at;
    s16 f08, f0a, f0c, f0e;
    s16 step;                   /* +0x10 */
    u16 bright;                 /* +0x12 */
    s16 size, alive;            /* +0x14 */
} MissileSmoke;
typedef struct {                /* 0x28 */
    SVECTOR at;
    Turn turn;                  /* +0x08 */
    SVECTOR target;             /* +0x10 */
    s16 speed, pad1a;           /* +0x18 */
    s16 state;                  /* +0x1C 0 turns to its target, 1 flies, 2 stays */
    s16 phase;                  /* +0x1E */
    u8 pad20[8];
} HoverCraft;
typedef struct {                /* 0x1C: a door, and the missile below it */
    SVECTOR at;
    s16 speed, gain;            /* +0x08 */
    s32 angle, limit;           /* +0x0C */
    s32 wait;                   /* +0x14 refreshes */
    s16 state, pad1a;           /* +0x18 */
} Launch;
typedef struct { SVECTOR a, b; s16 spin[3]; s16 pad16; s16 fall, turn, hidden, pad1e; } FallingLine;     /* 0x20 */
typedef struct { SVECTOR at; u8 pad08[0x10]; s16 fall, image, hidden, pad1e; } FallingBoard;             /* 0x20 */
typedef struct {                /* 0x1C */
    SVECTOR at, move;
    s16 roll, pad12;            /* +0x10 */
    s16 alive, pad16;           /* +0x14 */
    s16 phase, pad1a;           /* +0x18 */
} Debris;
typedef struct {                /* 0x18 */
    SVECTOR at;
    s16 step, palette;          /* +0x08 */
    s16 bright, size;           /* +0x0C */
    u16 tick; s16 alive;        /* +0x10 */
    s16 fall, kind;             /* +0x14 kind 1 flies, 0 is a puff it leaves */
} DebrisFire;
typedef struct {                /* 0x28 */
    SVECTOR at;
    Turn turn;                  /* +0x08 */
    SVECTOR target;             /* +0x10 */
    s16 speed;                  /* +0x18 */
    u8 pad1a[6];
    u16 puff;                   /* +0x20 */
    u16 phase;                  /* +0x22 */
    s8 object, place, path, alive;      /* +0x24 */
} Plane;
typedef struct { SVECTOR at; s16 size, alive; u16 phase, pad0e; } PlaneSmoke;                   /* 0x10 */
typedef struct { u8 pad00[0x78]; s32 height; u8 pad7c[8]; s32 phase; u8 pad88[0x10]; } LightRing;       /* 0x98 */

extern StageRecord *g_StageObject;      /* 8008A2C8 */
extern s16 g_GameType;                  /* 8005E6A4 */
extern s32 g_FrameStep;                 /* 8006EE8C */
extern u32 *g_OrderingTable;            /* 8006EE88 */
extern MATRIX g_CameraView;             /* 8005E4D0 */
extern MATRIX g_IdentityMatrix;         /* 80052000 */
extern s16 g_SinTable[];                /* 8004F800 4096 steps, 0x1000 = 1.0; cosine at +0x400 */
extern s8 g_StageFreeze;                /* 8005FC07 */
extern s16 g_SfxSlots[][4];             /* 8006EEE8 [0] the voice, -1 = free; [3] the sound */
extern StageTexture g_StageTextures[];  /* 80055D54 [0] runners, [6] debris, [10] lights */
extern StageTexture g_SmokeTextures[];  /* 80055FCC [0] the picture, [6] the missiles' palettes */
extern TextureRect g_StageRects[];      /* 801E6414 [9] runners, [16] light, [18] debris, [19] plane smoke */
extern TextureRect g_SmokeRects[];      /* 801E64B4 */
extern const VECTOR g_SirenCarScale;    /* 801DB258 */
extern const s16 g_LaunchObjects[4];    /* 801DB218 */
extern const s16 g_LaunchPlaces[4];     /* 801DB220 */
extern s16 g_HoverObjects[2];           /* 801E653C */
extern s16 g_GroundShake;               /* 801E6570 */
extern s16 g_ShipTargets[2][4];         /* 801E65EC */
extern u16 g_MissileParity[2];          /* 801E65FC */
extern s16 g_RingsOn;                   /* 801E67FE */
extern u16 g_RunnerClock;               /* 801E6800 */
extern s16 g_RunnerNext;                /* 801E6802 */
extern u16 g_RunnerTick;                /* 801E6804 */
extern u16 g_CarClock;                  /* 801E6806 */
extern s16 g_SirenGlow;                 /* 801E6808 */
extern u16 g_SirenPhase;                /* 801E680A */
extern u16 g_SirenTick;                 /* 801E680C */
extern HoverCraft g_HoverCraft[2];      /* 801E685C */
extern Plane g_Planes[3];               /* 801E68AC */
extern Runner g_Runners[16];            /* 801E692C */
extern SirenCar g_SirenCar;             /* 801E6B2C */
extern MissileShip g_MissileShips[2];   /* 801E6B4C */
extern Missile g_Missiles[2];           /* 801E6B7C */
extern Launch g_Launches[4];            /* 801E7A8C */
extern MissileSmoke g_MissileSmoke[2][20];      /* 801E7CDC */
extern FallingLine g_FallingLines[42];  /* 801E809C */
extern FallingBoard g_FallingBoards[9]; /* 801E85DC */
extern LightRing g_LightRings[6];       /* 801E8BAC */
extern Debris g_Debris[7];              /* 801E8F3C */
extern SceneryLight g_SceneryLights[13];        /* 801E900C */
extern SearchBeams g_SearchBeams;       /* 801E90DC */
extern DebrisFire g_DebrisFires[20];    /* 801E920C */
extern Car g_Cars[5];                   /* 801E93EC */
extern PlaneSmoke g_PlaneSmoke[20];     /* 801E95EC */
extern s8 g_GroundShakes;               /* 801EA050 */
extern s8 g_GroundOpen;                 /* 801EA051 */
extern s8 g_SirenCarOn;                 /* 801EA052 */
extern s8 g_BeamsStart;                 /* 801EA053 */
extern s8 g_GroundFalls;                /* 801EA054 */
extern s8 g_ShipsReady;                 /* 801EA057 */
extern u8 g_SirenVoice;                 /* 801EA05E */

s32 rand(void);                                                         /* 8004B5DC */
void *memset(void *at, s32 value, u32 size);                            /* 8004B5CC */
void SetRotMatrix(MATRIX *m);                                           /* 80045F4C */
void SetTransMatrix(MATRIX *m);                                         /* 80045FDC */
MATRIX *RotMatrixY(s32 angle, MATRIX *m);                               /* 80046C8C */
MATRIX *RotMatrixZ(s32 angle, MATRIX *m);                               /* 80046E2C */
MATRIX *ScaleMatrix(MATRIX *m, const VECTOR *v);                        /* 80045E0C */
void Copy32Bytes(void *to, const void *from);                           /* 8001F0C8 */
s32 Sfx_Play(s32 id, s32 left, s32 right, s32 pitch);                   /* 8002D230 */
s32 Sfx_PlayInSlot(s32 slot, s32 id, s32 left, s32 right, s32 pitch);   /* 8002D050 */
s32 Sfx_SetSlotVolume(s32 slot, s32 left, s32 right);                   /* 8002D3C0 */
s32 Sfx_StopVoice(s32 slot);                                            /* 8002D2DC */
/* colour, place, first texel, palette, last texel, page, size, blending, ordering table */
void Sprite3D_DrawFT4(s32 r, s32 g, s32 b, void *at, s32 u0, s32 v0, s32 clut, s32 u1, s32 v1, /* 8002DDE4 */
                      s32 tpage, s32 size, s32 blend, u32 *ot);
void Sprite3D_DrawFT4Base(s32 r, s32 g, s32 b, void *at, s32 u0, s32 v0, s32 clut, s32 u1, s32 v1, /* 8002E2E4 */
                          s32 tpage, s32 size, s32 blend, u32 *ot);
s32 Heli_Approach(s16 x, s16 z, s16 tx, s16 tz, void *out, s16 n);      /* 801DDA4C */
Turn Heli_FaceCamera(SVECTOR *from, SVECTOR *to);                       /* 801DFD84 */
void AttackSmoke_Spawn(SVECTOR *at, s8 light);                          /* 801DD430 */
void MissileSmoke_Spawn(s16 missile, SVECTOR *at);                      /* 801DD774 */
void Debris_DrawSprite(s32 r, s32 g, s32 b, void *at, s32 u0, s32 v0, s32 clut, s32 u1, s32 v1, /* 801E00B4 */
                       s32 tpage, s32 size, s32 roll, s32 blend, u32 *ot);
void Runner_Reset(s16 runner);                                          /* 801E0F24 */
void Runner_Draw(SVECTOR *at, s32 u0, s32 v0, s32 clut, s32 u1, s32 v1, s32 tpage, s16 mirrored); /* 801E14E4 */
void LightRing_Draw(LightRing *ring, u32 *ot);                          /* 801E1E08 */
void SearchBeam_Draw(SearchBeam *beam, u32 *ot);                        /* 801E29BC */
void Car_Spawn(void);                                                   /* 801E30DC */
void DebrisFire_Spawn(void *at, s8 kind);                               /* 801E49E8 */
void PlaneSmoke_Spawn(SVECTOR *at);                                     /* 801E5368 */
void DustRing_Spawn(SVECTOR *at, s32 where);                            /* 801E57F0 */

#define OT(words) (g_OrderingTable - (words))
#define SIN(a) g_SinTable[(a) & 0xFFF]
#define COS(a) g_SinTable[((a) & 0xFFF) + 0x400]
#define PATH (g_StageObject->node[37].mesh->vertex)
#define ABS(n) ((n) < 0 ? -(n) : (n))

/* ------------------------------------------------------------------ craft that fly to a point and hover there */

/* The flight counts refreshes, the bobbing pictures: 0x20 of 0x1000 each, 128 pictures a wave. */
void HoverCraft_Update(void)                                            /* 801DBEE0 */
{
    HoverCraft *c = g_HoverCraft;
    s16 i;

    for (i = 0; i < 2; c++, i++) {
        StageNode *node;

        switch (c->state) {
        case -1:
            c->state = 0;
            break;
        case 0:
            c->turn = Heli_FaceCamera(&c->at, &c->target);
            node = &g_StageObject->node[g_HoverObjects[i]];
            Copy32Bytes(node->turn, &g_IdentityMatrix);
            RotMatrixY(-c->turn.vy, node->turn);
            c->state = 1;
            break;
        case 1:
            if (Heli_Approach(c->at.vx, c->at.vz, c->target.vx, c->target.vz, c, c->speed * g_FrameStep) == 1) {
                c->turn.vz = 0;
                c->state = 2;
            }
            break;
        }
        g_StageObject->place[i + 2].t[0] = c->at.vx;
        g_StageObject->place[i + 2].t[1] = c->at.vy + (s16)(SIN(c->phase) * 25 >> 11);
        g_StageObject->place[i + 2].t[2] = c->at.vz;
        c->phase = (c->phase + 0x20) & 0xFFF;
    }
}

/* ------------------------------------------------------------------ the missile ships and their missiles */

/* The two ships fly in, brake over the last 1000 units and then tremble, 10 units to either side. */
void MissileShips_Update(void)                                          /* 801DCBA8 */
{
    MissileShip *ship = g_MissileShips;
    Missile *m = g_Missiles;
    s16 i;

    for (i = 0; i < 2; m++, i++, ship++) {
        s32 there;

        switch (ship->state) {
        case 0:
            g_StageObject->shown[ship->object] = 1;
            g_StageObject->shown[m->object] = 1;
            g_ShipTargets[i][0] = g_StageObject->start[ship->place].vx + 700;
            g_ShipTargets[i][1] = g_StageObject->start[ship->place].vy;
            g_ShipTargets[i][2] = g_StageObject->start[ship->place].vz;
            ship->state = 1;
            break;
        case 1:
            there = Heli_Approach(g_StageObject->place[ship->place].t[0], g_StageObject->place[ship->place].t[2],
                                  g_ShipTargets[i][0], g_ShipTargets[i][2], ship, ship->speed);
            if (g_ShipTargets[i][0] - 1000 < ship->at.vx) {
                g_ShipsReady = 1;
                ship->speed -= 5;
                if (ship->speed < 6)
                    ship->speed = 5;
            }
            if (there == 1) {
                ship->shake = 10;
                g_ShipsReady = 1;
                ship->state = 2;
            }
            break;
        }
        if (ship->state > 1)
            ship->shake *= -1;
        g_StageObject->place[ship->place].t[0] = ship->at.vx + ship->shake;
        g_StageObject->place[ship->place].t[1] = ship->at.vy;
        g_StageObject->place[ship->place].t[2] = ship->at.vz;
        g_StageObject->place[m->place].t[0] = ship->at.vx;
        g_StageObject->place[m->place].t[2] = ship->at.vz;
    }
}

/* One missile's trail. 1 when 19 of its 20 puffs are free; the 20th is then left out. */
s32 MissileSmoke_Draw(s16 missile)                                      /* 801DD838 */
{
    MissileSmoke *p;
    s16 idle[2];
    s16 i;

    memset(idle, 0, 4);
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    p = g_MissileSmoke[missile];
    for (i = 0; i < 20; p++, i++) {
        if (p->alive == 1) {
            Sprite3D_DrawFT4((u8)p->bright, (u8)p->bright, (u8)p->bright, p,
                             (u8)(g_SmokeTextures[0].u + g_SmokeRects[p->step].u0),
                             (u8)(g_SmokeTextures[0].v + g_SmokeRects[p->step].v0),
                             (u16)(g_SmokeTextures[6].clut + 0x2C0),
                             (s16)(g_SmokeTextures[0].u + g_SmokeRects[p->step].w),
                             (s16)(g_SmokeTextures[0].v + g_SmokeRects[p->step].h), g_SmokeTextures[0].tpage, p->size,
                             2, OT(64));
            p->step++;
            p->bright -= 8;
            p->size += 8;
            if (p->size > 300)
                p->size = 300;
            if (p->step == 15)
                p->alive = 0;
        } else {
            idle[missile]++;
            if (idle[missile] == 19)
                return 1;
        }
    }
    return 0;
}

/* The missiles fly at their target and get faster by one unit more with every picture. */
void Missiles_Update(void)                                              /* 801DD1E8 */
{
    Missile *m = g_Missiles;
    s16 i, k;

    for (i = 0; i < 2; m++, i++) {
        if (m->state == 1) {
            s32 there = Heli_Approach(m->at.vx, m->at.vz, m->target.vx, m->target.vz, m, m->speed);

            m->speed += m->gain;
            m->gain++;
            if (there == 1) {
                Sfx_Play(0x5B07, -1, 0x5A, -1);
                if ((rand() & 7) == 0)
                    m->rumble = 1;
                g_StageObject->shown[m->object] = 0;
                for (k = 0; k < 2; k++)
                    AttackSmoke_Spawn(&m->at, 1);
                g_GroundShakes = 1;
                m->state = 0;
            }
            g_MissileParity[i] = (g_MissileParity[i] + 1) & 1;
            if (g_MissileParity[i] == 0)
                MissileSmoke_Spawn(i, &m->at);
            g_StageObject->place[m->place].t[0] = m->at.vx;
            g_StageObject->place[m->place].t[2] = m->at.vz;
        }
        if (m->rumble == 1) {
            Sfx_Play(0x5B08, -1, 0x5A, -1);
            m->rumble = 0;
        }
        MissileSmoke_Draw(i);
    }
}

/* ------------------------------------------------------------------ the launch that breaks the ground open */

/* Six rings of light rise over half a wave. 1 when they are done. */
s32 LightRings_Update(void)                                             /* 801E1D44 */
{
    s16 i;

    for (i = 0; i < 6; i++) {
        LightRing *ring = &g_LightRings[i];

        ring->height = SIN(ring->phase) << 2;
        ring->phase += 0x30;
        if (ring->phase > 0x800) {
            ring->phase = 0x800;
            return 1;
        }
        LightRing_Draw(ring, OT(112));
    }
    return 0;
}

/* Four doors swing and sink, one after the other; then the lines and boards above them fall. */
void Launch_Update(void)                                                /* 801E06AC */
{
    Launch *l = g_Launches;
    s16 i;

    if (g_GroundShakes == 1) {
        for (i = 0; i < 4; i++)
            g_StageObject->place[g_LaunchPlaces[i]].t[0] += g_GroundShake;
        g_GroundShake = -g_GroundShake;
    }
    for (i = 0; i < 4; l++, i++) {
        if (l->state == 0) {
            l->wait -= g_FrameStep;
            g_RingsOn = 0;
            if (l->wait < 0) {
                Sfx_Play(0x5B03, -1, -1, -1);
                l->state = 1;
            }
        } else if (l->state == 1) {
            StageNode *node = &g_StageObject->node[g_LaunchObjects[i]];

            l->speed += l->gain;
            l->angle -= l->speed >> 1;
            if (ABS(l->angle) > 0x100)
                l->angle = l->limit;
            if (ABS(l->angle) > 0x32) {
                MATRIX *place = &g_StageObject->place[g_LaunchPlaces[i]];

                place->t[1] -= ABS(l->speed);
                l->speed += l->gain;
                if (place->t[1] < 800)
                    g_GroundFalls = 1;
                if (place->t[1] < 0)
                    g_RingsOn = 1;
                if (place->t[1] < -1000) {
                    g_GroundOpen = 1;
                    l->speed = 0;
                    l->angle = 0;
                    g_StageObject->shown[g_LaunchObjects[i]] = 0;
                    g_StageObject->shown[0x13] = 0;
                    g_StageObject->shown[0x15] = 0;
                    l->state++;
                }
                if (i == 0)
                    g_StageObject->place[10].t[1] -= ABS(l->speed);
                else if (i == 1)
                    g_StageObject->place[9].t[1] -= ABS(l->speed);
            }
            Copy32Bytes(node->turn, &g_IdentityMatrix);
            RotMatrixZ(l->angle, node->turn);
            if (i < 2) {
                node = &g_StageObject->node[i == 0 ? 21 : 19];
                Copy32Bytes(node->turn, &g_IdentityMatrix);
                RotMatrixZ(l->angle, node->turn);
            }
        }
    }
    if (g_GroundFalls == 1) {
        FallingLine *line = g_FallingLines;
        FallingBoard *board = g_FallingBoards;

        for (i = 0; i < 42; line++, i++) {
            if (line->hidden == 0) {
                line->a.vy -= line->fall;
                line->b.vy -= line->fall;
                line->spin[2] = (line->spin[2] + line->turn) & 0xFFF;
                line->fall += 2;
                if (line->a.vy < -3000) {
                    line->fall = 0;
                    line->hidden = 1;
                }
            }
        }
        for (i = 0; i < 9; board++, i++) {
            board->at.vy -= board->fall;
            board->fall += 3;
            if (board->at.vy < -1500) {
                board->at.vy = -1500;
                board->fall = 0;
                board->hidden = 1;
            }
        }
    }
    if (g_RingsOn == 1 && LightRings_Update() == 1)
        g_RingsOn = 0;
}

/* ------------------------------------------------------------------ runners in the street */

/* Every 32nd picture the next runner sets out. */
void Runner_Start(void)                                                 /* 801E1078 */
{
    g_RunnerClock = (g_RunnerClock + 1) & 31;
    if (g_RunnerClock == 0) {
        Runner *r = &g_Runners[g_RunnerNext];

        if (r->shown == 0) {
            r->shown = 1;
            r->state = 1;
            g_RunnerNext = (g_RunnerNext + 1) & 15;
        }
    }
}

/* Each keeps at least 800 units behind the one before him, or slowly gets faster. Once the ground has opened he runs on
 * 20 units faster and falls in. */
void Runners_Update(void)                                               /* 801E10D8 */
{
    Runner *r = g_Runners;
    Mesh *mesh = g_StageObject->node[37].mesh;
    s16 i;

    for (i = 0; i < 16; r++, i++) {
        if (r->state == 1) {
            SVECTOR *to = &mesh->vertex[r->to];
            s32 there = Heli_Approach(r->at.vx, r->at.vz, to->vx, to->vz, r, r->speed);

            if (i != 0) {
                s32 gap = r[-1].at.vz - r->at.vz;

                if ((s16)ABS(gap) <= 800) {
                    r->speed -= 2;
                    if (r->speed <= r[-1].speed)
                        r->speed = r[-1].speed;
                } else {
                    g_RunnerTick = (g_RunnerTick + 1) & 3;
                    if (g_RunnerTick == 0 && ++r->speed >= 50)
                        r->speed = 50;
                }
            }
            if (there == 1)
                Runner_Reset(i);
            if (g_GroundFalls == 1 && r->at.vx < mesh->vertex[29].vx && mesh->vertex[28].vx < r->at.vx)
                r->state = 2;
        } else if (r->state == 2) {
            SVECTOR *to = &mesh->vertex[r->to];

            Heli_Approach(r->at.vx, r->at.vz, to->vx, to->vz, r, (s16)(r->speed + 20));
            if (i < 8 ? r->at.vx < mesh->vertex[29].vx : mesh->vertex[28].vx < r->at.vx) {
                r->at.vy -= r->fall;
                r->fall += 5;
            }
            if (r->at.vy < 0) {
                DustRing_Spawn(&r->at, 2);
                Runner_Reset(i);
                r->shown = 0;
                r->state = 3;
            }
        }
        if (r->shown == 1) {
            TextureRect *rect = &g_StageRects[r->image + 9];

            Runner_Draw(&r->at, (u8)(g_StageTextures[0].u + rect->u0), (u8)(g_StageTextures[0].v + rect->v0),
                        (u16)(g_StageTextures[0].clut + r->palette * 64), (u8)(g_StageTextures[0].u + rect->w),
                        (u8)(g_StageTextures[0].v + rect->h), g_StageTextures[0].tpage, i >= 8);
        }
    }
}

/* ------------------------------------------------------------------ lights */

static __inline__ void light_draw(SceneryLight *l, s32 size, u32 *ot)
{
    s32 wave;

    Sprite3D_DrawFT4(l->r, l->g, l->b, l, (u8)(g_StageTextures[10].u + g_StageRects[16].u0),
                     (u8)(g_StageTextures[10].v + g_StageRects[16].v0), (u16)(g_StageTextures[10].clut + 0x80),
                     (s16)(g_StageTextures[10].u + g_StageRects[16].w), (s16)(g_StageTextures[10].v + g_StageRects[16].h),
                     g_StageTextures[10].tpage, size, 2, ot);
    wave = g_SinTable[l->phase];
    l->phase = (l->phase + 0x30) & 0xFFF;
    l->r = (wave * 127 >> 12) + 127;
}

/* Ten lights on the buildings, three on vehicles. Red is a sine: 0x30 of 0x1000 per picture. */
void SceneryLights_Draw(void)                                           /* 801E229C */
{
    SceneryLight *l = g_SceneryLights;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 10; l++, i++)
        light_draw(l, 0x40, OT(0));
    if (g_GameType == 3 || g_GameType == 4)
        return;
    for (i = 0; i < 3; l++, i++) {
        StageNode *node = &g_StageObject->node[i == 2 ? 4 : 3 - i];

        l->at.vx = node->at[0];
        l->at.vy = node->at[1];
        l->at.vz = node->at[2];
        light_draw(l, 0x20, OT(16));
    }
}

/* Four beams turn; once the siren car has come they swing instead and change colour. */
void SearchBeams_Update(void)                                           /* 801E2730 */
{
    SearchBeams *s = &g_SearchBeams;
    s16 i;

    if (g_BeamsStart == 1)
        s->state = 1;
    switch (s->state) {
    case 0:
        for (i = 0; i < 4; i++) {
            SearchBeam_Draw(&s->beam[i], OT(50));
            s->beam[i].turn = s->phase[i];
            s->phase[i] = (s->phase[i] + s->speed[i]) & 0xFFF;
        }
        break;
    case 1:
        for (i = 0; i < 4; i++) {
            s->beam[i].f2c = 0;
            s->beam[i].turn = 0x400;
            s->phase[i] = i << 10;
            s->speed[i] = 0x32;
        }
        g_BeamsStart = 0;
        s->state = 2;
        break;
    case 2:
        for (i = 0; i < 4; i++) {
            SearchBeam_Draw(&s->beam[i], OT(50));
            s->beam[i].length = SIN(s->phase[i]) + 0x6000;
            s->beam[i].tilt = SIN(s->phase[i]) * 3 >> 4;
            s->phase[i] = (s->phase[i] + s->speed[i]) & 0xFFF;
            s->beam[i].r = (SIN(s->phase[i]) * 25 >> 11) - 56;
            s->beam[i].g = s->phase[i];
            s->beam[i].b = (SIN(s->phase[i]) * 25 >> 11) + 100;
        }
        break;
    }
}

/* ------------------------------------------------------------------ cars */

/* Every 64th picture a car sets out, 50 units per picture; the open ground swallows it. */
void Cars_Update(void)                                                  /* 801E319C */
{
    Car *c = g_Cars;
    Mesh *mesh = g_StageObject->node[37].mesh;
    s16 i;

    if (g_SirenCarOn == 0) {
        g_CarClock = (g_CarClock + 1) & 63;
        if (g_CarClock == 0)
            Car_Spawn();
    }
    for (i = 0; i < 5; c++, i++) {
        if (c->alive != 1)
            continue;
        if (c->state == 0) {
            if (Heli_Approach(c->at.vx, c->at.vz, mesh->vertex[35].vx, mesh->vertex[35].vz, c, c->speed) == 1) {
                g_StageObject->shown[c->object] = 0;
                c->alive = 0;
            }
            if (g_GroundFalls == 1 && c->at.vx < mesh->vertex[29].vx && mesh->vertex[28].vx < c->at.vx) {
                c->at.vy -= c->fall;
                c->fall += 5;
                if (c->at.vy < 0) {
                    g_StageObject->shown[c->object] = 0;
                    DustRing_Spawn(&c->at, 2);
                    c->alive = 0;
                }
            }
        }
        g_StageObject->place[c->place].t[0] = c->at.vx;
        g_StageObject->place[c->place].t[1] = c->at.vy;
        g_StageObject->place[c->place].t[2] = c->at.vz;
    }
}

static __inline__ void siren_stop(void)
{
    if (g_SfxSlots[g_SirenVoice][0] != -1 && g_SfxSlots[g_SirenVoice][3] == 0x5B01)
        Sfx_StopVoice(0x15);
}

static __inline__ void siren_light(s32 object, s32 r, s32 b)
{
    StageNode *node = &g_StageObject->node[object];
    SVECTOR at;

    at.vx = node->at[0];
    at.vy = node->at[1] + 30;
    at.vz = node->at[2];
    Sprite3D_DrawFT4(r, 0, b, &at, (u8)(g_StageTextures[10].u + g_StageRects[16].u0), (u8)(g_StageTextures[10].v + g_StageRects[16].v0),
                     (u16)(g_StageTextures[10].clut + 0x80), (s16)(g_StageTextures[10].u + g_StageRects[16].w),
                     (s16)(g_StageTextures[10].v + g_StageRects[16].h), g_StageTextures[10].tpage, 0x40, 2, OT(32));
}

/* Waits, drives to the middle of the street while its siren gets louder, waits there, drives off. The waits count
 * refreshes, the drive and the volume pictures. */
void SirenCar_Update(void)                                              /* 801E3408 */
{
    SirenCar *c = &g_SirenCar;
    Mesh *mesh = g_StageObject->node[37].mesh;
    VECTOR scale;
    StageNode *node;

    if (c->state == 1) {
        if (g_StageFreeze != 1) {
            Sfx_SetSlotVolume(0x15, c->volume, c->volume);
            g_SirenTick = (g_SirenTick + 1) & 3;
            if (g_SirenTick == 0 && ++c->volume > 15)
                c->volume = 15;
        }
        if (Heli_Approach(c->at.vx, c->at.vz, (mesh->vertex[35].vx + mesh->vertex[34].vx) >> 1, mesh->vertex[35].vz,
                          c, c->speed) == 1) {
            c->wait = 200;
            c->state = 2;
        }
        if (g_GroundFalls == 1 && c->at.vx < mesh->vertex[29].vx && mesh->vertex[28].vx < c->at.vx) {
            c->at.vy -= c->fall;
            c->fall += 5;
            if (c->at.vy < 0) {
                siren_stop();
                g_StageObject->shown[c->object] = 0;
                DustRing_Spawn(&c->at, 2);
                c->alive = 0;
            }
        }
    } else if (c->state == 0) {
        c->wait -= g_FrameStep;
        if (c->wait < 1) {
            if (g_StageFreeze != 1) {
                Sfx_PlayInSlot(0x15, 0x5B01, -1, -1, -1);
                Sfx_SetSlotVolume(0x15, 0, 0);
            }
            g_StageObject->shown[0x1B] = 1;
            c->state = 1;
        }
    } else if (c->state == 2) {
        c->wait -= g_FrameStep;
        if (c->wait < 0)
            c->state = 3;
    } else if (c->state == 3) {
        if (g_StageFreeze != 1) {
            Sfx_SetSlotVolume(0x15, c->volume, c->volume);
            g_SirenTick = (g_SirenTick + 1) & 3;
            if (g_SirenTick == 0) {
                c->volume -= 2;
                if (c->volume < 1)
                    c->volume = 0;
            }
        }
        if (Heli_Approach(c->at.vx, c->at.vz, mesh->vertex[35].vx, mesh->vertex[35].vz, c, c->speed) == 1) {
            siren_stop();
            g_StageObject->shown[c->object] = 0;
            c->alive = 0;
            g_SirenCarOn = 0;
        }
    }
    g_StageObject->place[c->place].t[0] = c->at.vx;
    g_StageObject->place[c->place].t[1] = c->at.vy;
    g_StageObject->place[c->place].t[2] = c->at.vz;
    scale = g_SirenCarScale;
    node = &g_StageObject->node[27];
    Copy32Bytes(node->turn, &g_IdentityMatrix);
    ScaleMatrix(node->turn, &scale);
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    siren_light(28, (u8)g_SirenGlow, 0);
    siren_light(29, 0, (u8)~g_SirenGlow);
    g_SirenGlow = (s16)(SIN(g_SirenPhase) * 127 >> 12) + 127;
    g_SirenPhase = (g_SirenPhase + 0x80) & 0xFFF;
}

/* ------------------------------------------------------------------ falling debris */

/* The fire of a piece that hit the ground (kind 1, it leaves puffs of kind 0). */
void DebrisFires_Update(void)                                           /* 801E4A94 */
{
    DebrisFire *f = g_DebrisFires;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 20; f++, i++) {
        if (f->alive != 1)
            continue;
        if (f->kind == 1) {
            f->at.vy -= f->fall;
            f->fall += 4;
            f->bright--;
            f->step++;
            f->palette++;
            f->tick = (f->tick + 1) & 3;
            if (f->tick == 0)
                DebrisFire_Spawn(f, 0);
            if (f->step > 14) {
                f->step = 15;
                f->palette = 15;
            }
            f->size += 5;
        } else {
            f->tick = (f->tick + 1) & 3;
            if (f->tick == 0) {
                f->step++;
                f->palette++;
            }
            f->bright -= 6;
            if (f->step > 9) {
                f->step = 10;
                f->palette = 10;
            }
            f->size++;
        }
        if (f->fall >= 0 || f->bright < 0) {
            f->bright = 0;
            f->alive = 0;
        }
        Sprite3D_DrawFT4((u8)f->bright, (u8)f->bright, (u8)f->bright, f,
                         (u8)(g_SmokeTextures[0].u + g_SmokeRects[f->step].u0),
                         (u8)(g_SmokeTextures[0].v + g_SmokeRects[f->step].v0),
                         (u16)(g_SmokeTextures[0].clut + f->palette * 64),
                         (s16)(g_SmokeTextures[0].u + g_SmokeRects[f->step].w),
                         (s16)(g_SmokeTextures[0].v + g_SmokeRects[f->step].h), g_SmokeTextures[0].tpage, f->size, 2,
                         OT(64));
    }
}

/* Pieces fly apart in a straight line. Their roll counts refreshes. */
void Debris_Update(void)                                                /* 801E45E8 */
{
    Debris *d = g_Debris;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 7; d++, i++) {
        if (d->alive != 1)
            continue;
        d->roll = SIN(d->phase) >> 4;
        d->phase = (d->phase + g_FrameStep * 0x20) & 0xFFF;
        d->at.vx += d->move.vx;
        d->at.vy -= d->move.vy;
        d->at.vz += d->move.vz;
        if (d->at.vy < 1) {
            DebrisFire_Spawn(d, 1);
            d->alive = 0;
        }
        Debris_DrawSprite(0x80, 0x80, 0x80, d, (u8)(g_StageTextures[6].u + g_StageRects[18].u0),
                          (u8)(g_StageTextures[6].v + g_StageRects[18].v0), (u16)(g_StageTextures[6].clut + 0x200),
                          (s16)(g_StageTextures[6].u + g_StageRects[18].w), (s16)(g_StageTextures[6].v + g_StageRects[18].h),
                          g_StageTextures[6].tpage, 0x6E, d->roll + 0x800, 0, OT(0));
    }
    DebrisFires_Update();
}

/* ------------------------------------------------------------------ planes */

/* A plane's trail; a puff grows over half a sine wave. */
void PlaneSmoke_Draw(void)                                              /* 801E5404 */
{
    PlaneSmoke *p = g_PlaneSmoke;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 20; p++, i++) {
        if (p->alive != 1)
            continue;
        p->size = SIN(p->phase) * 25 >> 10;
        p->phase += 0x9E;
        if ((s16)p->phase > 0x800)
            p->alive = 0;
        Sprite3D_DrawFT4Base(0x32, 0x32, 0x3C, p, (u8)(g_StageTextures[10].u + g_StageRects[19].u0),
                             (u8)(g_StageTextures[10].v + g_StageRects[19].v0), (u16)(g_StageTextures[10].clut + 0xC0),
                             (s16)g_StageRects[19].w, (s16)g_StageRects[19].h, g_StageTextures[10].tpage, p->size, 1,
                             OT(180));
    }
}

/* Each plane chases a point that moves along its own curve. */
void Planes_Update(void)                                                /* 801E4FD8 */
{
    Plane *p = g_Planes;
    s16 i;

    for (i = 0; i < 3; p++, i++) {
        StageNode *node;

        if (p->alive == 1) {
            switch (p->path) {
            case 0:
                p->target.vx -= 100;
                p->target.vz = COS(p->phase) >> 1;
                p->phase = (p->phase + 0x40) & 0xFFF;
                if (p->at.vx < -5500)
                    p->alive = 0;
                break;
            case 1:
                p->target.vx = COS(p->phase) * 0x465 >> 9;
                p->target.vz = SIN(p->phase) * 0x271 >> 9;
                p->phase = (p->phase + 0x10) & 0xFFF;
                break;
            case 2:
                p->target.vx += SIN(p->phase) * p->speed >> 12;
                p->target.vz -= COS(p->phase) * p->speed >> 12;
                if (p->target.vz < -5000)
                    p->alive = 0;
                break;
            }
            p->turn = Heli_FaceCamera(&p->at, &p->target);
            p->at.vy = 0;
            p->at.vx += COS(p->turn.vy) * p->speed >> 12;
            p->at.vz += SIN(p->turn.vy) * p->speed >> 12;
            p->puff = (p->puff + 1) & 1;
            if (p->puff == 0)
                PlaneSmoke_Spawn(&p->at);
        }
        node = &g_StageObject->node[p->object];
        Copy32Bytes(node->turn, &g_IdentityMatrix);
        RotMatrixY(0x400 - p->turn.vy, node->turn);
        g_StageObject->place[p->place].t[0] = p->at.vx;
        g_StageObject->place[p->place].t[1] = p->at.vy;
        g_StageObject->place[p->place].t[2] = p->at.vz;
    }
    PlaneSmoke_Draw();
}
