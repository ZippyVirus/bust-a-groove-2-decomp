/*
 * bio_doors.c -- what moves on hinges in BAG2 Bi-O's stage. Retail reconstruction.
 */
#include "bio_stage.h"

extern VECTOR g_BioDoorScale;               /* 801E2BA4 */

/* 801DC004 */
void BioDoors_Init(void)
{
    StageNode *n;

    n = NODE(45);
    Node_RotMatrix(&n->rot, n->local);
    n = NODE(44);
    Node_RotMatrix(&n->rot, n->local);
    ScaleMatrix(NODE(47)->local, &g_BioDoorScale);
    ScaleMatrix(NODE(45)->local, &g_BioDoorScale);
    ScaleMatrix(NODE(44)->local, &g_BioDoorScale);
    g_BioDoors.angle = 0;
    g_BioDoors.speed = 0;
    g_BioDoors.gain = 30;
    g_StageObject->draw[51] = 0;
}

/* 801DC0E4 */
s32 BioDoors_Open(void)
{
    StageNode *n;

    n = NODE(45);
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixZ(-g_BioDoors.angle, n->local);
    n = NODE(44);
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixZ(g_BioDoors.angle, n->local);
    g_BioDoors.angle += g_BioDoors.speed;
    g_BioDoors.speed += g_BioDoors.gain;
    g_StageObject->draw[51] = 1;
    if (g_BioDoors.angle >= 0x400) {
        g_BioDancerDrop.state = 1;
        return 1;
    }
    return 0;
}

/* 801DC1D0 */
void BioPulse_Init(void)
{
    g_BioPulse.scale.vx = 0x1000;
    g_BioPulse.scale.vy = 0x1000;
    g_BioPulse.scale.vz = 0x1000;
    g_BioPulse.phase = 0;
    g_BioPulse.unused12 = 0x180;
    g_BioPulse.beat = 0;
}

/* 801DC1FC */
void BioPulse_Step(void)
{
    StageNode *n;
    s16 i;

    g_BioPulse.phase += g_FrameStep * 48;
    g_BioPulse.phase &= 0xFFF;
    g_BioPulse.beat = 0;
    if (g_BioPulse.phase > 0x400 && g_BioPulse.phase < 0x600)
        g_BioPulse.beat = 1;
    if (g_BioPulse.beat == 1)
        for (i = 0; i < 2; i++)
            BioDrips_Add(1);
    g_BioPulse.scale.vx = (SIN(g_BioPulse.phase) * 0x400 >> 12) + 0x1000;
    g_BioPulse.scale.vy = -(SIN(g_BioPulse.phase) * 0x400 >> 12) + 0x1000;
    g_BioPulse.scale.vz = (SIN(g_BioPulse.phase) * 0x400 >> 12) + 0x1000;
    n = NODE(6);
    Node_RotMatrix(&n->rot, n->local);
    ScaleMatrix(n->local, &g_BioPulse.scale);
    BioDrips_Step();
}

/* 801DC320 */
void BioLid_Init(void)
{
    StageNode *n;

    n = NODE(2);
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixY(0x200, n->local);
    n = NODE(3);
    Node_RotMatrix(&n->rot, n->local);
    g_BioLid.angle = 0;
    g_BioLid.state = 0;
}

/* 801DC3A4 */
void BioLid_Step(void)
{
    StageNode *n;
    SVECTOR pos;
    s16 i;

    switch (g_BioLid.state) {
    case 0:
        g_BioLid.angle += 40;
        if (g_BioLid.angle >= 0xA0)
            g_BioLid.state = 1;
        break;
    case 1:
        n = NODE(2);
        g_BioLid.beam[0].corner[1].vx = g_BioLid.beam[0].corner[0].vx = 0;
        g_BioLid.beam[0].corner[1].vy = g_BioLid.beam[0].corner[0].vy = 0;
        g_BioLid.beam[0].corner[1].vz = g_BioLid.beam[0].corner[0].vz = 0;
        SET_VECTOR(g_BioLid.beam[0].corner[2], -200, 1300, 0);
        SET_VECTOR(g_BioLid.beam[0].corner[3], 200, 1300, 0);
        g_BioLid.beam[1].corner[0] = g_BioLid.beam[0].corner[0];
        g_BioLid.beam[2].corner[0] = g_BioLid.beam[1].corner[0];
        g_BioLid.beam[1].corner[1] = g_BioLid.beam[0].corner[1];
        g_BioLid.beam[2].corner[1] = g_BioLid.beam[1].corner[1];
        g_BioLid.beam[1].corner[2] = g_BioLid.beam[0].corner[2];
        g_BioLid.beam[2].corner[2] = g_BioLid.beam[1].corner[2];
        g_BioLid.beam[1].corner[3] = g_BioLid.beam[0].corner[3];
        g_BioLid.beam[2].corner[3] = g_BioLid.beam[1].corner[3];
        SET_VECTOR(g_BioLid.beam[0].rot, 0, 0, -0x300);
        SET_VECTOR(g_BioLid.beam[1].rot, 0x200, 0, 0x300);
        SET_VECTOR(g_BioLid.beam[2].rot, 0x200, 0, 0);
        for (i = 0; i < 3; i++) {
            g_BioLid.beam[i].pos.vx = n->world.t[0];
            g_BioLid.beam[i].pos.vy = n->world.t[1];
            g_BioLid.beam[i].pos.vz = n->world.t[2];
            g_BioLid.beam[i].colour[0].r = g_BioLid.beam[i].colour[1].r = 200;
            g_BioLid.beam[i].colour[0].g = g_BioLid.beam[i].colour[1].g = 200;
            g_BioLid.beam[i].colour[0].b = g_BioLid.beam[i].colour[1].b = 200;
            BioBeam_Draw(&g_BioLid.beam[i], g_OrderingTable - 30);
        }
        pos.vx = n->world.t[0];
        pos.vy = n->world.t[1];
        pos.vz = n->world.t[2];
        Sprite3D_DrawFT4Base(120, 120, 120, &pos, g_BioSheets[2].u + g_BioRects[8].u, g_BioSheets[2].v + g_BioRects[8].v,
            g_BioSheets[2].clut + 0x40, g_BioRects[8].w, g_BioRects[8].h, g_BioSheets[2].tpage, 100, 0, g_OrderingTable - 40);
        pos.vx = n->world.t[0];
        pos.vy = n->world.t[1];
        pos.vz = n->world.t[2] - 6;
        BioSprite_DrawCam(120, 120, 120, &pos, g_BioSheets[2].u + g_BioRects[8].u, g_BioSheets[2].v + g_BioRects[8].v,
            g_BioSheets[2].clut + 0x40, g_BioRects[8].w, g_BioRects[8].h, g_BioSheets[2].tpage, 60, 0, g_OrderingTable - 43);
        break;
    case 2:
        break;
    }
    n = NODE(3);
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixX(SIN(g_BioLid.angle) * -0x600 >> 12, n->local);
}
