/*
 * comet_gate.c -- the gate behind BAG2 Comet's stage and the visitors that come out of it (BUST2.BIN entry 233 item 0).
 * Retail reconstruction.
 *
 *   801DDCF4  CometGate_Init
 *   801DDD10  CometGate_Step             a dark half-transparent flat, widened from 0 to 1.27 times its size
 *   801DEB5C  CometVisitors_Init
 *   801DED94  CometVisitors_Step         wait, fly out, hop about
 *   801DF084  CometVisitors_Draw
 *   801DF2EC  CometVisitors_DrawShadow   smaller and lighter the higher the visitor is
 *
 * The gate is one quad, 1500 wide and 1200 high, whose x scale is a 20.12 number: 50 more per frame step, up to 0x1440. Once
 * it is open, six visitors start 20 frames apart. Each flies out on a parabola, and then hops from side to side. Scale and
 * place go into a matrix of the object's own, which CompMatrix joins to the camera's.
 */
#include "comet_stage.h"

static const MATRIX kIdentity_unused;

void CometGate_Init(void)                                               /* 801DDCF4 */
{
    g_CometGateScale.vx = 0;
    g_CometGateScale.vy = 0x1000;
    g_CometGateScale.vz = 0x1000;
}

void CometGate_Step(void)                                               /* 801DDD10 */
{
    SVECTOR corner[4];
    MATRIX view;
    MATRIX place = { { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } }, 0, { 0, 0, 0 } };
    s32 depth, flag;
    s32 otz;
    u8 *prim = g_PrimNext;
    POLY_F4 *p;
    DR_TPAGE *mode;
    StageMesh *m;

    corner[0].vx = -0x2EE;
    corner[0].vy = 0;
    corner[0].vz = 0;
    corner[1].vx = 0x2EE;
    corner[1].vy = 0;
    corner[1].vz = 0;
    corner[2].vx = -0x2EE;
    corner[2].vy = -0x4B0;
    corner[2].vz = 0;
    corner[3].vx = 0x2EE;
    corner[3].vy = -0x4B0;
    corner[3].vz = 0;
    p = (POLY_F4 *)prim;
    prim += sizeof(POLY_F4);
    mode = (DR_TPAGE *)prim;
    g_PrimNext = prim + sizeof(DR_TPAGE);
    SetPolyF4(p);
    SetSemiTrans(p, 1);
    p->r0 = 0x1E;
    p->g0 = 0x1E;
    p->b0 = 0x1E;
    view = g_CameraView;
    m = NODE(18)->mesh;
    place.t[0] = m->v[4].vx >> 2;
    place.t[1] = m->v[4].vy >> 2;
    place.t[2] = m->v[4].vz >> 2;
    RotMatrixX(0xF0, &place);
    ScaleMatrix(&place, &g_CometGateScale);
    CompMatrix(&view, &place, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    otz = RotAverage4(&corner[0], &corner[1], &corner[2], &corner[3], (s32 *)&p->x0, (s32 *)&p->x1, (s32 *)&p->x2,
                      (s32 *)&p->x3, &depth, &flag) - 0x60;
    if (otz >= 0 && otz < 0x1000) {
        SetDrawTPage(mode, 1, 1, GetTPage(0, 1, 0, 0));
        addPrim(&g_OrderingTable[otz], p);
        addPrim(&g_OrderingTable[otz], mode);
    }
    switch (g_CometGateState) {
    case 1:
        if (!g_PauseFlag) g_CometGateScale.vx += g_FrameStep * 50;
        if (g_CometGateScale.vx >= 0x1440) {
            g_CometGateScale.vx = 0x1440;
            g_CometGateState = 2;
        }
        break;
    case 3:
        if (!g_PauseFlag) g_CometGateScale.vx -= g_FrameStep * 50;
        if (g_CometGateScale.vx <= 0) g_CometGateScale.vx = 0;
        /* fall through: the visitors go on while the gate closes */
    case 2:
        if (!g_PauseFlag) CometVisitors_Step();
        if (g_CometVisitors[4].landed == 1 && g_CometVisitorsDone == 0) g_CometVisitorsDone = 1;
        break;
    }
}

void CometVisitors_Init(void)                                           /* 801DEB5C */
{
    CometVisitor *v = g_CometVisitors;
    s8 kinds[3] = { 0, 3, 6 };
    StageMesh *m = NODE(18)->mesh;
    s16 i;

    for (i = 0; i < 6; i++) {
        v->pos.vx = m->v[5].vx * 0x400 >> 12;
        v->pos.vy = m->v[5].vy * 0x400 >> 12;
        v->pos.vz = m->v[5].vz * 0x400 >> 12;
        v->vel.vx = rand() % 100 - 50;
        v->vel.vy = -0x73;
        v->vel.vz = rand() % 50 + 75;
        v->kind = kinds[rand() % 3];
        v->palette = v->kind / 3 + 1;
        v->leftward = 0;
        if (v->vel.vx < 0) v->leftward = 1;
        if (v->kind == 6) v->vel.vz = 0x82;
        v->hops = rand() % 64;
        v->frame = 0;
        v->timer = i * 20;
        v->landed = 0;
        v->state = 0;
        v++;
    }
}

void CometVisitors_Step(void)                                           /* 801DED94 */
{
    CometVisitor *v = g_CometVisitors;
    s16 i;

    for (i = 0; i < 6; i++) {
        switch (v->state) {
        case 0:
            v->timer -= g_FrameStep;
            if (v->timer <= 0) v->state = 1;
            break;
        case 1:
            v->pos.vx += v->vel.vx;
            v->pos.vy -= v->vel.vy;
            v->pos.vz += v->vel.vz;
            v->vel.vy += 10;
            if (v->pos.vy <= 0) {
                g_CometVisitorSide = (g_CometVisitorSide + 1) & 1;
                v->vel.vx = rand() % 5 + 10;
                if (g_CometVisitorSide == 0) v->vel.vx = -rand() % 5 - 10;
                v->vel.vy = -30;
                v->vel.vz = 0;
                if (v->kind == 2 || v->kind == 4) {
                    v->vel.vx = 0;
                    v->vel.vy = -20;
                }
                v->timer = rand() % 400;
                v->landed = 1;
                v->state = 2;
            }
            break;
        case 2:
            v->pos.vx -= v->vel.vx;
            v->pos.vy -= v->vel.vy;
            v->vel.vy += g_FrameStep * 3;
            if (v->pos.vy <= 150) {
                v->vel.vy = -30;
                v->hops = (v->hops + 1) & 0x3F;
                if (v->hops == 0) v->vel.vy = -80;
            }
            v->timer -= g_FrameStep;
            if (v->timer <= 0 || v->pos.vx >= 1500 || v->pos.vx <= -1500) {
                if (v->pos.vy <= 160) {
                    v->vel.vx *= -1;
                    v->timer = rand() % 400;
                }
            }
            break;
        }
        CometVisitors_Draw(i);
        v++;
    }
}

void CometVisitors_Draw(s16 i)                                          /* 801DF084 */
{
    CometVisitor *v = &g_CometVisitors[i];

    if (v->vel.vx > 0)
        Sprite3D_DrawFT4Rotated(0x6E, 0x6E, 0x6E, &v->pos, g_CometSheets[4].u + g_CometVisitorRects[v->kind + v->frame].u,
                                g_CometSheets[4].v + g_CometVisitorRects[v->kind + v->frame].v,
                                g_CometSheets[4].clut + v->palette * 0x40,
                                (s16)(g_CometSheets[4].u + g_CometVisitorRects[v->kind + v->frame].w),
                                (s16)(g_CometSheets[4].v + g_CometVisitorRects[v->kind + v->frame].h),
                                g_CometSheets[4].tpage, 0x55, 0x400, 0, g_OrderingTable);
    else
        CometBillboard_TurnedCam(0x6E, 0x6E, 0x6E, &v->pos, g_CometSheets[4].u + g_CometVisitorRects[v->kind + v->frame].u,
                                 g_CometSheets[4].v + g_CometVisitorRects[v->kind + v->frame].v,
                                 g_CometSheets[4].clut + v->palette * 0x40,
                                 g_CometSheets[4].u + g_CometVisitorRects[v->kind + v->frame].w,
                                 g_CometSheets[4].v + g_CometVisitorRects[v->kind + v->frame].h,
                                 g_CometSheets[4].tpage, 0x55, 0xC00, 0, g_OrderingTable);
    CometVisitors_DrawShadow(i);
    if (!g_PauseFlag) {
        v->tick = (v->tick + 1) & 3;
        if (v->tick == 0) {
            v->frame++;
            if (v->frame >= 3) v->frame = 0;
        }
    }
}

void CometVisitors_DrawShadow(s32 i)                                    /* 801DF2EC */
{
    CometVisitor *v = &g_CometVisitors[i];
    MATRIX view;
    MATRIX place = { { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } }, 0, { 0, 0, 0 } };
    SVECTOR corner[4];
    s32 depth, flag;
    s32 otz;
    POLY_FT4 *p = (POLY_FT4 *)g_PrimNext;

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
    g_PrimNext = (u8 *)(p + 1);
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
    p->r0 = (v->pos.vy >> 2) + 0x64;
    p->g0 = (v->pos.vy >> 2) + 0x64;
    p->b0 = (v->pos.vy >> 2) + 0x64;
    view = g_CameraView;
    place.t[0] = v->pos.vx;
    place.t[1] = -50;
    place.t[2] = v->pos.vz + 10;
    v->scale.vx = 0x3000 - v->pos.vy * 16;
    v->scale.vy = 0x1000;
    v->scale.vz = 0x3000 - v->pos.vy * 16;
    ScaleMatrix(&place, &v->scale);
    CompMatrix(&view, &place, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    otz = RotAverage4(&corner[0], &corner[1], &corner[2], &corner[3], (s32 *)&p->x0, (s32 *)&p->x1, (s32 *)&p->x2,
                      (s32 *)&p->x3, &depth, &flag) - 0x60;
    if (otz >= 0 && otz < 0x1000) {
        if (v->kind == 6) addPrim(&g_OrderingTable[otz + 100], p);
        else addPrim(&g_OrderingTable[otz + 50], p);
    }
}
