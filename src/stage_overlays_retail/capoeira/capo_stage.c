/* capo_stage.c -- the frame of Capoeira's stage: what is on, in which order it is drawn, the lights and the turn.
 *
 * g_CapoFlags says what is on. The stage starts with its walls open on the jungle outside (CAPO_SKY). After 800
 * vblanks they close again and the animal comes in. The three special sections of the song then switch on the tunnel with
 * the flyers and the turning floor (0), the visitor in the tunnel (1) and the meteor (2). */
#include "capo_stage.h"

s32 CapoStage_Init(CapoBuffer *memory);                           /* 801DBA30 */
s32 CapoStage_Update(s32 unused);                                    /* 801DBC18 */
s32 CapoStage_Draw(void);                                         /* 801DBC64 */

#define SFX_HUM_SLOT 0x15
#define SFX_HUM      0x5A02

/* the animal's eight parts, all shown or all hidden */
#define SHOW_WALKER(on) { \
    g_StageObject->draw[0] = (on); g_StageObject->draw[1] = (on); g_StageObject->draw[2] = (on); \
    g_StageObject->draw[3] = (on); g_StageObject->draw[4] = (on); g_StageObject->draw[5] = (on); \
    g_StageObject->draw[6] = (on); g_StageObject->draw[7] = (on); }

/* 801DBA30, 488 bytes: returns the first byte after what the stage builds in `memory` */
s32 CapoStage_Init(CapoBuffer *memory)
{
    CapoDoors_Init();
    memset(g_CapoFlyers, 0, sizeof(g_CapoFlyers));
    g_CapoBuffers[0] = memory++;
    g_CapoBuffers[1] = memory++;
    g_CapoFlags = 0;
    CapoFloor_Init(g_CapoBuffers[0]);
    CapoFloor_Init(g_CapoBuffers[1]);
    CapoTunnel_Init(g_CapoBuffers[0]);
    CapoTunnel_Init(g_CapoBuffers[1]);
    g_CapoHum = -1;
    g_StageObject->ot_bias[22] = 350;
    g_StageObject->ot_bias[21] = 350;
    g_StageObject->ot_bias[11] = 500;
    g_StageObject->draw[11] = 0;
    g_CapoAngle = 0;
    g_CapoSway.vx = 0;
    g_CapoSway.vy = 0;
    g_CapoSway.vz = 0;
    g_CapoSkyTime = 0;
    g_StageObject->draw[10] = 0;
    g_StageObject->ot_bias[10] = 750;
    g_CapoFlags |= CAPO_SKY;
    g_CapoWalker.eyes = 0;
    CapoWalker_Blink();
    SHOW_WALKER(0);
    g_StageObject->object[0].t[0] = -20000;
    g_CapoFlags |= CAPO_OPENING;
    return (s32)memory;
}

/* 801DBC18, 76 bytes: each frame, before the camera */
s32 CapoStage_Update(s32 unused)
{
    g_CapoTick++;
    g_CapoBuffer = g_CapoBuffers[g_CapoTick & 1];
    CapoStage_EventCamera();
    return 1;
}

/* 801DBC64, 100 bytes: each frame, after the camera */
s32 CapoStage_Draw(void)
{
    if (g_CameraPos.vy > 0 && g_CameraPos.vz > -4500)
        CapoFloor_Draw();
    CapoStage_Step();
    CapoTex_PulseLamps();
    CapoTex_PulseWalker();
    return 1;
}

/* 801DBCC8, 1644 bytes */
s32 CapoStage_Step(void)
{
    MATRIX m;
    s32 i;

    if (g_StageFeverCue == 1) {
        switch (g_StageFeverCueKind) {
        case 0:
            g_CapoFlags ^= CAPO_FLYERS;
            CapoStage_SetLightPreset(2, 64);
            g_StageObject->draw[21] = 0;
            g_StageObject->draw[22] = 0;
            if (g_CapoHum == -1) {
                Sfx_PlayInSlot(SFX_HUM_SLOT, SFX_HUM, -1, -1, -1);
                g_CapoHum = SFX_HUM_SLOT;
                Sfx_SetSlotVolume(g_CapoHum, 32, 32);
            }
            g_CapoFlags |= CAPO_OPENING | CAPO_TURN;
            g_CapoFlags ^= CAPO_READY;
            g_CapoFlags |= 0x2000;
            break;
        case 1:
            g_StageObject->draw[11] = 1;
            RotMatrixY(0x400, NODE(11)->local);
            g_StageObject->object[4].t[0] = 0;
            g_StageObject->object[4].t[1] = 2000;
            g_StageObject->object[4].t[2] = -9000;
            g_CapoVisitorTime = 0;
            g_CapoFlags &= ~CAPO_VIEWS;
            g_CapoFlags |= CAPO_APPROACH;
            g_CapoFlags &= ~CAPO_FLYERS;
            CapoVisitor_SetFace(0, 0);
            break;
        case 2:
            g_CapoMeteor.state = 0;
            g_CapoMeteor.time = 0;
            g_StageObject->scale[3].vx = 0x800;
            g_StageObject->scale[3].vy = 0x800;
            g_StageObject->scale[3].vz = 0x800;
            g_StageObject->draw[10] = 1;
            CapoMeteor_Place(-12673, 3038, -20153, 96);
            if (g_CapoHum == -1 && g_CapoFlags & CAPO_TUNNEL) {
                Sfx_PlayInSlot(SFX_HUM_SLOT, SFX_HUM, -1, -1, -1);
                g_CapoHum = SFX_HUM_SLOT;
                Sfx_SetSlotVolume(g_CapoHum, 32, 32);
            }
            CapoStage_SetLightPreset(2, 64);
            g_CapoFlags |= CAPO_METEOR | CAPO_OPENING;
            break;
        }
    }

    m = g_IdentityMatrix;
    RotMatrixY(g_CapoAngle, &m);
    CompMatrix(&g_CameraView, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    if (!(g_CapoFlags & CAPO_OPEN)) {
        if (g_CapoFlags & CAPO_CLOSED) {
            for (i = 0; i < 6; i++)
                CapoDoor_DrawClosed(i);
        } else {
            for (i = 0; i < 6; i++)
                CapoDoor_DrawMoving(i);
        }
    }
    CapoGates_Draw();
    if (g_CapoFlags & CAPO_TURN)
        CapoStage_Turn(4);
    if (g_CapoFlags & CAPO_WALKER)
        CapoWalker_Step();
    if (g_CapoFlags & CAPO_METEOR)
        CapoMeteor_Step();
    if (g_CapoFlags & CAPO_OPENING) {
        g_CapoFlags &= ~CAPO_CLOSED;
        CapoDoors_Open(g_CapoDoorMoves);
    }
    if (g_CapoFlags & CAPO_CLOSING) {
        g_CapoFlags &= ~CAPO_OPEN;
        CapoDoors_Close(g_CapoDoorMoves);
    }
    if (g_CapoFlags & CAPO_FLYERS) {
        if ((g_CapoTick & 7) == 7)
            CapoFlyer_Add(g_CapoBuffer->tunnel[0][0].vx, g_CapoBuffer->tunnel[0][0].vy, g_CapoBuffer->tunnel[0][0].vz,
                          (g_CapoTick >> 2) % 8);
        CapoFlyers_Move();
        CapoFlyers_Draw();
    }
    if (g_CapoFlags & CAPO_SKY) {
        CapoSky_Draw(g_CapoSkyTime);
        g_CapoSkyTime += g_FrameStep;
        if (g_CapoFlags & CAPO_CLOSED) {
            g_CapoFlags &= ~CAPO_VIEWS;
            g_CapoFlags |= CAPO_TUNNEL;
            CapoTunnel_Draw();
        }
        if (g_CapoSkyTime > 800 && !(g_CapoFlags & (CAPO_CLOSED | CAPO_CLOSING))) {
            g_CapoFlags |= CAPO_CLOSING;
            CapoStage_SetLightPreset(1, 64);
            if (g_PlayerCharacter[0] == 14 || g_PlayerCharacter[1] == 14) {
                g_CapoFlags |= CAPO_READY;
            } else {
                SHOW_WALKER(1);
                CapoMover_Reset(&g_CapoWalker.walk);
                CapoMover_Reset(&g_CapoWalker.hop);
                g_CapoWalker.side = 1;
                g_CapoWalker.eyes = 1;
                g_CapoFlags |= CAPO_WALKER;
            }
        }
    }
    if (g_CapoFlags & CAPO_ARRIVED && !(g_CapoFlags & CAPO_CLOSED))
        CapoVisitor_Arrive();
    if (g_CapoFlags & CAPO_APPROACH && !(g_CapoFlags & CAPO_CLOSED)) {
        CapoTex_Scroll(0, 192, 151, 63, 5);
        CapoVisitor_Approach();
    }
    if (g_CapoFlags & CAPO_TUNNEL && !(g_CapoFlags & CAPO_CLOSED)) {
        CapoTex_Scroll(0, 192, 151, 63, 8);
        CapoTunnel_Draw();
    }
    return 1;
}

/* 801DC334, 608 bytes: asks for the camera shots of the stage and points the camera at what comes */
s32 CapoStage_EventCamera(void)
{
    MATRIX *m;

    if (g_HypeVoiceTick) {
        g_8005FBC4 = 1;
        g_8005FCA0 = 1;
    }
    if (g_SectionTurn == 3 && g_StageEventCamBusy == 0 && g_HypeLevel == 2 && !(g_CapoFlags & CAPO_SIDEWAYS)
        && g_HypeShotLevel == 1) {
        g_HypeShotLevel = 2;
        g_HypeShotRequest = 1;
    }
    if (g_HypeLevel > 0 && g_CapoFlags & CAPO_READY && g_HypeShotLevel <= 0) {
        g_HypeShotLevel = 1;
        g_HypeShotRequest = 1;
    }
    if (g_StageEventCueChanged == 1) {
        switch (g_StageEventCue) {
        case 1:
            g_StageEventShotType = 0;
            g_StageEventShotLen = 0x400;
            g_StageEventShotSlot = 27;
            g_StageLookTarget.on = 1;
            g_8005FB6E = 0;
            break;
        case 2:
            g_StageEventShotType = 0;
            g_StageEventShotLen = 0x200;
            g_StageEventShotSlot = 28;
            g_StageLookTarget.on = 1;
            g_8005FB6E = 0;
            break;
        case 3:
            g_StageEventShotType = 0;
            g_StageEventShotLen = 0x100;
            g_StageEventShotSlot = 29;
            g_StageLookTarget.on = 0;
            g_8005FB6E = 0;
            break;
        case 0:
        case 4:
            g_StageEventShotType = 2;
            g_StageEventShotLen = 0x400;
            g_StageEventShotSlot = 3;
            g_StageLookTarget.on = 0;
            g_8005FB6E = 0;
            break;
        }
    }
    if (g_StageEventCue == 1) {
        m = &g_StageObject->object[4];
        g_StageLookTarget.x = m->t[0];
        g_StageLookTarget.y = m->t[1];
        g_StageLookTarget.z = m->t[2];
    }
    if (g_StageEventCue == 2) {
        m = &g_StageObject->object[3];
        g_StageLookTarget.x = m->t[0];
        g_StageLookTarget.y = m->t[1];
        g_StageLookTarget.z = m->t[2];
    }
    return 1;
}

/* 801DCC8C, 452 bytes: blends the executable's three lights to a preset in `frames` frames */
s32 CapoStage_SetLightPreset(s8 preset, s32 frames)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        Copy32Bytes(&g_LightTargetMatrix[i], &g_CapoLightMatrices[preset]->light[i]);
        g_LightTargetParam[i].a = g_CapoLightParams[preset]->light[i].a;
        g_LightTargetParam[i].b = g_CapoLightParams[preset]->light[i].b;
        g_LightTargetParam[i].c = g_CapoLightParams[preset]->light[i].c;
        g_LightTargetColour[i] = g_CapoLightColours[preset]->light[i];
        g_LightElapsedC[i] = 0;
        g_LightTimeC[i] = frames;
        g_LightElapsedA[i] = 0;
        g_LightTimeA[i] = frames;
        g_LightElapsedB[i] = 0;
        g_LightTimeB[i] = frames;
    }
    return 1;
}

/* 801DD75C, 632 bytes: turns everything but the visitor round the middle of the floor */
s32 CapoStage_Turn(s32 step)
{
    MATRIX m;
    SVECTOR p;
    s32 flag[2];
    s32 i;

    m = g_IdentityMatrix;
    g_CapoAngle = (g_CapoAngle + step) & 0xFFF;
    RotMatrixY(g_CapoAngle, &m);
    g_CapoFlags &= ~CAPO_SIDEWAYS;
    if (abs(g_CapoAngle - 0x400) < 0x100 || abs(g_CapoAngle - 0xC00) < 0x100)
        g_CapoFlags |= CAPO_SIDEWAYS;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    for (i = 0; i < g_StageObject->roots; i++) {
        if (i == 4)
            continue;
        p.vx = g_StageObject->origin[i].vx;
        p.vy = g_StageObject->origin[i].vy;
        p.vz = g_StageObject->origin[i].vz;
        RotTransSV(&p, &p, flag);
        g_StageObject->object[i].t[0] = p.vx;
        g_StageObject->object[i].t[1] = p.vy;
        g_StageObject->object[i].t[2] = p.vz;
    }
    for (i = 0; i < g_StageObject->nodes; i++) {
        if (i == 4)
            continue;
        COPY_ROTATION(NODE(i)->local, &m);
    }
    return 1;
}

/* ---- what the executable calls ------------------------------------------------------------------------------ */
/* 801E2574, 8 bytes */
void CapoStage_Nothing(void)
{
}

/* 801E257C, 44 bytes */
void CapoStage_OnUpdate(s32 unused)
{
    Light_Update();
    CapoStage_Update(unused);
}

/* 801E25A8, 32 bytes */
void CapoStage_OnDraw(void)
{
    CapoStage_Draw();
}

/* 801E25C8, 68 bytes: `memory` is the free memory behind the stage; returns where it is free now */
s32 CapoStage_OnInit(CapoBuffer *memory)
{
    Light_SetStageLights(g_CapoColour0, g_CapoMatrix0, g_CapoParam0);
    return CapoStage_Init(memory);
}
