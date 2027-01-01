/*
 * comet_firework.c -- the fireworks after the rocket's crash in BAG2 Comet's stage (BUST2.BIN entry 233 item 0). Retail
 * reconstruction.
 *
 *   801DE100  CometFirework_Init       one spark and its shell
 *   801DE29C  CometFirework_Step
 *   801DE550  CometFirework_StepShell  climb, slower and slower; state 1 = burst
 *   801DE5B0  CometFirework_StepTwinkle  spread, go dark, wait, twinkle while falling
 *   801DE948  CometFirework_StepSpread   spread and fade
 *   801DEAAC  CometFirework_Draw
 *
 * Three shells climb. Each bursts into 4 rings of 8 sparks. A spark is stored as a polar point: an angle and a radius
 * around its shell, so its place is shell + radius * (cos, sin). The outer rings start faster and lose speed later.
 */
#include "comet_stage.h"

void CometFirework_StepShell(CometSpark *s);                            /* 801DE550 */
void CometFirework_StepTwinkle(CometSpark *s, CometSpark *shell, s8 row);   /* 801DE5B0 */
void CometFirework_StepSpread(CometSpark *s, CometSpark *shell, s8 row);    /* 801DE948 */
void CometFirework_Draw(CometSpark *s);                                 /* 801DEAAC */

void CometFirework_Init(CometSpark *s, CometSpark *shell, s8 row, s8 k) /* 801DE100 */
{
    s->pos.vx = 0;
    s->pos.vy = 0xBB8;
    s->pos.vz = -0x1964;
    s->radius = 0;
    s->unused12 = 0;
    s->unused14 = 0;
    s->vel.vx = 0xB4 - row * 40;
    s->vel.vy = rand() % 20 + 50;
    s->vel.vz = 0xC8;
    s->size = 0x80;
    if (row & 1) s->turn = k << 9;
    else s->turn = (k << 9) + 0x100;
    s->rgb[0] = 0x7E;
    s->rgb[1] = 0x7E;
    s->rgb[2] = 0x7E;
    s->state = 0;
    s->phase = 0;
    s->timer = 60;
    s->heard = 0;
    shell->pos.vx = rand() % 6000 - 3000;
    shell->pos.vy = 0;
    shell->pos.vz = -0x1964;
    shell->vel.vx = 0;
    shell->vel.vy = row * 45 + 0x140;
    shell->vel.vz = 0;
    shell->rgb[0] = 0x7F;
    shell->rgb[1] = 0x7F;
    shell->rgb[2] = 0x7F;
    shell->size = 0x80;
    shell->state = 0;
    shell->heard = 0;
    s->tick = 0;
}

void CometFirework_Step(void)                                           /* 801DE29C */
{
    s32 i, k, row, next;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 3; i++)
        if (g_CometShells[i].state == 0) CometFirework_StepShell(&g_CometShells[i]);
    if (g_CometShells[0].state == 1) {
        for (row = 0; row < 4; row = next) {
            next = row + 1;
            for (k = 0; k < 8 && g_CometShells[0].state == 1; k++) {
                CometFirework_StepTwinkle(&g_CometSparks0[row][k], &g_CometShells[0], row);
                if (g_CometShells[1].state == 1) {
                    CometFirework_StepTwinkle(&g_CometSparks1[row][k], &g_CometShells[1], row);
                    if (g_CometShells[2].state == 1)
                        CometFirework_StepSpread(&g_CometSparks2[row][k], &g_CometShells[2], row);
                }
            }
        }
        if (g_CometSparks0[3][7].state == 1 && g_CometSparks1[3][7].state == 1 && g_CometSparks2[3][7].state == 1)
            g_CometShells[0].state = 0;
    }
    for (i = 0; i < 3; i++)
        if (g_CometShells[i].state == 1 && g_CometShells[i].heard == 0) {
            Sfx_Play(0x5201, -1, -1, -1);
            g_CometShells[i].heard = 1;
        }
    if (g_CometSparks0[0][0].timer <= 0 && g_CometSparks0[0][0].heard == 0) {
        Sfx_Play(0x5202, -1, -1, -1);
        g_CometSparks0[0][0].heard = 1;
    }
    if (g_CometSparks1[0][0].timer <= 0 && g_CometSparks1[0][0].heard == 0) {
        Sfx_Play(0x5203, -1, -1, -1);
        g_CometSparks1[0][0].heard = 1;
    }
}

void CometFirework_StepShell(CometSpark *s)                             /* 801DE550 */
{
    s->pos.vy += s->vel.vy;
    s->vel.vy -= g_FrameStep * 5;
    if (s->vel.vy <= 0) {
        s->vel.vy = 0;
        s->state = 1;
    }
    CometFirework_Draw(s);
}

void CometFirework_StepTwinkle(CometSpark *s, CometSpark *shell, s8 row)    /* 801DE5B0 */
{
    switch (s->phase) {
    case 0:
        s->pos.vx = ((shell->pos.vx << 12) + COS(s->turn) * s->radius) >> 12;
        s->pos.vy = ((shell->pos.vy << 12) + SIN(s->turn) * s->radius) >> 12;
        s->radius += s->vel.vx;
        s->vel.vx -= 10;
        s->vel.vx += row * 2;
        if (s->vel.vx < 6) s->vel.vx = 5;
        s->tick = (s->tick + 1) & 1;
        if (s->tick == 0) s->size += 15;
        s->rgb[0] -= g_FrameStep * 3;
        if (s->rgb[0] < 0) {
            s->rgb[0] = 0;
            s->rgb[1] -= g_FrameStep * 4;
        }
        if (s->rgb[1] < 0) {
            s->rgb[1] = 0;
            s->rgb[2] -= g_FrameStep * 5;
        }
        if (s->rgb[2] < 6) s->rgb[2] = 0;
        if (s->rgb[0] < 6 && s->rgb[1] < 6 && s->rgb[2] < 6) {
            s->step = 2;
            s->tick = 0;
            s->phase = 1;
        }
        break;
    case 1:
        s->timer -= g_FrameStep;
        if (s->timer <= 0) {
            s->timer = 0;
            s->phase = 2;
        }
        break;
    case 2:
        s->size = 0x96;
        if (s->tick == 0) s->size = 0x10E;
        s->rgb[0] += s->step * g_FrameStep;
        s->rgb[1] += s->step * g_FrameStep;
        s->rgb[2] += s->step * g_FrameStep;
        if (s->rgb[0] >= 0x78) s->step = -(rand() % 5 + 2);
        if (s->rgb[0] <= 0) s->rgb[0] = 0;
        if (s->rgb[1] <= 0) s->rgb[1] = 0;
        if (s->rgb[2] <= 0) s->rgb[2] = 0;
        if (s->rgb[0] <= 0 && s->rgb[1] <= 0 && s->rgb[2] <= 0) s->state = 1;
        s->tick = (s->tick + 1) & 1;
        if (s->tick == 0) {
            s->pos.vy -= s->vel.vy;
            s->vel.vy += g_FrameStep;
        }
        if (s->pos.vy <= 0) s->pos.vy = 0;
        break;
    }
    CometFirework_Draw(s);
}

void CometFirework_StepSpread(CometSpark *s, CometSpark *shell, s8 row) /* 801DE948 */
{
    s->pos.vx = ((shell->pos.vx << 12) + COS(s->turn) * s->radius) >> 12;
    s->pos.vy = ((shell->pos.vy << 12) + SIN(s->turn) * s->radius) >> 12;
    s->radius += s->vel.vx;
    s->vel.vx -= 10;
    s->vel.vx += row * 2;
    if (s->radius >= 3000) s->radius = 3000;
    if (s->vel.vx <= 0) s->vel.vx = 0;
    s->tick = (s->tick + 1) & 3;
    if (s->tick == 0) s->size += 15;
    s->rgb[1] -= g_FrameStep * 3;
    if (s->rgb[1] < 0) {
        s->rgb[1] = 0;
        s->rgb[0] -= g_FrameStep * 4;
        s->rgb[2] -= g_FrameStep * 4;
    }
    if (s->rgb[0] < 6) s->state = 1;
    CometFirework_Draw(s);
}

void CometFirework_Draw(CometSpark *s)                                  /* 801DEAAC */
{
    if (s->state == 0)
        Sprite3D_DrawFT4(s->rgb[0], s->rgb[1], s->rgb[2], &s->pos, g_CometSheets[4].u + 0xD0, g_CometSheets[4].v + 0xF8,
                         g_CometSheets[4].clut + 0x140, g_CometSheets[4].u + 8, g_CometSheets[4].v + 8,
                         g_CometSheets[4].tpage, s->size, 2, g_OrderingTable);
}
