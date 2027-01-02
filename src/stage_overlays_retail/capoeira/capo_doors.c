/* capo_doors.c -- the six wall segments that fold away, and the two gates the animal walks through.
 *
 * A wall has ten points: 0 and 1 its top edge, 2 to 5 the line below the top, 6 to 9 the floor line. It opens in three
 * steps, which CapoDoorMove counts from 0x80 down to 0: the two side panels shrink to the middle post, the post sinks
 * into the floor, and the top panel folds up. Each wall waits until the post of a neighbour is nearly gone, so the
 * opening runs round the stage from wall 0 in both directions. */
#include "capo_stage.h"

#define SFX_DOOR 0x5A00
#define SHEET    g_CapoSheets[1]

/* a point `k`/128 of the way from a to b */
#define LERP(p, a, b, k) setVector(&(p), (a).vx + (((b).vx - (a).vx) * (k) >> 7), \
    (a).vy + (((b).vy - (a).vy) * (k) >> 7), (a).vz + (((b).vz - (a).vz) * (k) >> 7))

/* the locator points of the model, for the right gate and mirrored for the left one */
#define GATE_R(i) setVector(&p[i], mesh->v[i].vx >> 2, mesh->v[i].vy >> 2, g_CapoGates[0] + (mesh->v[i].vz >> 2))
#define GATE_L(i) setVector(&p[i], -mesh->v[i].vx >> 2, mesh->v[i].vy >> 2, g_CapoGates[1] + (mesh->v[i].vz >> 2))

/* 801DCE50, 2316 bytes: three quads for each gate */
s32 CapoGates_Draw(void)
{
    StageMesh *mesh = NODE(12)->mesh;
    SVECTOR p[8];
    CVECTOR c[2] = { { 128, 128, 128 }, { 128, 128, 128 } };
    SVECTOR normal = { -0x1000, 0, 0 };

    SetLightMatrix(&g_StageObject->light);
    SetColorMatrix(&g_StageObject->colour);
    NormalColorCol(&normal, &c[0], &c[0]);
    GATE_R(0); GATE_R(1); GATE_R(2); GATE_R(3);
    GATE_R(4); GATE_R(5); GATE_R(6); GATE_R(7);
    CapoQuad_FT4(c[0].r, c[0].g, c[0].b, &p[0], &p[1], &p[2], &p[3],
                 128, 104, SHEET.clut + 0x140, 47, 7, SHEET.tpage, 0, 300, g_OrderingTable);
    CapoQuad_FT4(c[0].r, c[0].g, c[0].b, &p[2], &p[3], &p[4], &p[5],
                 128, 111, SHEET.clut + 0x140, 47, 65, SHEET.tpage, 0, 300, g_OrderingTable);
    CapoQuad_FT4(c[0].r, c[0].g, c[0].b, &p[4], &p[5], &p[6], &p[7],
                 128, 176, SHEET.clut + 0x140, 47, 7, SHEET.tpage, 0, 300, g_OrderingTable);

    GATE_L(0); GATE_L(1); GATE_L(2); GATE_L(3);
    GATE_L(4); GATE_L(5); GATE_L(6); GATE_L(7);
    normal.vx *= -1;
    NormalColorCol(&normal, &c[1], &c[1]);
    CapoQuad_FT4(c[1].r, c[1].g, c[1].b, &p[0], &p[1], &p[2], &p[3],
                 128, 104, SHEET.clut + 0x140, 47, 7, SHEET.tpage, 0, 300, g_OrderingTable);
    CapoQuad_FT4(c[1].r, c[1].g, c[1].b, &p[2], &p[3], &p[4], &p[5],
                 128, 111, SHEET.clut + 0x140, 47, 65, SHEET.tpage, 0, 300, g_OrderingTable);
    CapoQuad_FT4(c[1].r, c[1].g, c[1].b, &p[4], &p[5], &p[6], &p[7],
                 128, 176, SHEET.clut + 0x140, 47, 7, SHEET.tpage, 0, 300, g_OrderingTable);
    return 1;
}

/* 801DD9D4, 1184 bytes: wall 0 from the model, the others turned by an eighth each; the third and seventh are missing */
s32 CapoDoors_Init(void)
{
    MATRIX m;
    s32 flag[2];
    StageMesh *mesh = NODE(12)->mesh;
    CapoDoor *d = g_CapoDoors;
    s32 i, j;

    d->normal[0] = g_CapoDoorNormals[0];
    d->normal[1] = g_CapoDoorNormals[1];
    d->normal[2] = g_CapoDoorNormals[2];
    d->normal[3] = g_CapoDoorNormals[3];
    VEC_SET(SVECTOR, &d->pt[0], mesh->v[16].vx >> 2, mesh->v[16].vy >> 2, mesh->v[16].vz >> 2);
    VEC_SET(SVECTOR, &d->pt[1], mesh->v[17].vx >> 2, mesh->v[17].vy >> 2, mesh->v[17].vz >> 2);
    VEC_SET(SVECTOR, &d->pt[6], mesh->v[19].vx >> 2, mesh->v[19].vy >> 2, mesh->v[19].vz >> 2);
    VEC_SET(SVECTOR, &d->pt[9], mesh->v[18].vx >> 2, mesh->v[18].vy >> 2, mesh->v[18].vz >> 2);
    VEC_SET(SVECTOR, &d->pt[2], d->pt[0].vx + (d->pt[6].vx - d->pt[0].vx) * 8 / 100,
            d->pt[0].vy + (d->pt[6].vy - d->pt[0].vy) * 8 / 100, d->pt[0].vz + (d->pt[6].vz - d->pt[0].vz) * 8 / 100);
    VEC_SET(SVECTOR, &d->pt[3], -100, d->pt[2].vy, d->pt[2].vz);
    VEC_SET(SVECTOR, &d->pt[7], -100, d->pt[6].vy, d->pt[6].vz);
    VEC_SET(SVECTOR, &d->pt[5], -d->pt[2].vx, d->pt[2].vy, d->pt[2].vz);
    VEC_SET(SVECTOR, &d->pt[4], -d->pt[3].vx, d->pt[3].vy, d->pt[3].vz);
    VEC_SET(SVECTOR, &d->pt[8], -d->pt[7].vx, d->pt[7].vy, d->pt[7].vz);
    d++;
    for (i = 1; i < 8; i++) {
        if (0xBB >> i & 1) {
            m = g_IdentityMatrix;
            RotMatrixY(-(i * 0x200), &m);
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            for (j = 0; j < 4; j++)
                RotTransSV(&g_CapoDoors[0].normal[j], &d->normal[j], flag);
            for (j = 0; j < 10; j++)
                RotTransSV(&g_CapoDoors[0].pt[j], &d->pt[j], flag);
            d++;
        }
    }
    {
        CapoDoorMove *move = g_CapoDoorMoves;

        for (i = 0; i < 6; i++, move++) {
            move->side = 0;
            move->post = 0;
            move->top = 0;
            move->pad = 0;
        }
    }
    return 1;
}

/* 801DDE74, 296 bytes: `move` is not used; a wall in view is heard */
s32 CapoDoors_Open(CapoDoorMove *move)
{
    u32 view = (u32)((g_CameraAngle.vy + 0x200) & 0xFFF) >> 10;
    s32 i;

    CapoDoor_Open(&g_CapoDoorMoves[0], g_CapoDoorsSeen[view] & 1);
    for (i = 1; i < 6; i++) {
        u8 next = i + 1, last = i - 1;

        if (next > 5)
            next = 0;
        if (g_CapoDoorMoves[last].post < 8 || g_CapoDoorMoves[next].post < 8)
            CapoDoor_Open(&g_CapoDoorMoves[i], (g_CapoDoorsSeen[view] & (1 << i)) >> i);
    }
    if (g_CapoDoorMoves[3].top <= 0) {
        g_CapoFlags ^= CAPO_OPENING;
        g_CapoFlags |= CAPO_OPEN;
    }
    return 0;
}

/* 801DDF9C, 300 bytes */
s32 CapoDoors_Close(CapoDoorMove *move)
{
    u32 view = (u32)((g_CameraAngle.vy + 0x200) & 0xFFF) >> 10;
    s32 i;

    CapoDoor_Close(&g_CapoDoorMoves[0], g_CapoDoorsSeen[view] & 1);
    for (i = 1; i < 6; i++) {
        u8 next = i + 1, last = i - 1;

        if (next > 5)
            next = 0;
        if (g_CapoDoorMoves[last].post >= 0x80 || g_CapoDoorMoves[next].post >= 0x80)
            CapoDoor_Close(&g_CapoDoorMoves[i], (g_CapoDoorsSeen[view] & (1 << i)) >> i);
    }
    if (g_CapoDoorMoves[3].side >= 0x80) {
        g_CapoFlags ^= CAPO_CLOSING;
        g_CapoFlags |= CAPO_CLOSED;
    }
    return 0;
}

/* 801DE0C8, 216 bytes: returns 0 once the wall is gone */
s32 CapoDoor_Open(CapoDoorMove *move, u8 seen)
{
    if (move->side - (s32)g_FrameStep * 8 >= 0) {
        if (move->side == 0x80 && seen)
            Sfx_Play(SFX_DOOR, -1, -1, -1);
        move->side -= g_FrameStep * 8;
        return 1;
    }
    move->side = 0;
    if (move->post - (s32)g_FrameStep * 8 >= 0) {
        move->post -= g_FrameStep * 8;
    } else {
        move->post = 0;
        if (move->top - (s32)g_FrameStep * 8 < 0) {
            move->top = 0;
            return 0;
        }
        move->top -= g_FrameStep * 16;
    }
    return 1;
}

/* 801DE1A0, 228 bytes: returns 0 once the wall is whole */
s32 CapoDoor_Close(CapoDoorMove *move, u8 seen)
{
    if (move->top + (s32)g_FrameStep * 8 <= 0x80) {
        move->top += g_FrameStep * 16;
    } else {
        move->top = 0x80;
        if (move->post + (s32)g_FrameStep * 8 <= 0x80) {
            if (move->post == 0 && seen)
                Sfx_Play(SFX_DOOR, -1, -1, -1);
            move->post += g_FrameStep * 8;
            return 1;
        }
        move->post = 0x80;
        if (move->side + (s32)g_FrameStep * 8 > 0x80) {
            move->side = 0x80;
            return 0;
        }
        move->side += g_FrameStep * 8;
    }
    return 1;
}
/* 801DE284, 1772 bytes: a wall that is opening or closing, each part as far out as it is */
s32 CapoDoor_DrawMoving(s16 i)
{
    CVECTOR c[4] = { { 128, 128, 128 }, { 128, 128, 128 }, { 128, 128, 128 }, { 128, 128, 128 } };
    SVECTOR p[2];
    CapoDoor *d = &g_CapoDoors[i];
    CapoDoorMove *move = &g_CapoDoorMoves[i];
    s32 size;

    SetLightMatrix(&g_StageObject->light);
    SetColorMatrix(&g_StageObject->colour);
    NormalColorCol(&d->normal[0], &c[0], &c[0]);
    NormalColorCol(&d->normal[1], &c[1], &c[1]);
    NormalColorCol(&d->normal[2], &c[2], &c[2]);
    NormalColorCol(&d->normal[3], &c[3], &c[3]);

    /* the post */
    LERP(p[0], d->pt[3], d->pt[7], move->post);
    LERP(p[1], d->pt[4], d->pt[8], move->post);
    size = move->post * 75 >> 7;
    CapoQuad_GT4(&c[0], &c[1], &c[2], &c[3], &d->pt[3], &d->pt[4], &p[0], &p[1],
                 56, 183 - size, SHEET.clut, 15, size, SHEET.tpage, 0, 0, g_OrderingTable);

    /* the side panels */
    LERP(p[0], d->pt[3], d->pt[2], move->side);
    LERP(p[1], d->pt[7], d->pt[6], move->side);
    CapoQuad_GT4(&c[0], &c[1], &c[2], &c[3], &p[0], &d->pt[3], &p[1], &d->pt[7],
                 0, 108, SHEET.clut, move->side * 55 >> 7, 75, SHEET.tpage, 0, 0, g_OrderingTable);
    LERP(p[0], d->pt[4], d->pt[5], move->side);
    LERP(p[1], d->pt[8], d->pt[9], move->side);
    CapoQuad_GT4(&c[0], &c[1], &c[2], &c[3], &p[0], &d->pt[4], &p[1], &d->pt[8],
                 72, 108, SHEET.clut, move->side * 55 >> 7, 75, SHEET.tpage, 0, 0, g_OrderingTable);

    /* the top panel */
    LERP(p[0], d->pt[0], d->pt[2], move->top);
    LERP(p[1], d->pt[1], d->pt[5], move->top);
    CapoQuad_GT4(&c[0], &c[1], &c[2], &c[3], &d->pt[0], &d->pt[1], &p[0], &p[1],
                 0, 96, SHEET.clut, 127, move->top * 11 >> 7, SHEET.tpage, 0, 0, g_OrderingTable);
    return 1;
}

/* a panel of a whole wall between four of its projected points; it is sorted by the depth of point `z` */
#define PANEL(p0, p1, p2, p3, z, u, v, w, h) \
    otz = sz[z] >> 2; \
    if ((u32)(otz - 0x60) < 0x1000) \
        CapoPrim_GT4(c[0].r, c[0].g, c[0].b, c[1].r, c[1].g, c[1].b, c[2].r, c[2].g, c[2].b, c[3].r, c[3].g, c[3].b, \
                     sxy[p0].vx, sxy[p0].vy, sxy[p1].vx, sxy[p1].vy, sxy[p2].vx, sxy[p2].vy, sxy[p3].vx, sxy[p3].vy, \
                     u, v, SHEET.clut, w, h, SHEET.tpage, g_OrderingTable + otz - 0x60);

/* 801DE970, 1304 bytes: a closed wall */
s32 CapoDoor_DrawClosed(s16 i)
{
    CVECTOR c[4] = { { 128, 128, 128 }, { 128, 128, 128 }, { 128, 128, 128 }, { 128, 128, 128 } };
    DVECTOR sxy[10];
    s32 sz[10];
    CapoDoor *d = &g_CapoDoors[i];
    s32 otz;

    PointList_Project(d->pt, (s32 *)sxy, sz, 10);
    SetLightMatrix(&g_StageObject->light);
    SetColorMatrix(&g_StageObject->colour);
    NormalColorCol(&d->normal[0], &c[0], &c[0]);
    NormalColorCol(&d->normal[1], &c[1], &c[1]);
    NormalColorCol(&d->normal[2], &c[2], &c[2]);
    NormalColorCol(&d->normal[3], &c[3], &c[3]);
    PANEL(3, 4, 7, 8, 8, 56, 108, 15, 75)
    PANEL(2, 3, 6, 7, 7, 0, 108, 55, 75)
    PANEL(5, 4, 9, 8, 9, 72, 108, 55, 75)
    PANEL(0, 1, 2, 5, 5, 0, 96, 127, 11)
    return 1;
}
