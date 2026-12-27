/* shorty_stage_core.c -- the callbacks, set-up, script and camera hand-off of BAG2 Shorty's stage overlay (stage
 * kind 5, BUST2.BIN entry 242 item 0, base 801DB1B8). How it works ------------ The executable knows a stage only
 * through four per-stage-kind tables of function pointers (exe data, never written): g_StageInit[5] = 801E2E14,
 * g_StageUpdate[5] = 801E2DAC, g_StagePreDraw[5] = 801E2DCC and g_StagePostDraw[5] = 801E2DF4. Those four tiny
 * wrappers are the overlay's whole public interface: INIT (once per load and per Retry, from Stage_RunInit
 * 80031DE0): ShortyStage_Setup 801DB234 resets every effect, then the stage's three light presets go to the
 * executable's light system. UPDATE (every frame, Stage_RunUpdate 8002F1A8, before the camera): ShortyStage_Update
 * 801DB388 hands the dancers and the camera the matrix of the moving dance platform (root object 0, a lift that
 * rides through the stage on a fixed path). PRE-DRAW (every frame, Exe_FrameUpdateB 8002F1EC, before the stage
 * objects are culled and drawn): the script ShortyStage_StepDispatcher 801DB430 turns the platform's progress into
 * events (gates, sprites, curtain, ribbons, the tunnel, the finale) and draws every hand-made effect into the
 * ordering table, then the executable's Light_Update 80022D48 blends the lights. POST-DRAW nothing (801DB8EC is an
 * empty routine). The script's clock is the platform itself, not the beat: g_ShortyStep is the index of the
 * platform's current waypoint (+1 while the Fever boost is on). Worked example: after the 650-frame start delay
 * (g_ShortyAnimDelay = 0x28A, minus g_FrameStep = 2 a frame = 325 frames, about 11 s at 30 fps) the platform walks
 * waypoints 0..17; reaching waypoint 11 sets g_ShortyTunnelPhase, which (a) shows only the tunnel node list, (b)
 * makes Camera_BuildView use a quarter of the camera distance and (c) makes Exe_FrameUpdateB draw objects 4..7 (the
 * tunnel walls) whatever its origin cull says; waypoint 15 ends it. Concepts: a callback table (function pointers
 * indexed by stage kind) is how one executable drives 13 different overlays loaded at the same address; the overlay
 * never calls the executable's stage code, it is called by it. */
#include "shorty_stage.h"

/* ---- overlay state (BSS unless noted; names ours) ---------------------------------------------------------- */
extern s8  g_ShortyFinaleOn;            /* 801E663C step 15: doors open, lights to the finale preset */
extern s8  g_ShortyGateSwingOn;         /* 801E663D step 5: the gate leaves swing (ShortyGate_Swing) */
extern s8  g_ShortyFlockState;          /* 801E663E step 6: 0 idle, 1 the 32 sprites fly, 3 reset */
extern s8  g_ShortyCurtainOn;           /* 801E663F step 10: the dropping curtain */
extern s8  g_ShortyRibbonsOn;           /* 801E6640 step 12: the three ribbons */
extern s8  g_ShortyBalloonOn;           /* 801E6641 step 14: the two-sprite balloon */
extern s8  g_ShortyFeverFx;             /* 801E6642 Fever cue 1: the confetti burst */
extern s8  g_ShortyFeverBoost;          /* 801E6643 Fever cue 2: the platform runs faster, the script a step ahead */
extern s8  g_ShortyFeverLift;           /* 801E6644 Fever cue 0: the lift's lamp nodes */
extern s8  g_ShortyPlatformMoving;      /* 801E6645 */
extern s16 g_ShortyAnimDelay;           /* 801E6646 frames before the platform starts */
extern s8  g_ShortySkyOn;               /* 801E6648 */
extern s8  g_ShortyTunnelPhase;         /* 801E67D8 read by Exe_FrameUpdateB 8002F3D8 */
extern s8  g_ShortyStep;                /* 801E4365 (data) */
extern s8  g_ShortyBellDone;            /* 801E4364 (data) step 8: the one-shot sound 0x5502 */
extern s16 g_ShortyTunnelLightTick;     /* 801E4366 (data) */
extern s16 g_ShortyTunnelLightAlt;      /* 801E4368 (data) */
extern s8  g_ShortyFinaleLightsSet;     /* 801E4382 (data) */
extern u16 g_ShortyScrollTick;          /* 801E4380 (data) */
extern s16 g_ShortyScrollRow;           /* 801E437E (data) */

/* the moving platform (801E4A94) and the second mover (801E4AB4): see shorty_stage_movers.c */
typedef struct {
    s16 x, y, z;                /* +0x00 position */
    s16 pad06;
    s16 speed;                  /* +0x08 world units per vblank */
    s16 heading;                /* +0x0A yaw, 4096 = 360 degrees */
    s16 turn;                   /* +0x0C last heading step */
    s16 pad0e;
    s16 waypoint;               /* +0x10 index into the locator path */
} ShortyMover;
extern ShortyMover g_ShortyPlatform;    /* 801E4A94 */
extern ShortyMover g_ShortyLift;        /* 801E4AB4 */

/* light presets handed to the executable (data) */
extern u8 g_ShortyLightColours[];       /* 801E3F10 3 x 4 bytes */
extern u8 g_ShortyLightMatrices[];      /* 801E3F1C 3 MATRIX */
extern u8 g_ShortyLightParams[];        /* 801E3F7C 9 x 8 bytes */
/* light blocks as byte structures: retail copies them with lwl/lwr */
typedef struct { u8 b[8]; } LightWord2;
typedef struct { LightWord2 a, b, c; } LightParam;
typedef struct { u8 r, g, b, cd; } LightColour;
extern LightColour *g_ShortyLightPresetColour[];  /* 801E426C [4] */
extern MATRIX *g_ShortyLightPresetMatrix[];  /* 801E427C [4] */
extern LightParam *g_ShortyLightPresetParam[];   /* 801E428C [4] */
extern s16 g_ShortyTunnelNodes[11];     /* 801E4254 the nodes drawn in the tunnel phase */
extern VECTOR g_ShortyNodeScale;        /* 801DB1E8 (data) 0x1018 x 3: +0.6 % */

/* the executable's light blend state (80060710..800608DF, Light_Update 80022D48 reads it) */
extern LightParam g_LightTargetParam[];        /* 80060710 3 x 0x18 bytes */
extern MATRIX g_LightTargetMatrix[];    /* 80060758 */
extern s32 g_LightTimeA[3];             /* 800607B8 */
extern s32 g_LightTimeB[3];             /* 800607C8 */
extern LightColour g_LightTargetColour[3];      /* 800607D8 */
extern s32 g_LightTimeC[3];             /* 800607E8 */
extern s32 g_LightElapsedA[3];          /* 800608A0 */
extern s32 g_LightElapsedB[3];          /* 800608B0 */
extern s32 g_LightElapsedC[3];          /* 800608D0 */

/* the executable's per-stage event outputs this overlay reads (StageEvent_Update 8002FC80) */
extern u8 g_StageFeverCue;              /* 8005FC82 */
extern s8 g_StageFeverCueKind;          /* 8005FC03 */
extern u8 g_HypeLevelUpTick;            /* 8005FC90 */
extern u8 g_HypeVoiceTick;              /* 8005FC91 */
extern u8 g_HypeShotRequest;            /* 8005FC93 */
extern s8 g_HypeShotLevel;              /* 8005FBBF */
extern s8 g_HypeLevel;                  /* 8005FB70 */
extern u8 g_8005FCA0;                   /* 8005FCA0 */
extern u8 g_8005FBC4;                   /* 8005FBC4 */

/* other routines of this overlay */
void ShortyFx_ResetFlock(s32 i);                /* 801DCC10 */
void ShortyFx_InitTrails(void);                 /* 801DFC7C */
void ShortyFx_InitFireflies(StageRecordHead *stage); /* 801DDF24 */
void ShortyFx_InitPanels(void);                 /* 801DEC68 */
void ShortyFx_InitCurtain(void);                /* 801DBB84 */
void ShortyFx_InitRibbons(void);                /* 801DBE84 */
void ShortyFx_InitBalloon(void);                /* 801DC31C */
void ShortyFx_InitBeacons(void);                /* 801DC638 */
void ShortyFx_InitGateSwing(void);              /* 801DCE78 */
void ShortyFx_InitDoors(void);                  /* 801DD400 */
void ShortyFx_InitFeverFx(void);                /* 801E1964 */
void ShortyFx_InitConfetti(void);               /* 801E1CF8 */
void ShortyFx_InitSparks(void);                 /* 801E2050 */
void ShortyMover_InitPlatform(ShortyMover *m);  /* 801DDDE4 */
void ShortyMover_InitLift(ShortyMover *m);      /* 801DE71C */
void ShortyFx_Flock(void);                      /* 801DC90C */
void ShortyFx_Fans(void);                       /* 801DCB28 */
void ShortyFx_Panels(void);                     /* 801DF464 */
void ShortyFx_GateSwing(void);                  /* 801DCEA8 */
void ShortyFx_Signs(void);                      /* 801DD094 */
void ShortySky_Draw(void);                      /* 801E1394 */
s32  ShortyFx_Beacons(void);                    /* 801DC704 */
s32  ShortyFx_Ribbons(void);                    /* 801DC034 */
void ShortyFx_Balloon(void);                    /* 801DC3AC */
void ShortyFx_Curtain(void);                    /* 801DBCC8 */
void ShortyFx_Doors(void);                      /* 801DD41C */
void ShortyFx_FeverFx(void);                    /* 801E1998 */
void ShortyFx_Trails(void);                     /* 801DFF4C */
void ShortyMover_StepPlatform(void);            /* 801DDD4C */
void ShortyLift_Update(void);        /* 801DDF5C */
void ShortyStage_SetNodeFlags(s8 tunnel);      /* 801E0A7C */
void ShortyStage_ScrollTextures(s8 on);        /* 801E0D70 */
void ShortyStage_SetLightPreset(s8 preset, s32 frames);   /* 801E0F74 */
void ShortyStage_PostDrawBody(void);            /* 801DB8EC */
void ShortyStage_SetupNodes(StageRecordHead *stage); /* 801DB8F4 */
void ShortyFx_InitSigns(void);         /* 801DD9EC */
void Shorty_StageEventCamera(void);             /* 801E24C4 */
void Shorty_RigInverse(MATRIX *m);              /* 801E26F4 */
void Shorty_ToRigSpace(MATRIX *m, VECTOR *v, VECTOR *out);   /* 801E2770 */
void ShortyStage_StepDispatcher(void);          /* 801DB430 */
void ShortyStage_Setup(StageRecordHead *stage); /* 801DB234 */
void ShortyStage_Update(StageRecordHead *stage);/* 801DB388 */

/* ============================================================================================================ */
/* 801E2DAC g_StageUpdate[5] */
void ShortyStage_UpdateCallback(StageRecordHead *stage)
{
    ShortyStage_Update(stage);
}

/* 801E2DCC g_StagePreDraw[5] */
void ShortyStage_PreDrawCallback(void)
{
    ShortyStage_StepDispatcher();
    Light_Update();
}

/* 801E2DF4 g_StagePostDraw[5] */
void ShortyStage_PostDrawCallback(void)
{
    ShortyStage_PostDrawBody();
}

/* 801E2E14 g_StageInit[5]: arena in, arena out (this stage allocates nothing) */
u8 *ShortyStage_InitCallback(u8 *arena)
{
    ShortyStage_Setup(g_StageObject);
    Light_SetStageLights(g_ShortyLightColours, g_ShortyLightMatrices, g_ShortyLightParams);
    return arena;
}

/* 801DB8EC: the post-draw body is empty in retail */
void ShortyStage_PostDrawBody(void)
{
}

/* ============================================================================================================ */
/* 801DB234 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 10 of 85 words, 12 bytes shorter. */
void ShortyStage_Setup(StageRecordHead *stage)
{
    s32 i;

    g_ShortyFinaleOn = 0;
    g_ShortyGateSwingOn = 0;
    g_ShortyFlockState = 0;
    g_ShortyCurtainOn = 0;
    g_ShortyRibbonsOn = 0;
    g_ShortyBalloonOn = 0;
    g_ShortyFeverFx = 0;
    g_ShortyFeverBoost = 0;
    g_ShortyFeverLift = 0;
    g_ShortyPlatformMoving = 0;
    g_ShortySkyOn = 1;
    g_ShortyAnimDelay = 0x28A;
    g_ShortyTunnelPhase = 0;
    ShortyStage_SetNodeFlags(0);
    ShortyStage_SetupNodes(stage);
    ShortyFx_InitSigns();
    for (i = 0; i < 32; i++)
        ShortyFx_ResetFlock(i);
    ShortyFx_InitTrails();
    ShortyFx_InitFireflies(stage);
    ShortyFx_InitPanels();
    ShortyFx_InitCurtain();
    ShortyFx_InitRibbons();
    ShortyFx_InitBalloon();
    ShortyFx_InitBeacons();
    ShortyFx_InitGateSwing();
    ShortyFx_InitDoors();
    ShortyStage_ScrollTextures(0);
    ShortyFx_InitFeverFx();
    ShortyFx_InitConfetti();
    ShortyFx_InitSparks();
    ShortyMover_InitPlatform(&g_ShortyPlatform);
    ShortyMover_InitLift(&g_ShortyLift);
    ShortyStage_SetLightPreset(0, 5);
}

/* 801DB388: the dancers and the camera ride on root object 0 (the platform), turned 180 degrees about y and
 * raised 0x82 units */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 44 words, 8 bytes longer. */
void ShortyStage_Update(StageRecordHead *stage)
{
    MATRIX m;
    MATRIX *src = stage->node[0].local;

    *(u32 *)&m.m[0][0] = *(u32 *)&src->m[0][0];         /* the 3x3 rotation (five words) */
    *(u32 *)&m.m[0][2] = *(u32 *)&src->m[0][2];
    *(u32 *)&m.m[1][1] = *(u32 *)&src->m[1][1];
    *(u32 *)&m.m[2][0] = *(u32 *)&src->m[2][0];
    *(u32 *)&m.m[2][2] = *(u32 *)&src->m[2][2];
    m.t[0] = stage->object[0].t[0];
    m.t[1] = stage->object[0].t[1] + 0x82;
    m.t[2] = stage->object[0].t[2];
    RotMatrixY(0x800, &m);
    Side_SetBaseMatrix(0, &m);
    Side_SetBaseMatrix(1, &m);
    Stage_SetRigMatrix(&m);
}

/* ============================================================================================================ */
/* 801DB430: the per-frame script (pre-draw) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 101 of 303 words, 8 bytes shorter. */
void ShortyStage_StepDispatcher(void)
{
    Shorty_StageEventCamera();
    g_ShortyStep = (u8)g_ShortyPlatform.waypoint;
    if (g_ShortyFeverBoost == 1)
        g_ShortyStep = (u8)g_ShortyPlatform.waypoint + 1;

    switch ((s8)(g_ShortyStep - 5)) {       /* jump table 801DB1BC, 11 entries */
    case 0:                                 /* step 5 */
        g_ShortyGateSwingOn = 1;
        break;
    case 1:                                 /* step 6 */
        g_ShortyFlockState = 1;
        g_ShortyBellDone = 0;
        break;
    case 3:                                 /* step 8: once, if root object 2 is on screen */
        if (g_ShortyBellDone == 0) {
            if (g_StageObject->visible[2] == 1)
                Sfx_Play(0x5502, -1, -1, -1);
            g_ShortyBellDone = 1;
        }
        break;
    case 5:                                 /* step 10 */
        g_ShortyCurtainOn = 1;
        break;
    case 6:                                 /* step 11: the tunnel */
        g_ShortyTunnelPhase = 1;
        break;
    case 7:                                 /* step 12 */
        g_ShortyRibbonsOn = 1;
        break;
    case 9:                                 /* step 14 */
        g_ShortyBalloonOn = 1;
        break;
    case 10:                                /* step 15: out of the tunnel, the finale */
        g_ShortyRibbonsOn = 0;
        g_ShortySkyOn = 1;
        g_ShortyFinaleOn = 1;
        g_ShortyTunnelPhase = 0;
        ShortyStage_SetNodeFlags(0);
        break;
    }

    switch (g_ShortyTunnelPhase) {
    case 0:
        ShortyFx_Flock();
        ShortyFx_Fans();
        ShortyFx_Panels();
        ShortyStage_ScrollTextures(1);
        if (g_ShortyGateSwingOn == 1)
            ShortyFx_GateSwing();
        g_CameraDistQuarter = 0;
        break;
    case 1:
        if (g_ShortyPlatform.waypoint >= 12) {
            g_ShortyTunnelLightTick++;
            if (g_ShortyTunnelLightTick >= 6) {
                g_ShortyTunnelLightTick = 0;
                ShortyStage_SetLightPreset(g_ShortyTunnelLightAlt + 2, 6);     /* presets 2 and 3 alternate */
                g_ShortyTunnelLightAlt = (g_ShortyTunnelLightAlt + 1) & 1;
            }
        }
        g_StageObjectsReset = 1;
        g_CameraDistQuarter = 1;
        break;
    }

    ShortyFx_Signs();
    ShortyStage_SetNodeFlags(0);
    if (g_ShortySkyOn == 1)
        ShortySky_Draw();
    ShortyFx_Beacons();
    if (g_ShortyRibbonsOn == 1)
        ShortyFx_Ribbons();
    if (g_ShortyBalloonOn == 1)
        ShortyFx_Balloon();
    if (g_ShortyCurtainOn == 1)
        ShortyFx_Curtain();
    if (g_ShortyFinaleOn == 1)
        ShortyFx_Doors();
    if (g_ShortyFeverFx == 1)
        ShortyFx_FeverFx();
    ShortyFx_Trails();

    if (g_GameType != 4) {                  /* not in Dance View */
        g_ShortyAnimDelay -= g_FrameStep;
        if (g_ShortyAnimDelay < 1) {
            g_ShortyAnimDelay = 0;
            ShortyMover_StepPlatform();
            ShortyLift_Update();
        }
    }

    if (g_StageFeverCue == 1) {
        if (g_StageFeverCueKind == 0 && g_ShortyFeverLift == 0)
            g_ShortyFeverLift = 1;
        if (g_StageFeverCueKind == 1 && g_ShortyFeverFx == 0)
            g_ShortyFeverFx = 1;
        if (g_StageFeverCueKind == 2 && g_ShortyFeverBoost == 0)
            g_ShortyFeverBoost = 1;
    }
}

/* ============================================================================================================ */
/* 801DB8F4: per-node set-up at load. Every node but 20 and 21 (the locators) gets OT bias 0x200 (node 0: 0x200 -
 * 0x16C, node 31: 0x200 - 200) and, but node 0, its local matrix rebuilt and scaled by 0x1018/0x1000 (+0.6 %);
 * node 39 is scaled once more by (0x107C, 0x107C, 0x1018). Nodes 6, 10 and 11 get fixed rotations. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 160 words, 632 bytes longer. */
void ShortyStage_SetupNodes(StageRecordHead *stage)
{
    VECTOR scale;
    StageNode *n;
    s16 i;

    for (i = 0; i < g_StageObject->nodes; i++) {
        if ((u32)(i - 20) >= 2) {
            g_StageObject->ot_bias[i] = 0x200;
            if (i == 0)
                g_StageObject->ot_bias[i] -= 0x16C;
        }
        if (i == 31)
            g_StageObject->ot_bias[31] -= 200;
    }
    scale = g_ShortyNodeScale;
    for (i = 0; i < g_StageObject->nodes; i++) {
        if ((u32)(i - 20) >= 2 && i != 0) {
            n = &g_StageObject->node[i];
            Node_RotMatrix(&n->rot, n->local);
            ScaleMatrix(n->local, &scale);
        }
        if (i == 39) {
            scale.vx += 100;
            scale.vy += 100;
            n = &g_StageObject->node[39];
            Node_RotMatrix(&n->rot, n->local);
            ScaleMatrix(n->local, &scale);
        }
    }
    {
        n = &g_StageObject->node[6];
        Node_RotMatrix(&n->rot, n->local);
        RotMatrixY(-0x200, n->local);
    }
    {
        n = &g_StageObject->node[10];
        Node_RotMatrix(&n->rot, n->local);
        RotMatrixY(0x400, n->local);
    }
    {
        n = &g_StageObject->node[11];
        Node_RotMatrix(&n->rot, n->local);
        RotMatrixX((g_SinTable[0xC00] * 0x4B >> 10) + 0x180, n->local);
    }
}

/* 801E0A7C: the node draw flags. tunnel == 0: every node but the locators 20 and 21 drawn, node 31 hidden;
 * tunnel == 1: only the eleven nodes of g_ShortyTunnelNodes. Dance View (game type 4) hides nodes 1..5. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 11 of 117 words, 12 bytes shorter. */
void ShortyStage_SetNodeFlags(s8 tunnel)
{
    s16 i, j, k;

    switch (tunnel) {
    case 0:
        for (i = 0; i <= g_StageObject->nodes; i++) {
            if ((u32)(i - 20) >= 2)
                g_StageObject->draw[i] = 1;
            if (i == 31)
                g_StageObject->draw[i] = 0;
        }
        break;
    case 1:
        for (j = 0; j <= g_StageObject->nodes; j++)
            if ((u32)(j - 20) >= 2)
                g_StageObject->draw[j] = 0;
        for (k = 0; k < 11; k++)
            g_StageObject->draw[g_ShortyTunnelNodes[k]] = 1;
        break;
    }
    if (g_GameType == 4) {
        g_StageObject->draw[1] = 0;
        g_StageObject->draw[2] = 0;
        g_StageObject->draw[3] = 0;
        g_StageObject->draw[4] = 0;
        g_StageObject->draw[5] = 0;
    }
}

/* 801E0F74: start a blend of the executable's three lights to preset `preset` over `frames` frames */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 15 of 112 words, 48 bytes shorter. */
void ShortyStage_SetLightPreset(s8 preset, s32 frames)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        Copy32Bytes(&g_LightTargetMatrix[i], &g_ShortyLightPresetMatrix[preset][i]);
        g_LightTargetParam[i].a = g_ShortyLightPresetParam[preset][i].a;
        g_LightTargetParam[i].b = g_ShortyLightPresetParam[preset][i].b;
        g_LightTargetParam[i].c = g_ShortyLightPresetParam[preset][i].c;
        g_LightTargetColour[i] = g_ShortyLightPresetColour[preset][i];
        g_LightElapsedC[i] = 0;
        g_LightTimeC[i] = frames;
        g_LightElapsedA[i] = 0;
        g_LightTimeA[i] = frames;
        g_LightElapsedB[i] = 0;
        g_LightTimeB[i] = frames;
    }
}

/* 801E0D70: the two scrolling texture strips (MoveImage copies of a 16 x 1 texel row inside VRAM), with the row
 * walking 0..13 at step 9..10 and back at the finale */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 129 words, 24 bytes shorter. */
void ShortyStage_ScrollTextures(s8 on)
{
    RECT r;
    TimSprite *s6 = &g_StageSheets[6];
    TimSprite *s2 = &g_StageSheets[2];
    TimSprite *s7 = &g_StageSheets[7];
    TimSprite *s3 = &g_StageSheets[3];

    if (g_ShortyPlatform.waypoint == 9) {
        ShortyStage_SetLightPreset(1, 30);
        g_ShortyFinaleLightsSet = 0;
    }
    if (g_ShortyFinaleOn == 1 && g_ShortyFinaleLightsSet == 0) {
        ShortyStage_SetLightPreset(0, 30);
        g_ShortyFinaleLightsSet = 1;
    }
    if (g_ShortyPlatform.waypoint == 10) {
        g_ShortyScrollTick = (g_ShortyScrollTick + 1) & 3;
        if (g_ShortyScrollTick == 0) {
            g_ShortyScrollRow++;
            if (g_ShortyScrollRow > 12)
                g_ShortyScrollRow = 13;
        }
    }
    if (g_ShortyFinaleOn == 1) {
        g_ShortyScrollTick = (g_ShortyScrollTick + 1) & 3;
        if (g_ShortyScrollTick == 0) {
            g_ShortyScrollRow--;
            if (g_ShortyScrollRow < 1)
                g_ShortyScrollRow = 0;
        }
    }
    if (on == 0)
        g_ShortyScrollRow = 0;
    r.x = s6->clut_rect.x;                       /* 80055384 */
    r.y = s6->clut_rect.y + g_ShortyScrollRow;
    r.w = 16;
    r.h = 1;
    MoveImage(&r, s2->clut_rect.x, s2->clut_rect.y + 6);
    r.x = s7->clut_rect.x;                    /* 800553B4 */
    r.y = s7->clut_rect.y + g_ShortyScrollRow;
    r.w = 16;
    r.h = 1;
    MoveImage(&r, s3->clut_rect.x, s3->clut_rect.y + 5);
}

/* ============================================================================================================ */
/* 801E24C4: the stage's share of the match camera. Hype level 2 (or a rise to it) asks the camera for the hype
 * shot; a stage cue (8005FB46: 0, 1, 2) picks the event shot type 0 with slot 15, 16 or 17 for 8, 8 or 4 beats
 * (0x800 / 0x400); cue 0 also turns on the look-target override and feeds it the lift's position in rig space,
 * cue 1 turns the stage rig off for Camera_BuildView. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 22 of 140 words, 4 bytes shorter. */
void Shorty_StageEventCamera(void)
{
    MATRIX inv;
    VECTOR v;

    if (g_HypeLevelUpTick == 1 && g_HypeLevel != 2) {
        g_HypeShotRequest = g_HypeLevelUpTick;
        g_HypeShotLevel = g_HypeLevel;
    }
    if (g_HypeLevel == 2 && g_ShortyTunnelPhase == 0 && g_HypeShotLevel < 2) {
        g_HypeShotRequest = 1;
        g_HypeShotLevel = g_HypeLevel;
    }
    if (g_HypeVoiceTick != 0) {
        g_8005FCA0 = 1;
        g_8005FBC4 = 1;
    }
    if (g_StageEventCueChanged == 1) {
        switch (g_StageEventCue) {
        case 0:
            g_StageEventShotType = 0;
            g_StageEventShotLen = 0x800;
            g_StageEventShotSlot = 15;
            g_StageLookTarget.on = 1;
            g_8005FB6E = 0;
            g_StageRigOff = 0;
            break;
        case 1:
            g_StageEventShotType = 0;
            g_StageEventShotLen = 0x800;
            g_StageEventShotSlot = 16;
            g_StageLookTarget.on = 0;
            g_8005FB6E = 0;
            g_StageRigOff = 1;
            break;
        case 2:
            g_StageEventShotType = 0;
            g_StageEventShotLen = 0x400;
            g_StageEventShotSlot = 17;
            g_StageLookTarget.on = 0;
            g_8005FB6E = 0;
            g_StageRigOff = 0;
            break;
        }
    }
    v.vx = g_ShortyLift.x;
    v.vy = g_ShortyLift.y;
    v.vz = g_ShortyLift.z;
    Shorty_RigInverse(&inv);
    Shorty_ToRigSpace(&inv, &v, &v);
    if (g_StageLookTarget.on == 1 && g_StageEventCue == 0) {
        g_StageLookTarget.x = v.vx;
        g_StageLookTarget.y = v.vy;
        g_StageLookTarget.z = v.vz;
    }
}

/* 801E26F4: the transpose (= inverse, for a rotation) of the stage rig's 3x3 part */
void Shorty_RigInverse(MATRIX *m)
{
    MATRIX r;

    Copy32Bytes(&r, &g_StageObject->rig);
    m->m[0][0] = r.m[0][0]; m->m[1][0] = r.m[0][1]; m->m[2][0] = r.m[0][2];
    m->m[0][1] = r.m[1][0]; m->m[1][1] = r.m[1][1]; m->m[2][1] = r.m[1][2];
    m->m[0][2] = r.m[2][0]; m->m[1][2] = r.m[2][1]; m->m[2][2] = r.m[2][2];
}

/* 801E2770 (entry: loads g_StageObject into a3, then falls into 801E2778): out = m * (v - rig translation) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 24 words, 88 bytes longer. */
void Shorty_ToRigSpace(MATRIX *m, VECTOR *v, VECTOR *out)
{
    VECTOR d;
    StageRecordHead *st = g_StageObject;

    d.vx = v->vx - st->rig.t[0];
    d.vy = v->vy - st->rig.t[1];
    d.vz = v->vz - st->rig.t[2];
    ApplyMatrixLV(m, &d, out);
}
