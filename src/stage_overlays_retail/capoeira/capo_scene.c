/* capo_scene.c -- what moves in Capoeira's stage besides the animal: pulsing colours, the visitor's face, the meteor,
 * the flyers and the scrolling tunnel picture.
 *
 * Colours and faces change without new pictures: MoveImage copies a few palette entries inside VRAM over the ones in use. */
#include "capo_stage.h"

s32 rand(void);                                                   /* 8004B5DC */
s32 CapoMeteor_Approach(void);                                    /* 801DF19C */
s32 CapoMeteor_Fall(void);                                        /* 801DF27C */
s32 CapoMeteor_Leave(void);                                       /* 801DF3A4 */

#define SFX_METEOR 0x5A01

/* 801DEE88, 212 bytes: swaps two pairs of colours in the visitor's palette */
s32 CapoVisitor_Twinkle(void)
{
    RECT a, b;

    setRECT(&a, g_CapoSheets[3].clut_rect.x + 6, g_CapoSheets[3].clut_rect.y + 2, 2, 1);
    setRECT(&b, g_CapoSheets[3].clut_rect.x + 8, g_CapoSheets[3].clut_rect.y + 2, 2, 1);
    MoveImage(&a, g_CapoSheets[3].clut_rect.x + (6 + (g_CapoBlinkTime & 1) * 2), g_CapoSheets[3].clut_rect.y + 1);
    MoveImage(&b, g_CapoSheets[3].clut_rect.x + (8 - (g_CapoBlinkTime & 1) * 2), g_CapoSheets[3].clut_rect.y + 1);
    g_CapoBlinkTime++;
    return 1;
}

/* 801DEF5C, 224 bytes: three colours each for the eyes and the mouth */
s32 CapoVisitor_SetFace(s8 eyes, s8 mouth)
{
    RECT a, b;

    setRECT(&a, g_CapoSheets[3].clut_rect.x + 13, g_CapoSheets[3].clut_rect.y + 2 + eyes, 3, 1);
    MoveImage(&a, g_CapoSheets[3].clut_rect.x + 13, g_CapoSheets[3].clut_rect.y + 1);
    setRECT(&b, g_CapoSheets[3].clut_rect.x + 10, g_CapoSheets[3].clut_rect.y + 3 - mouth, 3, 1);
    MoveImage(&b, g_CapoSheets[3].clut_rect.x + 10, g_CapoSheets[3].clut_rect.y + 1);
    return 1;
}

/* 0 to 7 and back in 32 pictures */
#define WAVE     abs(8 - ((g_CapoTick >> 1) & 0xF))
#define PULSE(k) (7 - ((7 - (k)) >> 3) - (k))

/* 801DF03C, 140 bytes: a palette row that goes from 0 to 7 and back in 32 pictures */
s32 CapoTex_PulseLamps(void)
{
    RECT r;
    s32 k, row;

    k = abs(8 - ((g_CapoTick >> 1) & 0xF));
    row = 7 - ((7 - k) >> 3);
    setRECT(&r, g_CapoSheets[6].clut_rect.x, g_CapoSheets[6].clut_rect.y + (row - k), 16, 1);
    MoveImage(&r, g_CapoSheets[1].clut_rect.x, g_CapoSheets[1].clut_rect.y);
    return 1;
}

/* 801DF0C8, 148 bytes: the same with the next eight rows */
s32 CapoTex_PulseWalker(void)
{
    RECT r;
    s32 k, row;

    k = abs(8 - ((g_CapoTick >> 1) & 0xF));
    row = 7 - ((7 - k) >> 3);
    setRECT(&r, g_CapoSheets[6].clut_rect.x, g_CapoSheets[6].clut_rect.y + 8 + (row - k), 16, 1);
    MoveImage(&r, g_CapoSheets[0].clut_rect.x, g_CapoSheets[0].clut_rect.y + 2);
    return 1;
}

/* ---- the meteor: it passes far away, comes down behind the stage, and passes once more ------------------------- */
/* 801DF15C, 64 bytes */
s32 CapoMeteor_Step(void)
{
    g_CapoMeteorSteps[g_CapoMeteor.state]();
    return 1;
}

/* 801DF19C, 224 bytes */
s32 CapoMeteor_Approach(void)
{
    s32 i;

    for (i = 0; i < (s32)g_FrameStep; i++) {
        g_CapoSway.vy += 80;
        CapoMeteor_Move();
    }
    g_CapoMeteor.time += g_FrameStep;
    if (g_CapoMeteor.time > 96) {
        g_StageObject->scale[3].vx = 0x400;
        g_StageObject->scale[3].vy = 0x400;
        g_StageObject->scale[3].vz = 0x400;
        CapoMeteor_Place(0, 1500, -10200, 0);
        g_CapoMeteor.time = 0;
        g_CapoMeteor.state++;
    }
    return 1;
}

/* 801DF27C, 296 bytes: it grows, then hits the ground and shakes the camera */
s32 CapoMeteor_Fall(void)
{
    s32 i;

    g_CapoMeteor.time += g_FrameStep;
    for (i = 0; i < (s32)g_FrameStep; i++) {
        g_StageObject->scale[3].vx += 0x8F;
        g_StageObject->scale[3].vy += 0x8F;
        g_StageObject->scale[3].vz += 0x8F;
        CapoMeteor_Move();
    }
    if (g_CapoMeteor.time > 40) {
        g_CapoMeteor.pos.vz = -10200;
        g_CapoMeteor.time = 0;
        g_CapoMeteor.vel.vz = 0;
        g_CapoMeteor.vel.vy = 100;
        g_CapoMeteor.state++;
        Sfx_Play(SFX_METEOR, -1, -1, -1);
        g_CameraShake = 64;
    }
    return 1;
}

/* 801DF3A4, 460 bytes: it flies up while the lights flash; the first time it then falls once more, further right */
s32 CapoMeteor_Leave(void)
{
    s32 i;

    for (i = 0; i < (s32)g_FrameStep; i++) {
        CapoMeteor_Move();
        if ((g_CapoMeteor.time & 7) == 0)
            CapoStage_SetLightPreset(((g_CapoMeteor.time & 8) >> 3) + 3, 7);
        g_CapoMeteor.time++;
        if (g_CapoMeteor.pos.vx != 0)
            g_CapoSway.vy -= 80;
        g_StageObject->scale[3].vx -= g_StageObject->scale[3].vx >> 6;
        g_StageObject->scale[3].vy -= g_StageObject->scale[3].vy >> 6;
        g_StageObject->scale[3].vz -= g_StageObject->scale[3].vz >> 6;
    }
    if (g_CapoMeteor.time > 96) {
        if (g_CapoMeteor.pos.vx == 0) {
            g_CapoMeteor.time = 0;
            g_CapoMeteor.state--;
            g_StageObject->scale[3].vx = 0x400;
            g_StageObject->scale[3].vy = 0x400;
            g_StageObject->scale[3].vz = 0x400;
            CapoMeteor_Place(4000, 1500, -10200, 0);
        } else {
            g_CapoMeteor.time = 0;
            g_CapoMeteor.state++;
            g_CapoFlags &= ~CAPO_METEOR;
            g_StageObject->draw[10] = 0;
        }
        CapoStage_SetLightPreset(2, 64);
    }
    return 1;
}

/* 801DF570, 120 bytes */
s32 CapoMeteor_Place(s16 x, s16 y, s16 z, s16 speed)
{
    setVector(&g_CapoMeteor.pos, x, y, z);
    setVector(&g_CapoMeteor.vel, 0, 0, speed);
    g_StageObject->object[3].t[0] = g_CapoMeteor.pos.vx;
    g_StageObject->object[3].t[1] = g_CapoMeteor.pos.vy;
    g_StageObject->object[3].t[2] = g_CapoMeteor.pos.vz;
    g_CapoMeteor.unused14 = 0;
    g_StageObject->draw[10] = 1;
    return 1;
}

/* 801DF5E8, 328 bytes: one step; it tumbles with the executable's picture counter */
s32 CapoMeteor_Move(void)
{
    addVector(&g_CapoMeteor.pos, &g_CapoMeteor.vel);
    *NODE(10)->local = g_IdentityMatrix;
    RotMatrixZ(g_FrameCounter << 4, NODE(10)->local);
    RotMatrixX(g_FrameCounter << 4, NODE(10)->local);
    g_StageObject->object[3].t[0] = g_CapoMeteor.pos.vx;
    g_StageObject->object[3].t[1] = g_CapoMeteor.pos.vy;
    g_StageObject->object[3].t[2] = g_CapoMeteor.pos.vz;
    return 1;
}

/* ---- the flyers: up to eight sprites that follow the rings of the tunnel -------------------------------------- */
/* 801DF730, 276 bytes: returns 0 if all eight are in use */
s32 CapoFlyer_Add(s16 x, s16 y, s16 z, s16 point)
{
    CapoFlyer *f = g_CapoFlyers;
    SVECTOR *goal;
    s32 i;

    for (i = 0; i < 8; i++, f++)
        if (!f->state)
            break;
    if (i == 8)
        return 0;
    f->state = 1;
    setVector(&f->pos, x, y, z);
    f->frame = 0;
    f->tick = 0;
    goal = &g_CapoBuffer->tunnel[0][point];
    f->goal = goal;
    f->vel.vx = (goal[1].vx - goal[0].vx) / 16;
    f->vel.vy = (goal[1].vy - goal[0].vy) / 16;
    f->vel.vz = (goal[1].vz - goal[0].vz) / 16;
    return 1;
}

/* 801DF844, 532 bytes: every 16 pictures towards the same point of the next ring */
s32 CapoFlyers_Move(void)
{
    CapoFlyer *f = g_CapoFlyers;
    s32 i;

    for (i = 0; i < 8; i++, f++) {
        switch (f->state) {
        case 0:
            break;
        case 1:
            f->pos.vx += f->vel.vx + (SIN(f->tick) >> 7);
            f->pos.vy += f->vel.vy;
            f->pos.vz += f->vel.vz;
            if ((f->tick & 0xF) == 0xF) {
                SVECTOR *goal;

                rand();
                goal = f->goal;
                f->vel.vx = (goal[8].vx - goal[0].vx) / 16;
                f->vel.vy = (goal[8].vy - goal[0].vy) / 16;
                f->vel.vz = (goal[8].vz - goal[0].vz) / 16;
                f->goal = goal + 8;
                if (f->goal->vz >= g_CapoBuffer->tunnel[4][0].vz)
                    f->state = 2;
            }
            if (f->pos.vz >= g_CapoBuffer->tunnel[14][0].vz)
                f->state = 0;
            break;
        case 2:
            f->pos.vx += SIN(f->tick << 5) >> 6;
            f->pos.vy += COS(f->tick << 5) >> 6;
            if (f->tick >= 0x200)
                f->state = 1;
            break;
        }
    }
    return 1;
}

/* 801DFA58, 324 bytes: smaller the further they are from the middle of the stage */
s32 CapoFlyers_Draw(void)
{
    CapoFlyer *f;
    s32 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (f = g_CapoFlyers, i = 0; i < 8; i++, f++) {
        if (f->state) {
            s32 frame = f->frame >> 2;

            CapoSprite_Draw(128, 128, 128, &f->pos, g_CapoFlyerFrames[frame] * 80, (frame & 1) << 6, g_CapoSheets[3].clut,
                            80, 64, g_CapoSheets[3].tpage, 0x138 - abs(f->pos.vz >> 6), 0, g_OrderingTable + 0xFF1);
            f->frame = (f->frame + 1) & 0x1F;
            f->tick++;
        }
    }
    return 1;
}

/* ---- the tunnel's picture ------------------------------------------------------------------------------------- */
/* 801E1C18, 192 bytes: moves a part of sheet 3 up by `step` rows and puts the rows that fell out below it */
s32 CapoTex_Scroll(s32 x, s32 y, s32 w, s32 h, s32 step)
{
    RECT a, b;

    setRECT(&a, g_CapoSheets[3].pixel_rect.x + (x >> 2), g_CapoSheets[3].pixel_rect.y + y + step, w >> 2, h - step);
    MoveImage(&a, a.x, a.y - step);
    setRECT(&b, a.x, a.y - step, w >> 2, step);
    MoveImage(&b, b.x, a.y + a.h - step);
    return 1;
}
