/*
 * overlay.c -- Hiro's overlay (character id 8), BAG2 USA: all 44 routines, in retail's order. 30 of them come from
 * ../shared/: his attack is Hustle Kong's, his blink is Comet's and Shorty's, and his nodes are numbered as Capoeira's.
 *
 * Retail: BUST2.BIN row 95 child 1 (P1, loaded at 801CC510) and row 96 child 0 (P2, 801D3B64); the second costume's files
 * hold the same bytes. Code ovl+0x0004..0x4378. What they do in plain words: README.md beside this file. Which routines
 * give retail's exact bytes: decomp/character_overlays/byte_match.csv.
 */
#include "hiro.h"

/* ---- his prop ---- */

/* On every load, and when a match starts again: the prop back to how he holds it (the ending places it itself), nothing in
 * the air, no smoke. */
void Hiro_PropReset(Actor *a)
{
    Node *prop;

    hiro_hand_prop.on = 0;
    if (g_GameType != 5) {
        prop = PROP_NODES;
        setVector(&prop->bind.place, -800, -4000, 0);
        RotMatrixZYX(prop, prop->local);
        COPY_ROTATION(prop->local, &g_IdentityMatrix);
        RotMatrixY(0x800, prop->local);
    }
    hiro_head_prop.on = 0;
    hiro_head_prop.thrown = 0;
    hiro_smoke.frame = 1;
    hiro_smoke.state = 0;
    hiro_smoke_row = 0xFF;
}

/* The prop's events: 1810 in the hand, 1811 he lets go of it, 1812 its full size again; 1820 and 1821 the thing flies off his
 * head, 1823 it is back; 1830 his look without it. */
void Hiro_PropEvent(Actor *a, s16 code)
{
    Node *n = a->nodes;
    Node *prop;
    TexRecord *tex;
    HeadProp *h;
    SVECTOR *turn;
    union {                            /* one place on the stack for both */
        VECTOR v;
        RECT r;
    } u;

    switch (code) {
    case 1810:
        if (g_GameType == 4)
            return;
        hiro_hand_prop.on = 0;
        Hiro_Event(a, 4);
        n[18].child = PROP_NODES;
        return;
    case 1811:
        prop = PROP_NODES;
        if (g_GameType == 4)
            return;
        COPY_ROTATION(&hiro_hand_prop.m, prop->local);
        hiro_hand_prop.m.t[0] = prop->world.t[0];
        hiro_hand_prop.m.t[1] = prop->world.t[1];
        hiro_hand_prop.m.t[2] = prop->world.t[2];
        prop->bind.scale.vx >>= 4;
        prop->bind.scale.vy >>= 4;
        prop->bind.scale.vz >>= 4;
        n[18].child = 0;
        hiro_hand_prop.on = 1;
        hiro_hand_prop.angle = 0;
        hiro_hand_prop.from_y = hiro_hand_prop.m.t[1];
        return;
    case 1812:
        prop = PROP_NODES;
        hiro_hand_prop.on = 0;
        prop->bind.place.vx = -800;
        prop->bind.place.vy = -4000;
        prop->bind.place.vz = 0;
        prop->bind.scale.vx <<= 4;
        prop->bind.scale.vy <<= 4;
        prop->bind.scale.vz <<= 4;
        return;
    case 1820:
    case 1821:
        if (g_GameType == 4)
            return;
        if (a->costume == 0)
            return;
        h = &hiro_head_prop;
        if (h->thrown != 0)
            return;
        Hiro_Event(a, 1803);
        prop = &PROP_NODES[1];
        Copy32Bytes(&n[25].world, &n[12].world);
        COPY_ROTATION(&h->m, n[25].local);
        ApplyMatrixLV(&n[25].world, &hiro_head_prop_at, &u.v);
        u.v.vx += n[25].world.t[0];
        u.v.vy += n[25].world.t[1];
        u.v.vz += n[25].world.t[2];
        h->m.t[0] = u.v.vx;
        h->m.t[1] = u.v.vy;
        h->m.t[2] = u.v.vz;
        h->on = 1;
        h->thrown = 1;
        h->event = code;
        h->angle = 0;
        turn = &h->turn;
        setVector(turn, 0, 0, 0);
        h->from_y = h->m.t[1];
        prop->bind.scale.vx = 0x400;
        prop->bind.scale.vy = 0x400;
        prop->bind.scale.vz = 0x400;
        return;
    case 1823:
        Hiro_Event(a, 1802);
        hiro_head_prop.on = 0;
        return;
    case 1830:
        if (a->costume == 0)
            return;
        if (hiro_head_prop.thrown == 0)
            return;
        tex = CharTexSlots[a->side][HIRO];
        u.r.x = tex[2].x + 24;
        u.r.y = tex[2].y + 64;
        u.r.w = 64;
        u.r.h = 64;
        MoveImage(&u.r, tex->x + 48, tex->y + 192);
        u.r.x = tex[2].clut_x;
        u.r.y = tex[2].clut_y + 2;
        u.r.w = 16;
        u.r.h = 1;
        MoveImage(&u.r, tex->clut_x, tex->clut_y + 11);
        return;
    }
}

/* One frame of what is in the air. */
void Hiro_PropUpdate(Actor *a)
{
    if (hiro_head_prop.on != 0 && a->costume != 0)
        Hiro_FlightDraw();
    if (hiro_hand_prop.on != 0)
        Hiro_PropDraw(a);
}

/* In 1 of 256 frames the smoke starts. */
void Hiro_SmokeMaybe(Actor *a)
{
    if ((rand() & 0xFF) == 0 && g_PauseFlag == 0)
        Hiro_SmokeStart(a);
}

/* The thing from his hand: it sinks by 768, then to the floor, and moves along z. */
void Hiro_PropDraw(Actor *a)
{
    VECTOR size;
    int s;

    hiro_hand_prop.angle += g_FrameStep * 24;
    if (hiro_hand_prop.angle >= 0x800) {
        hiro_hand_prop.angle = 0x800;
        hiro_hand_prop.on = 0;
    }
    if (hiro_hand_prop.angle <= 0x400)
        hiro_hand_prop.m.t[1] = hiro_hand_prop.from_y + (g_SinTable[hiro_hand_prop.angle & 0xFFF] * 768 >> 12);
    else
        hiro_hand_prop.m.t[1] = g_SinTable[hiro_hand_prop.angle & 0xFFF] * (hiro_hand_prop.from_y + 768) >> 12;
    hiro_hand_prop.m.t[2] += g_FrameStep * 18;
    s = g_StageObject->scale * 1340 >> 8;
    if (a->scale_b.vy != 0x1000)
        s = g_StageObject->scale * 1340 >> 9;
    if (ON_STAGE_11 && a->side != g_Stage11Side)
        s = (g_StageObject->scale * 1340 >> 8) / 4;
    size.vx = size.vy = size.vz = s;
    Object_BuildMatrices(PROP_NODES, &hiro_hand_prop.m, &size.vx);
    ModelNode_DrawIfInFront(PROP_NODES);
}

/* The thing from his head: it falls to the floor and turns. */
void Hiro_FlightDraw(void)
{
    Node *prop = &PROP_NODES[1];
    VECTOR size;

    hiro_head_prop.angle += g_FrameStep * 32;
    if (hiro_head_prop.angle >= 0x400) {
        hiro_head_prop.angle = 0x400;
        hiro_head_prop.on = 0;
    }
    hiro_head_prop.m.t[1] = hiro_head_prop.from_y - (g_SinTable[hiro_head_prop.angle & 0xFFF] * hiro_head_prop.from_y >> 12);
    if (hiro_head_prop.event == 1600)
        hiro_head_prop.m.t[2] += g_FrameStep * 10;
    if (hiro_head_prop.event == 1601)
        hiro_head_prop.m.t[2] -= g_FrameStep * 12;
    setVector(&size, 1200, 1200, 1200);
    hiro_head_prop.turn.vx += g_FrameStep * 96;
    hiro_head_prop.turn.vz += g_FrameStep * 96;
    RotMatrixYXZ(&hiro_head_prop.turn, prop->local);
    Object_BuildMatrices(prop, &hiro_head_prop.m, &size.vx);
    ModelNode_DrawIfInFront(prop);
}

/* ---- the smoke, which is never drawn: nothing calls Hiro_SmokeAnimate and Hiro_SmokeFrame ---- */

void Hiro_SmokeStart(Actor *a)
{
    Node *n = &a->nodes[a->head];

    if (hiro_smoke.state != 0)
        return;
    ApplyMatrixSV(&n->world, &hiro_smoke_from, &hiro_smoke.pos);
    hiro_smoke.pos.vx += n->world.t[0];
    hiro_smoke.pos.vy += n->world.t[1];
    hiro_smoke.pos.vz += n->world.t[2];
    hiro_smoke.state = 1;
    hiro_smoke.frame = 1;
    hiro_smoke.count = 0;
    hiro_smoke.timer = 0;
}

/* One frame of it: 20 pictures, 4 frames each, and that twice. Up to picture 10 it grows upwards from his head, then its lower
 * end rises too and it fades. */
void Hiro_SmokeAnimate(Actor *a)
{
    TexRecord *tex = CharTexSlots[a->side][HIRO];
    DVECTOR at;
    MATRIX m;
    VECTOR scale, size;
    s32 p, flag, depth, w, h;
    int v;
    Node *n;
    POLY_GT4 *poly;

    if (hiro_smoke.timer >= 4 && g_PauseFlag == 0) {
        hiro_smoke.timer = 0;
        hiro_smoke.frame++;
    }
    if (hiro_smoke.frame == 21) {
        hiro_smoke.frame = 1;
        hiro_smoke.timer = 0;
        if (++hiro_smoke.count < 2) {
            n = &a->nodes[a->head];
            ApplyMatrixSV(&n->world, &hiro_smoke_from_2, &hiro_smoke.pos);
            hiro_smoke.pos.vx += n->world.t[0];
            hiro_smoke.pos.vy += n->world.t[1];
            hiro_smoke.pos.vz += n->world.t[2];
        } else {
            hiro_smoke.state = 0;
        }
    }
    hiro_smoke.timer += g_FrameStep;
    if (hiro_smoke.state != 1)
        return;

    CompMatrix(&g_CameraView, &a->draw, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    poly = (POLY_GT4 *)g_PrimNext;
    depth = RotTransPers(&hiro_smoke.pos, &at, &p, &flag);
    if ((u32)(depth - 0x60) >= 0x1000 || flag < 0)
        return;
    g_PrimNext += sizeof(POLY_GT4);
    *(u32 *)&poly->r2 = 0;             /* the lower end is black, so it does not show */
    *(u32 *)&poly->r3 = 0;

    if (a->scale_b.vy == 0x1000) {
        scale.vx = (a->scale_a.vx * a->scale_b.vx >> 12) * a->scale_c.vx >> 12;
        scale.vy = (a->scale_a.vy * a->scale_b.vy >> 12) * a->scale_c.vy >> 12;
    } else {
        scale.vx = a->scale_a.vx * a->scale_c.vx >> 12;
        scale.vy = a->scale_a.vy * a->scale_c.vy >> 12;
    }
    size.vx = scale.vx >> 2;
    size.vy = scale.vy;
    w = (size.vx << 10) / 5 / depth;
    if (hiro_smoke.frame < 11) {
        int tall = hiro_smoke.frame * 10;
        h = (size.vy * tall << 2) / depth;
    } else {
        int tall = (hiro_smoke.frame - 10) * 10;
        h = (size.vy * tall << 2) / depth;
    }
    if (hiro_smoke.frame == 11)
        h = size.vy * 400 / depth;

    SetPolyGT4(poly);
    SetSemiTrans(poly, 1);
    poly->x0 = poly->x2 = at.vx - w;
    poly->x1 = poly->x3 = at.vx + w;
    if (hiro_smoke.frame < 11) {
        poly->y0 = poly->y1 = at.vy - h * 2;
        poly->y2 = poly->y3 = at.vy;
    } else {
        poly->y0 = poly->y1 = at.vy - a->scale_base.vy * 400 / depth * 2;
        poly->y2 = poly->y3 = at.vy - h;
    }
    if (hiro_smoke.frame == 11) {
        poly->y0 = poly->y1 = at.vy - a->scale_base.vy * 400 / depth * 2;
        poly->y2 = poly->y3 = at.vy;
    }
    if (hiro_smoke.frame < 11) {
        setRGB0(poly, 192, 192, 192);
        setRGB1(poly, 192, 192, 192);
    } else {
        poly->b1 = poly->g1 = poly->r1 = poly->b0 = poly->g0 = poly->r0 = -0x40 - (hiro_smoke.frame - 10) * 19;
    }
    if (hiro_smoke.frame < 11) {
        int u = tex[1].u + (hiro_smoke.frame - 1) * 24;
        poly->u0 = poly->u2 = u;
        poly->u1 = poly->u3 = u + 23;
    } else {
        int u = tex[1].u + (hiro_smoke.frame - 11) * 24;
        poly->u0 = poly->u2 = u;
        poly->u1 = poly->u3 = u + 23;
    }
    v = tex[1].v;
    poly->v0 = poly->v1 = v;
    poly->v2 = poly->v3 = v + 127;
    poly->clut = tex[1].clut;
    poly->tpage = tex[1].tpage | 0x20;
    addPrim(g_OrderingTable + depth - 0x80, poly);
}

/* Copies one of the smoke's palettes over the one that shows, unless it is there already. */
void Hiro_SmokeFrame(Actor *a, int which)
{
    TexRecord *tex;
    RECT r;

    if (hiro_smoke_row == which)
        return;
    tex = CharTexSlots[a->side][HIRO];
    if (a->costume == 0) {
        r.x = tex->clut_x;
        r.y = (s16)(tex->clut_y + 10) + which;
        r.w = 16;
        r.h = 1;
        MoveImage(&r, tex->clut_x, tex->clut_y + 2);
        hiro_smoke_row = which;
    } else {
        r.x = tex->clut_x;
        r.y = (s16)(tex->clut_y + 9) + which;
        r.w = 16;
        r.h = 1;
        MoveImage(&r, tex->clut_x, tex->clut_y + 8);
        hiro_smoke_row = which;
    }
}

/* ---- the attack: a card ---- */

#include "../shared/actors.c"
#include "../shared/card.c"

/* ---- Hiro himself ---- */

#include "../shared/node_map.c"

/* copies picture n of the eyes to the place of one eye, unless it is there already; only his first costume has them */
#define EYE(shown, n, at_x, at_y) \
    if (a->costume == 0 && shown != (n)) { \
        tex = CharTexSlots[a->side][HIRO]; \
        r.x = tex[2].x; \
        r.y = tex[2].y + (n) * 32; \
        r.w = 18; \
        r.h = 32; \
        MoveImage(&r, tex->x + (at_x), tex->y + (at_y)); \
        shown = (n); \
    }
#define EYE_A(n) EYE(hiro_eye_a, n, 24, 216)
#define EYE_B(n) EYE(hiro_eye_b, n, 2, 56)

/* The events his clips send: 0 everything as at the start; 1..3 and 1800 hand A's shape, 4..6 and 1801 hand B's; 101..103 and
 * 104..106 the eyes; 301..304 the blink; 901..903 shake the pad of a player in a match; 1802 and 1803 his head with and
 * without the thing on it; from 1810 on the prop. */
void Hiro_Event(Actor *a, unsigned code)
{
    Node *n = a->nodes;
    TexRecord *tex;
    RECT r;

    switch (code) {
    case 1:
        n[14].child = &n[15];
        hiro_shown_a = a->part[11] = 15;
        break;
    case 2:
        n[14].child = &n[19];
        hiro_shown_a = a->part[11] = 19;
        break;
    case 3:
        n[14].child = &n[21];
        hiro_shown_a = a->part[11] = 21;
        break;
    case 4:
        n[17].child = &n[18];
        hiro_shown_b = a->part[13] = 18;
        break;
    case 5:
        n[17].child = &n[20];
        hiro_shown_b = a->part[13] = 20;
        break;
    case 6:
        n[17].child = &n[22];
        hiro_shown_b = a->part[13] = 22;
        break;
    case 101:
        EYE_A(0)
        break;
    case 102:
        EYE_A(1)
        break;
    case 103:
        EYE_A(2)
        break;
    case 104:
        EYE_B(0)
        break;
    case 105:
        EYE_B(1)
        break;
    case 106:
        EYE_B(2)
        break;
    case 301:
        hiro_no_blink = 0;
        break;
    case 302:
        hiro_no_blink = 1;
        break;
    case 303:
        Hiro_Blink(a, 2);
        break;
    case 304:
        Hiro_Blink(a, 3);
        break;
    case 901:
        if (a->no_vibration == 0 && (g_GameType == 1 || g_GameType == 2))
            Dancer_StartVibration(a);
        break;
    case 902:
        if (a->no_vibration == 0 && (g_GameType == 1 || g_GameType == 2))
            GameFlow_Empty76D4(a);
        break;
    case 903:
        if (a->no_vibration == 0 && (g_GameType == 1 || g_GameType == 2))
            GameFlow_Empty76DC(a);
        break;
    case 1800:
        n[14].child = &n[23];
        hiro_shown_a = a->part[11] = 23;
        Hiro_PropEvent(a, 1830);
        break;
    case 1801:
        n[17].child = &n[24];
        hiro_shown_b = a->part[13] = 24;
        break;
    case 1802:
        n[11].child = &n[12];
        a->head = 12;
        break;
    case 1803:
        if (a->costume != 0) {
            n[11].child = &n[25];
            a->head = 25;
        }
        break;
    case 1810:
    case 1811:
    case 1820:
    case 1821:
        Hiro_PropEvent(a, code);
        break;
    case 0:
        hiro_eye_a = 0xFF;
        hiro_eye_b = 0xFF;
        Hiro_Event(a, 1);
        Hiro_Event(a, 4);
        Hiro_Event(a, 101);
        Hiro_Event(a, 104);
        Hiro_Event(a, 301);
        Hiro_Event(a, 1802);
        break;
    }
}

void Hiro_AttackEvent(Actor *a, int value, int frames)
{
    Hiro_AttackStart(a, frames, value);
}

#include "../shared/blink.c"

/* before the pose is worked out */
void Hiro_PrePose(Actor *a)
{
    Hiro_PropUpdate(a);
}

/* and after it: the blink (a new one starts in 1 of 256 frames), the attack and the smoke */
void Hiro_PostPose(Actor *a)
{
    u32 i;

    for (i = 0; i < g_FrameStep; i++) {
        if ((rand() & 0xFF) == 0 && g_PauseFlag == 0 && hiro_no_blink == 0)
            Hiro_Blink(a, 1);
        else
            Hiro_Blink(a, 0);
    }
    Hiro_AttackUpdate(a);
    Hiro_SmokeMaybe(a);
}

/* On every load, and when a match starts again: the other shapes of his hands and his head get the place of the first ones. */
void Hiro_Setup(Actor *a)
{
    Node *n;

    n = a->nodes;
    COPY_POSE(n, 19, 15);
    COPY_POSE(n, 20, 18);
    COPY_POSE(n, 21, 15);
    COPY_POSE(n, 22, 18);
    COPY_POSE(n, 23, 15);
    COPY_POSE(n, 24, 18);
    COPY_POSE(n, 25, 12);
    Hiro_Event(a, 0);
    Hiro_Blink(a, -1);
    Hiro_AttackReset(a);
    Hiro_PropReset(a);
}
