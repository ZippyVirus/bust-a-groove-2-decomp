/*
 * comet_runner.c -- the animated figure of BAG2 Comet's stage (root object 0 of the stage model; BUST2.BIN entry 233 item 0).
 * Retail reconstruction.
 *
 *   801E156C  CometRunner_Init
 *   801E15F8  CometRunner_Step          before, at and after the moment the visitors are out
 *   801E16FC  CometRunner_Pace          walks to and fro behind the gate
 *   801E18C4  CometRunner_Perform       flies out, then runs in a circle or plays one of two other clips
 *   801E1C88  CometRunner_InitClip
 *   801E1CE4  CometRunner_StepClip
 *   801E1E48  CometRunner_MapNodes
 *   801E1E78  CometRunner_PoseNodes
 *   801E1F58  CometDust_Init
 *   801E1FA4  CometDust_Add
 *   801E2050  CometDust_Step
 *   801E2FE8  CometRunner_Heading       the angles from one point to another
 *   801E30B8  CometRunner_DrawShadow
 *
 * The figure is a part of the stage model, but it moves like a dancer: a motion clip of the stage file is unpacked into a block
 * of channels, and a map says which model node takes which channel. In the circle it does not follow the circle itself. It
 * always turns towards a point that runs ahead on it, and goes 25 units that way.
 */
#include "comet_stage.h"

typedef struct {                /* 0x28 bytes */
    SVECTOR pos;                /* +0x00 */
    SVECTOR rot;                /* +0x08 */
    SVECTOR vel;                /* +0x10 */
    s16 unused18[3];
    s16 step;                   /* +0x1E pacing: place in the order of states; performing: 0 runs, 1 and 2 other clips */
    s16 sound;                  /* +0x20 its sound is due */
    s16 soundTimer;             /* +0x22 */
    s16 sounds;                 /* +0x24 sounds played; 15 end it */
    s16 state;                  /* +0x26 */
} CometRunner;

typedef struct {                /* 0x10 bytes: a puff of dust behind the runner */
    SVECTOR pos;                /* +0x00 */
    s16 frame;                  /* +0x08 */
    s16 timer;                  /* +0x0A also its brightness */
    s16 active;                 /* +0x0C */
    s16 tick;                   /* +0x0E */
} CometDust;

typedef struct {                /* the block of a clip being played, as in main_executable_retail/actor_core.c */
    s32 clip;                   /* +0x000 */
    u8 unused004[0x17C];
    u8 *stream[31][3];          /* +0x180 per channel; 0 = the clip does not move it */
    SVECTOR start[31];          /* +0x2F4 */
    SVECTOR value[31];          /* +0x3EC channel 0 is the figure's place, the others are angles */
} ClipBlock;

extern CometRunner g_CometRunner;           /* 801E6AE4 */
extern CometDust g_CometDust[10];           /* 801E6B14 */
extern s16 g_CometPaceOrder[6];             /* 801E3FDC */
extern SVECTOR g_CometCircleCentre;         /* 801E4474 */
extern s16 g_CometCircleAngle;              /* 801E447C */
extern s16 g_CometDustTick;                 /* 801E447E */
extern u16 g_CometClipTime;                 /* 801E6C04 half frames */
extern u8 g_CometClip;                      /* 801E6C06 */
extern u8 g_CometNodeChannel[30];           /* 801E6C14 0xFF = none */
extern ClipBlock g_CometClipBlock;          /* 801E6C34 */

void Clip_SeekFrame(ClipBlock *block, u16 clip, void *data, u32 frame);   /* 800126B8 */

void CometRunner_Pace(void);                                      /* 801E16FC */
void CometRunner_Perform(void);                                   /* 801E18C4 */
void CometRunner_InitClip(void);                                  /* 801E1C88 */
void CometRunner_StepClip(void);                                  /* 801E1CE4 */
void CometRunner_MapNodes(u8 *channel);                           /* 801E1E48 */
void CometRunner_PoseNodes(ClipBlock *block, MATRIX *local, u8 *channel);   /* 801E1E78 */
void CometDust_Init(void);                                        /* 801E1F58 */
void CometDust_Add(SVECTOR *pos);                                 /* 801E1FA4 */
void CometDust_Step(void);                                        /* 801E2050 */
SVECTOR CometRunner_Heading(SVECTOR *from, SVECTOR *to);          /* 801E2FE8 */
void CometRunner_DrawShadow(SVECTOR *pos);                        /* 801E30B8 */

void CometRunner_Init(void)                                             /* 801E156C */
{
    g_CometRunner.pos.vx = 0;
    g_CometRunner.pos.vy = 0x176;
    g_CometRunner.pos.vz = g_StageObject->origin[0].vz;
    g_CometRunner.vel.vx = 0;
    g_CometRunner.vel.vy = -0x64;
    g_CometRunner.vel.vz = 0xAA;
    g_CometRunner.rot.vx = 0;
    g_CometRunner.rot.vy = 0;
    g_CometRunner.rot.vz = 0;
    g_CometRunner.unused18[0] = 0;
    g_CometRunner.unused18[1] = 0;
    g_CometRunner.unused18[2] = 0;
    g_CometRunner.step = 0;
    g_CometRunner.state = 0;
    g_CometRunner.sound = 0;
    g_CometRunner.soundTimer = 0;
    g_CometRunner.sounds = 0;
    CometRunner_InitClip();
    CometDust_Init();
}

void CometRunner_Step(void)                                             /* 801E15F8 */
{
    switch (g_CometVisitorsDone) {
    case 0:
        CometRunner_Pace();
        break;
    case 1:
        Copy32Bytes(&g_StageObject->object[0], &g_IdentityMatrix);
        RotMatrixY(0, &g_StageObject->object[0]);
        g_StageObject->object[0].t[0] = g_CometRunner.pos.vx;
        g_StageObject->object[0].t[1] = g_CometRunner.pos.vy;
        g_StageObject->object[0].t[2] = g_CometRunner.pos.vz;
        g_CometRunner.rot.vy = 0;
        g_CometRunner.state = 0;
        g_CometVisitorsDone = 2;
        g_CometRunner.step = 0;
        break;
    case 2:
        CometRunner_Perform();
        break;
    }
    CometRunner_StepClip();
    CometRunner_DrawShadow(&g_CometRunner.pos);
}

void CometRunner_Pace(void)                                             /* 801E16FC */
{
    switch (g_CometRunner.state) {
    case 0:
        g_CometRunner.pos.vx += g_FrameStep * 4;
        if (g_CometRunner.pos.vx >= 331) {
            g_CometRunner.state = g_CometPaceOrder[g_CometRunner.step];
            g_CometRunner.step++;
        }
        break;
    case 1:
        g_CometRunner.rot.vy += 0x20;
        if (g_CometRunner.rot.vy >= 0x800) {
            g_CometRunner.state = g_CometPaceOrder[g_CometRunner.step];
            g_CometRunner.step++;
        }
        break;
    case 2:
        g_CometRunner.pos.vx -= g_FrameStep * 4;
        if (g_CometRunner.pos.vx <= -331) {
            g_CometRunner.state = g_CometPaceOrder[g_CometRunner.step];
            g_CometRunner.step++;
        }
        break;
    case 3:
        g_CometRunner.rot.vy -= 0x20;
        if (g_CometRunner.rot.vy <= 0) {
            g_CometRunner.state = g_CometPaceOrder[g_CometRunner.step];
            g_CometRunner.step++;
        }
        break;
    }
    if (g_CometRunner.step >= 6) g_CometRunner.step = 0;
    Copy32Bytes(&g_StageObject->object[0], &g_IdentityMatrix);
    RotMatrixY(0x1400 - g_CometRunner.rot.vy, &g_StageObject->object[0]);
    g_StageObject->object[0].t[0] = g_CometRunner.pos.vx;
    g_StageObject->object[0].t[1] = g_CometRunner.pos.vy;
    g_StageObject->object[0].t[2] = g_CometRunner.pos.vz;
}

void CometRunner_Perform(void)                                          /* 801E18C4 */
{
    SVECTOR goal;

    switch (g_CometRunner.state) {
    case 0:
        g_CometClip = 0;
        g_CometRunner.pos.vx += g_CometRunner.vel.vx;
        g_CometRunner.pos.vy -= g_CometRunner.vel.vy;
        g_CometRunner.pos.vz += g_CometRunner.vel.vz;
        g_CometRunner.vel.vy += 10;
        if (g_CometRunner.pos.vy <= 0) {
            g_CometCircleAngle = 0;
            g_CometCircleCentre.vx = g_CometRunner.pos.vx;
            g_CometCircleCentre.vy = g_CometRunner.pos.vy;
            g_CometCircleCentre.vz = g_CometRunner.pos.vz;
            g_CometRunner.vel.vy = -100;
            g_CometClip = 1;
            g_CometRunner.pos.vy = 0;
            g_CometRunner.state = 1;
            g_CometGateState = 3;
        }
        break;
    case 1:
        if ((rand() & 0xFF) == 0) g_CometRunner.step = (g_CometRunner.step & 1) + 1;
        switch (g_CometRunner.step) {
        case 0:
            goal.vx = g_CometCircleCentre.vx + (SIN(g_CometCircleAngle) * 0x400 >> 12);
            goal.vy = g_CometCircleCentre.vy;
            goal.vz = g_CometCircleCentre.vz + (COS(g_CometCircleAngle) * 0x400 >> 12);
            g_CometCircleAngle = (g_CometCircleAngle + g_FrameStep * 15) & 0xFFF;
            g_CometRunner.rot = CometRunner_Heading(&g_CometRunner.pos, &goal);
            g_CometRunner.pos.vy = 0;
            g_CometRunner.pos.vx += COS(g_CometRunner.rot.vy) * 25 >> 12;
            g_CometRunner.pos.vz += SIN(g_CometRunner.rot.vy) * 25 >> 12;
            Copy32Bytes(&g_StageObject->object[0], &g_IdentityMatrix);
            RotMatrixY(-g_CometRunner.rot.vy + 0x400, &g_StageObject->object[0]);
            g_CometDustTick = (g_CometDustTick + 1) & 7;
            if (g_CometDustTick == 0) CometDust_Add(&g_CometRunner.pos);
            break;
        case 1:
            g_CometClip = 2;
            break;
        case 2:
            g_CometClip = 3;
            break;
        }
        if (g_CometRunner.sounds < 15) {
            g_CometRunner.soundTimer -= g_FrameStep;
            if (g_CometRunner.soundTimer <= 0) {
                g_CometRunner.soundTimer = 0;
                g_CometRunner.sound = 1;
            }
            if (g_CometRunner.sound == 1) {
                Sfx_Play(0x5200, -1, 0x64, -1);
                if ((rand() & 7) == 0) Sfx_Play(0x5200, -1, 0x64, -1);
                g_CometRunner.sound = 0;
                g_CometRunner.soundTimer = rand() & 0x3F;
                g_CometRunner.sounds++;
            }
        }
        break;
    }
    CometDust_Step();
    g_StageObject->object[0].t[0] = g_CometRunner.pos.vx;
    g_StageObject->object[0].t[1] = g_CometRunner.pos.vy;
    g_StageObject->object[0].t[2] = g_CometRunner.pos.vz;
}

void CometRunner_InitClip(void)                                         /* 801E1C88 */
{
    s32 i;

    for (i = 0; i < 30; i++) g_CometNodeChannel[i] = 0xFF;
    CometRunner_MapNodes(g_CometNodeChannel);
    g_CometClipBlock.clip = 0;
    g_CometClipTime = 0;
    g_CometClip = 1;
}

void CometRunner_StepClip(void)                                         /* 801E1CE4 */
{
    if (g_StageObject->draw[0]) {
        Clip_SeekFrame(&g_CometClipBlock, g_CometClip, g_StageObject->clip[g_CometClip], g_CometClipTime >> 1);
        CometRunner_PoseNodes(&g_CometClipBlock, g_StageObject->local, g_CometNodeChannel);
        g_CometClipTime += g_FrameStep;
        while (g_StageObject->clipFrames[g_CometClip] * 2 <= g_CometClipTime) {
            if (g_CometClip != 2) {
                g_CometClipTime -= g_StageObject->clipFrames[g_CometClip] * 2;
            } else {
                g_CometClip = 1;
                g_CometRunner.step = 0;
            }
        }
    }
}

void CometRunner_MapNodes(u8 *channel)                                  /* 801E1E48 */
{
    channel[5] = 5;
    channel[4] = 7;
    channel[0] = 0;
    channel[6] = 12;
    channel[2] = 15;
    channel[1] = 18;
}

void CometRunner_PoseNodes(ClipBlock *block, MATRIX *local, u8 *channel)          /* 801E1E78 */
{
    u32 i;

    local->t[0] = block->value[0].vx >> 1;
    local->t[1] = block->value[0].vy >> 1;
    local->t[2] = block->value[0].vz >> 1;
    for (i = 0; i < 30; i++, local++)
        if (channel[i] != 0xFF && block->stream[channel[i] + 1][0] != 0)
            Node_RotMatrix(&block->value[channel[i] + 1], local);
}

void CometDust_Init(void)                                               /* 801E1F58 */
{
    CometDust *d = g_CometDust;
    s16 i;

    for (i = 0; i < 10; i++) {
        d->pos.vx = 0;
        d->pos.vy = 0;
        d->pos.vz = 0;
        d->frame = 0;
        d->timer = 0;
        d->tick = 0;
        d->active = 0;
        d++;
    }
}

void CometDust_Add(SVECTOR *pos)                                        /* 801E1FA4 */
{
    CometDust *d = g_CometDust;
    s16 i;

    for (i = 0; i < 10; i++) {
        if (d->active == 0) {
            d->pos.vx = pos->vx;
            d->pos.vy = pos->vy;
            d->pos.vz = pos->vz;
            d->timer = 0x80;
            d->frame = 0;
            d->tick = 0;
            d->active = 1;
            break;
        }
        d++;
    }
}

void CometDust_Step(void)                                               /* 801E2050 */
{
    CometDust *d = g_CometDust;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 10; i++) {
        if (d->active == 1) {
            d->tick = (d->tick + 1) & 1;
            if (d->tick == 0) d->frame++;
            if (d->frame >= 15) d->frame = 15;
            d->timer -= g_FrameStep;
            if (d->timer <= 0) {
                d->timer = 0;
                d->active = 0;
            }
            Sprite3D_DrawFT4(d->timer, d->timer, d->timer, &d->pos, g_EffectSheets[0].u + g_CometSmokeRects[d->frame].u,
                             g_EffectSheets[0].v + g_CometSmokeRects[d->frame].v, g_EffectSheets[3].clut + 0x2C0,
                             (s16)(g_EffectSheets[0].u + g_CometSmokeRects[d->frame].w),
                             (s16)(g_EffectSheets[0].v + g_CometSmokeRects[d->frame].h), g_EffectSheets[0].tpage, 0x40, 2,
                             g_OrderingTable);
        }
        d++;
    }
}

SVECTOR CometRunner_Heading(SVECTOR *from, SVECTOR *to)                 /* 801E2FE8 */
{
    SVECTOR way, r;

    way.vx = to->vx - from->vx;
    way.vy = to->vy - from->vy;
    way.vz = to->vz - from->vz;
    r.vx = -ratan2(way.vy, SquareRoot0(way.vx * way.vx + way.vz * way.vz));
    r.vy = ratan2(way.vz, way.vx);
    r.vz = -0x800;
    return r;
}

void CometRunner_DrawShadow(SVECTOR *pos)                               /* 801E30B8 */
{
    MATRIX view;
    MATRIX place = { { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } }, 0, { 0, 0, 0 } };
    SVECTOR corner[4];
    VECTOR scale;
    s32 depth, flag;
    s32 otz;
    POLY_FT4 *p;

    corner[0].vx = -50;
    corner[0].vz = -50;
    corner[1].vz = -50;
    corner[2].vx = -50;
    corner[1].vx = 50;
    corner[2].vz = 50;
    corner[3].vx = 50;
    corner[3].vz = 50;
    corner[0].vy = 0;
    corner[1].vy = 0;
    corner[2].vy = 0;
    corner[3].vy = 0;
    p = NEXT_PRIM(POLY_FT4);
    SetPolyFT4(p);
    p->tpage = g_CometSheets[4].tpage;
    p->clut = g_CometSheets[4].clut + 0x1C0;
    p->u0 = g_CometSheets[4].u + 0xA0;
    p->v0 = g_CometSheets[4].v + 0x20;
    p->u1 = g_CometSheets[4].u + 0xD0;
    p->v1 = g_CometSheets[4].v + 0x20;
    p->u2 = g_CometSheets[4].u + 0xA0;
    p->v2 = g_CometSheets[4].v + 0x50;
    p->u3 = g_CometSheets[4].u + 0xD0;
    p->v3 = g_CometSheets[4].v + 0x50;
    p->r0 = (pos->vy >> 2) + 0x64;
    p->g0 = (pos->vy >> 2) + 0x64;
    p->b0 = (pos->vy >> 2) + 0x64;
    view = g_CameraView;
    place.t[0] = pos->vx;
    place.t[1] = 0;
    place.t[2] = pos->vz;
    scale.vx = 0x3000 - pos->vy * 16;
    scale.vy = 0x1000;
    scale.vz = 0x3000 - pos->vy * 16;
    ScaleMatrix(&place, &scale);
    CompMatrix(&view, &place, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    otz = RotAverage4(&corner[0], &corner[1], &corner[2], &corner[3], (s32 *)&p->x0, (s32 *)&p->x1, (s32 *)&p->x2,
                      (s32 *)&p->x3, &depth, &flag) - 0x60;
    if (otz >= 0 && otz < 0x1000) addPrim(&g_OrderingTable[otz + 50], p);
}
