/*
 * overlay.c -- Strike's overlay (character id 1), BAG2 USA: all 28 routines, in retail's order.
 *
 * Retail: BUST2.BIN row 107 child 1 (P1, loaded at 801CC510) and row 108 child 0 (P2, 801D3B64); the second costume's
 * files (rows 179, 180) hold the same bytes. Code ovl+0x0010..0x30CC. What he does in plain words: README.md beside this
 * file. Which routines give retail's exact bytes: decomp/character_overlays/byte_match.csv.
 */
#include "strike.h"

/* ---- the attack ---- */

void Strike_GetActors(Actor *a, Actor **out)
{
    out[0] = g_DancerObjects[a->side][0];
    out[1] = g_DancerObjects[a->side][1];
    out[2] = g_DancerObjects[a->side ^ 1][0];
    out[3] = g_DancerObjects[a->side ^ 1][1];
}

/* A countered attack comes back: attacker and target change places. */
void Strike_SwapActors(Actor **actors)
{
    Actor *t;

    t = actors[0];
    actors[0] = actors[2];
    actors[2] = t;
    t = actors[1];
    actors[1] = actors[3];
    actors[3] = t;
}

void Strike_AttackReset(Actor *a)
{
    strike_state[0] = strike_state[1] = 0;
    strike_elapsed[0] = strike_elapsed[1] = 0;
    Strike_ShardsInit(strike_centre, 0);
    Strike_ShardsInit(strike_centre, 1);
    Strike_GetActors(a, strike_actor);
}

/* Starts an attack of `frames` frames. Slot 1 takes it while slot 0 is idle; slot 0 is never started first, so in
 * retail every attack runs in slot 1. */
void Strike_AttackStart(Actor *a, int frames, int value)
{
    memset(strike_spark, 0, sizeof strike_spark);
    Strike_GetActors(a, strike_actor);
    if (g_StageObject->kind == 11)
        Stage11_Event3C1C(1);
    if (strike_state[0] == 0) {
        strike_state[1] = 1;
        strike_elapsed[1] = 0;
        strike_duration[1] = frames;
        Strike_ShardsInit(strike_centre, 1);
    } else {
        strike_state[0] = 1;
        strike_elapsed[0] = 0;
        strike_duration[0] = frames;
        Strike_ShardsInit(strike_centre, 0);
        strike_stage_event = 0;
    }
}

/* Every frame: both slots, stage 11's answer to a hit while it is still due, the sparks. */
void Strike_AttackUpdate(Actor *a)
{
    int i;

    for (i = 0; i < 2; i++)
        strike_state_fn[strike_state[i]](a, i);
    if (strike_stage_event == 1 && g_StageObject->kind == 11)
        strike_stage_event ^= Stage11_Event3C78(1, 0, 0, 0);
    Strike_SparksDraw();
}

int Strike_AttackIdle(Actor *a, int slot)
{
    return 1;
}

/* a random distance up to +-0x1FF, larger or smaller with the target's scale (0x55 is the usual one) */
#define SPARK_SPREAD() (((rand() & 0x3FF) - 0x1FF) * strike_actor[2]->scale_a.vx / 0x55)

/* Four new sparks round the target, and on every second frame a crackle, in the side's two sound slots by turns. */
#define FOUR_SPARKS() \
    for (k = 0; k < 4; k++) { \
        at.vx = strike_actor[2]->pos.vx + SPARK_SPREAD(); \
        at.vy = strike_actor[2]->pos.vy + SPARK_SPREAD(); \
        at.vz = strike_actor[2]->pos.vz + SPARK_SPREAD(); \
        Strike_SparkSpawn(&at); \
    } \
    if ((g_FrameCount & 1) == 0) \
        Sfx_PlayInSlot(strike_sfx_slot[(g_FrameCount >> 1) & 1], 0x1103, -1, -1, -1)

/* State 1: the air cracks open at his hand, until the attack's frames are over. */
int Strike_AttackCrack(Actor *a, int slot)
{
    SVECTOR at;
    int k, over;

    Strike_CrackDraw(a, strike_elapsed[slot]);
    FOUR_SPARKS();
    strike_elapsed[slot] += g_FrameStep;
    strike_state[slot] += (over = (u32)(strike_duration[slot] - strike_elapsed[slot]) >> 31);  /* the sign */
    if (over)
        strike_unused[slot] = 0;
    return 1;
}

/* State 2: was the target hit? Then the screen breaks (state 3). If the target countered, attacker and target change
 * places and the sparks fly for half a bar (state 6), and this state asks again. Otherwise the attack is over. When two
 * Strikes hit each other, only the one on side 0 breaks the screen. */
int Strike_AttackJudge(Actor *a, int slot)
{
    if (g_MatchSide[strike_actor[2]->side].hit) {
        if (g_StageObject->kind == 11 && strike_actor[2]->side != g_Stage11Side)
            strike_stage_event = 1;
        strike_elapsed[slot] = 0;
        strike_state[slot] = 3;
        if (strike_actor[0]->id == STRIKE && strike_actor[2]->id == STRIKE
            && g_MatchSide[strike_actor[0]->side].hit && strike_actor[0]->side == 1) {
            strike_state[slot] = 5;
        } else {
            Sfx_PlayInSlot(strike_sfx_slot[0], 0x110C, -1, -1, -1);
        }
    } else if (g_MatchSide[a->side].attack_state == 2) {
        strike_state[slot] = 6;
        strike_elapsed[slot] = 0;
        strike_duration[slot] = g_MatchSide[a->side].bar_timer >> 1;
        Strike_SwapActors(strike_actor);
        return 2;
    } else {
        strike_elapsed[slot] = 0;
        strike_state[slot] = 5;
        return 0;
    }
    return 1;
}

/* State 3: a burst at the screen's centre for 12 frames, and the shards fly apart. */
int Strike_AttackShatter(Actor *a, int slot)
{
    int i;

    if (strike_elapsed[slot] < 12)
        PolyFT4_DrawScaledCentered_Exe(0x80, 0x80, 0x80, 256, 120, 0xC0, 0x20,
                                       strike_tex[1].clut + (strike_elapsed[slot] / 3 * 0x40 + 0x140), 16, 16,
                                       strike_tex[1].tpage, 0x100, 2, g_OrderingTable);
    Strike_ShardsDraw(slot);
    for (i = 0; i < RINGS - 1; i++)
        Strike_ShardsScatter(i, slot);
    strike_elapsed[slot] += g_FrameStep;
    if (strike_elapsed[slot] > strike_duration[slot]) {
        strike_state[slot]++;
        Sfx_PlayInSlot(strike_sfx_slot[1], 0x110D, -1, -1, -1);
    }
    return 1;
}

/* State 4: 64 more updates. The time here counts updates, not frames. */
int Strike_AttackWait(Actor *a, int slot)
{
    strike_elapsed[slot]++;
    if (strike_elapsed[slot] > 64) {
        strike_state[slot]++;
        Sfx_PlayInSlot(strike_sfx_slot[0], 0x110E, -1, -1, -1);
    }
    return 1;
}

int Strike_AttackEnd(Actor *a, int slot)
{
    strike_state[slot] = 0;
    return 1;
}

/* State 6, after a counter: sparks round the new target for twice the time, a white flash, and back to state 2. */
int Strike_AttackCounter(Actor *a, int slot)
{
    SVECTOR at;
    int k;

    FOUR_SPARKS();
    strike_elapsed[slot] += g_FrameStep;
    if (strike_duration[slot] * 2 - strike_elapsed[slot] < 0) {
        RECT screen = {0, 0, 512, 240};
        CVECTOR white = {0xFF, 0xFF, 0xFF, 0xFF};

        Tile_AddRect(&screen, &white, g_OrderingTable);
        strike_unused[slot] = 0;
        strike_state[slot] = 2;
    }
    return 1;
}

/* ---- what the attack draws ---- */

/* The crack: an upright quad that turns about y, hung on the node of his hand, seen through the stage's camera. The time
 * picks its length, its turn and one of three palettes. */
int Strike_CrackDraw(Actor *a, int time)
{
    SVECTOR v[4];
    DVECTOR xy[4];
    MATRIX view, m;
    s32 depth_cue, flag;
    SVECTOR *p = v;
    int depth, k;
    POLY_FT4 *poly;

    memset(p, 0, sizeof v[0]);
    v[0].vx = 0x400;
    v[0].vy = -0x4000;
    v[0].vz = 0x400;
    memset(&v[1], 0, sizeof v[1]);
    v[1].vx = 0x400;
    v[1].vy = -(time % 3 * 0x2000) - 0x5000;
    v[1].vz = 0x400;
    memset(&v[2], 0, sizeof v[2]);
    v[2].vx = -0x400;
    v[2].vy = -0x4000;
    v[2].vz = -0x400;
    memset(&v[3], 0, sizeof v[3]);
    v[3].vx = -0x400;
    v[3].vy = -(time % 3 * 0x2000) - 0x5000;
    v[3].vz = -0x400;
    m = g_IdentityMatrix;
    RotMatrixY((time << 8) & 0xF00, &m);
    m.t[2] = -0x400;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransSV(&v[0], &v[0], &depth_cue);
    RotTransSV(&v[1], &v[1], &depth_cue);
    RotTransSV(&v[2], &v[2], &depth_cue);
    RotTransSV(&v[3], &v[3], &depth_cue);
    SetRotMatrix(&a->nodes[strike_held_b2].world);
    SetTransMatrix(&a->nodes[strike_held_b2].world);
    for (k = 0; k < 4; k++)
        RotTransSV(&p[k], &p[k], &depth_cue);
    Effect_DancerPoint(&v[0], &v[0], strike_actor[0]->side);
    Effect_DancerPoint(&v[1], &v[1], strike_actor[0]->side);
    Effect_DancerPoint(&v[2], &v[2], strike_actor[0]->side);
    Effect_DancerPoint(&v[3], &v[3], strike_actor[0]->side);
    CompMatrix(&g_CameraView, &g_StageObject->matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    depth = RotTransPers4(&v[0], &v[1], &v[2], &v[3], &xy[0], &xy[1], &xy[2], &xy[3], &depth_cue, &flag);
    if (depth >= 0x60 && depth < 0x1060) {
        poly = (*(POLY_FT4 **)&g_PrimNext)++;
        SetPolyFT4(poly);
        SetSemiTrans(poly, 1);
        setRGB0(poly, 0x80, 0x80, 0x80);
        setUV4(poly, 0x80, 0x20, 0xC0, 0x20, 0x80, 0x38, 0xC0, 0x38);
        poly->clut = strike_tex[1].clut + (time % 3 * 0x40 + 0x80);
        poly->tpage = strike_tex[1].tpage | 0x20;
        setXY4(poly, xy[0].vx, xy[0].vy, xy[1].vx, xy[1].vy, xy[2].vx, xy[2].vy, xy[3].vx, xy[3].vy);
        addPrim(g_OrderingTable + depth - 0x60, poly);
    }
    return 1;
}

/* Every live spark: 16 x 16 pixels, three pictures, one a frame, then it is gone. */
int Strike_SparksDraw(void)
{
    MATRIX view;
    Spark *s;
    int i;

    CompMatrix(&g_CameraView, &g_StageObject->matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    for (i = 0, s = strike_spark; i < SPARKS; i++, s++) {
        if (s->on) {
            Sprite3D_DrawFT4(0x80, 0x80, 0x80, &s->pos, s->frame * 16 - 0x40, 0x20,
                             strike_tex[1].clut + (s->frame * 0x40 + 0x140), 16, 16, strike_tex[1].tpage, 0x80, 2,
                             g_OrderingTable);
            s->frame++;
            s->on = (s->frame - 3) >> 15 & 1;
        }
    }
    return 1;
}

/* Puts a spark at `at` (moved as the target's side is, when the camera moves the dancers). -1: all 128 are in use. */
int Strike_SparkSpawn(SVECTOR *at)
{
    Spark *s = strike_spark;
    int i;

    for (i = 0; i < SPARKS; i++, s++)
        if (s->on == 0)
            break;
    if (i == SPARKS)
        return -1;
    s->on = 1;
    s->frame = 0;
    s->pos = *at;
    Effect_DancerPoint(&s->pos, &s->pos, strike_actor[2]->side);
    return i;
}

/* keeps a screen coordinate on the screen */
#define CLAMP(c, high) \
    if ((c) < 0) \
        (c) = 0; \
    if ((c) > (high)) \
        (c) = (high)

/* Breaks the screen into 7 x 8 shards: eight rings of eight points round `centre`, each ring further out and rougher, then
 * a quad between every two rings and two neighbouring points.
 *
 * The last shard of a ring takes two of its corners one ring too far out (p[1] and p[9] are right for the others only), so
 * the very last one reads behind the points: there lies `flag`, with what RotTransSV left in it. Nobody sees it, because
 * Strike_ShardsDraw leaves that shard out. */
int Strike_ShardsInit(u16 *centre, int slot)
{
    MATRIX m = g_IdentityMatrix;
    SVECTOR v;
    DVECTOR point[RINGS * RING_SHARDS];
    s32 flag;
    int ring, k;
    int radius = 0;
    DVECTOR *p = point;
    Shard *s;

    for (ring = 0; ring < RINGS; ring++) {
        v.vx = 0;
        radius += ring * 12;
        p->vx = 0;
        p->vy = v.vy = -(radius + 12);
        p->vx += centre[0] + (rand() % (ring * 12 + 1) - ring * 6);
        CLAMP(p->vx, 511);
        p->vy += centre[1] + (rand() % (ring * 12 + 1) - ring * 6);
        CLAMP(p->vy, 239);
        p++;
        v.vz = 0;
        for (k = 0; k < RING_SHARDS - 1; k++) {
            m = g_IdentityMatrix;
            RotMatrixZ(rand() % 256 + 0x180, &m);
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            RotTransSV(&v, &v, &flag);
            p->vx = centre[0] + v.vx * 2 + (rand() % (ring * 12 + 1) - ring * 6);
            CLAMP(p->vx, 511);
            p->vy = v.vy + centre[1] + (rand() % (ring * 12 + 1) - ring * 6);
            CLAMP(p->vy, 239);
            p++;
        }
    }
    p = point;
    s = strike_shard[slot][0];
    for (ring = 0; ring < RINGS - 1; ring++) {
        for (k = 0; k < RING_SHARDS - 1; k++) {
            s->x = (p[0].vx + p[8].vx + p[1].vx + p[9].vx) >> 2;
            s->y = (p[0].vy + p[8].vy + p[1].vy + p[9].vy) >> 2;
            s->dx[0] = p[0].vx - s->x;
            s->dx[1] = p[8].vx - s->x;
            s->dx[2] = p[1].vx - s->x;
            s->dx[3] = p[9].vx - s->x;
            s->dy[0] = p[0].vy - s->y;
            s->dy[1] = p[8].vy - s->y;
            s->dy[2] = p[1].vy - s->y;
            s->dy[3] = p[9].vy - s->y;
            p++;
            s++;
        }
        s->x = (p[0].vx + p[8].vx + p[-7].vx + p[1].vx) >> 2;
        s->y = (p[0].vy + p[8].vy + p[-7].vy + p[1].vy) >> 2;
        s->dx[0] = p[0].vx - s->x;
        s->dx[1] = p[8].vx - s->x;
        s->dx[2] = p[1].vx - s->x;
        s->dx[3] = p[9].vx - s->x;
        s->dy[0] = p[0].vy - s->y;
        s->dy[1] = p[8].vy - s->y;
        s->dy[2] = p[1].vy - s->y;
        s->dy[3] = p[9].vy - s->y;
        p++;
        s++;
    }
    return 1;
}

/* The shards that are still on the screen, as half-transparent quads, darker towards the outside; none while the stage's
 * own event has the picture to itself. The loop stops one shard short of the 56. */
int Strike_ShardsDraw(int slot)
{
    Shard *s;
    int i;
    POLY_G4 *poly;
    DR_TPAGE *mode;

    if (g_CamFlagE524 == 0 || g_StageEventShotType) {
        for (s = strike_shard[slot][0], i = 0; i < 55; i++, s++) {
            if ((u16)s->x < 512 && (u16)s->y < 240) {
                poly = (*(POLY_G4 **)&g_PrimNext)++;
                SetPolyG4(poly);
                SetSemiTrans(poly, 1);
                setRGB0(poly, 0x80, 0x80, 0x80);
                setRGB1(poly, 0x40 - i / 8 * 8, 0x40 - i / 8 * 8, 0x40 - i / 8 * 8);
                setRGB2(poly, 0x30, 0x30, 0x30);
                setRGB3(poly, 0x30, 0x30, 0x30);
                setXY4(poly, s->dx[0] + s->x, s->dy[0] + s->y, s->dx[1] + s->x, s->dy[1] + s->y, s->dx[2] + s->x,
                       s->dy[2] + s->y, s->dx[3] + s->x, s->dy[3] + s->y);
                addPrim(g_OrderingTable, poly);
            }
        }
        mode = (*(DR_TPAGE **)&g_PrimNext)++;
        SetDrawTPage(mode, 1, 1, GetTPage(0, 1, 0, 0));
        addPrim(g_OrderingTable, mode);
    }
    return 1;
}

/* Moves one ring of shards away from the screen's centre, faster the further out they are. */
int Strike_ShardsScatter(s16 ring, int slot)
{
    Shard *s = strike_shard[slot][0];
    int i;

    s += ring * RING_SHARDS;
    for (i = 0; i < RING_SHARDS; i++, s++) {
        if (s->x - 256 < 320 && s->y - 120 < 144) {
            s->x += (s->x - 256) >> 2;
            s->y += (s->y - 120) >> 3;
        }
    }
    return 1;
}

/* ---- the model ---- */

/* Which clip channel moves each node, and which node is each part of the body. */
void Strike_NodeMap(Actor *a)
{
    u8 *channel = a->channel, *part = a->part;

    if (a->costume == 0) {
        channel[0] = 0;
        channel[1] = 1;
        channel[2] = 2;
        channel[3] = 3;
        channel[4] = 4;
        channel[5] = 5;
        channel[6] = 6;
        channel[7] = 7;
        channel[8] = 8;
        channel[9] = 9;
        channel[10] = 10;
        channel[11] = 11;
        channel[12] = 12;
        channel[14] = 13;
        channel[15] = 14;
        channel[16] = 15;
        channel[18] = 16;
        channel[19] = 17;
        channel[20] = 18;
        part[0] = 0;
        part[1] = 1;
        part[2] = 2;
        part[3] = 3;
        part[4] = 4;
        part[5] = 6;
        part[6] = 8;
        part[7] = 18;
        part[8] = 14;
        part[9] = 11;
        part[10] = 13;
        part[11] = 15;
        part[12] = 16;
        part[13] = 19;
        part[14] = 20;
        a->head = 12;
        a->chest = 8;
        a->hand_a = 7;
        a->hand_b = 5;
    } else {
        channel[0] = 0;
        channel[1] = 1;
        channel[2] = 2;
        channel[3] = 3;
        channel[4] = 4;
        channel[5] = 5;
        channel[6] = 6;
        channel[7] = 7;
        channel[8] = 8;
        channel[9] = 9;
        channel[10] = 10;
        channel[11] = 11;
        channel[12] = 12;
        channel[13] = 13;
        channel[14] = 14;
        channel[15] = 15;
        channel[17] = 16;
        channel[18] = 17;
        channel[19] = 18;
        part[0] = 0;
        part[1] = 1;
        part[2] = 2;
        part[3] = 3;
        part[4] = 4;
        part[5] = 6;
        part[6] = 8;
        part[7] = 17;
        part[8] = 13;
        part[9] = 11;
        part[10] = 14;
        part[11] = 15;
        part[12] = 18;
        part[13] = 19;
        a->head = 12;
        a->chest = 8;
        a->hand_a = 7;
        a->hand_b = 5;
    }
}

/* Turns an arm about its own x axis, on top of the pose of this frame. */
void Strike_ArmSpinA(Actor *a, int angle)
{
    Node *n = &a->nodes[strike_arm_a];

    RotMatrixZYX(n, n->local);
    RotMatrixX(-angle, n->local);
}

void Strike_ArmSpinB(Actor *a, int angle)
{
    Node *n = &a->nodes[strike_arm_b];

    RotMatrixZYX(n, n->local);
    RotMatrixX(angle, n->local);
}

/* Copies one of two palettes (16 colours) to the row the model uses, unless it is there already. */
void Strike_PaletteRowA(Actor *a, int version)
{
    TexRecord *t;
    RECT r;

    if (strike_row_a == version)
        return;
    t = CharTexSlots[a->side][STRIKE];
    r.x = t->clut_x;
    r.y = t->clut_y + strike_row_a_from[version];
    r.w = 16;
    r.h = 1;
    MoveImage(&r, t->clut_x, t->clut_y + 8);
    strike_row_a = version;
}

void Strike_PaletteRowB(Actor *a, int version)
{
    TexRecord *t;
    RECT r;

    if (strike_row_b == version)
        return;
    t = CharTexSlots[a->side][STRIKE];
    r.x = t->clut_x;
    r.y = t->clut_y + strike_row_b_from[version];
    r.w = 16;
    r.h = 1;
    MoveImage(&r, t->clut_x, t->clut_y + 9);
    strike_row_b = version;
}

/* the node `hand` draws the shape of node `shape`, and so does the body part of that hand */
#define SHOW(shown, hand, shape, which) \
    nodes[hand].child = &nodes[shape]; \
    a->part[which - strike_part_first] = shape; \
    shown = shape

/* copies picture n of the face (20 x 36 pixels) to where the model looks for it, unless it is there already */
#define FACE(n) \
    if (strike_face != (n)) { \
        t = CharTexSlots[a->side][STRIKE]; \
        r.x = t[0].x + 28; \
        r.y = t[0].y + 168 + (n) * 36; \
        r.w = 10; \
        r.h = 36; \
        MoveImage(&r, t[0].x, t[1].y + 12); \
        strike_face = (n); \
    }

#define VIBRATE(f) \
    if (a->no_vibration == 0 && (g_GameType == 1 || g_GameType == 2)) \
        f(a)

/* The events a clip (or Strike_Setup and Strike_PostPose) sends. */
void Strike_Event(Actor *a, unsigned code)
{
    Node *nodes = a->nodes;
    TexRecord *t;
    RECT r;

    switch (code) {
    case 1:                            /* hand A's three shapes */
        SHOW(strike_shown_a, strike_hand_a, strike_hand_a1, strike_part_a);
        break;
    case 2:
        SHOW(strike_shown_a, strike_hand_a, strike_hand_a2, strike_part_a);
        break;
    case 3:
        SHOW(strike_shown_a, strike_hand_a, strike_hand_a3, strike_part_a);
        break;
    case 4:                            /* hand B's */
        SHOW(strike_shown_b, strike_hand_b, strike_hand_b1, strike_part_b);
        break;
    case 5:
        SHOW(strike_shown_b, strike_hand_b, strike_hand_b2, strike_part_b);
        break;
    case 6:
        SHOW(strike_shown_b, strike_hand_b, strike_hand_b3, strike_part_b);
        break;
    case 201:                          /* the face */
        FACE(0)
        break;
    case 202:
        FACE(1)
        break;
    case 901:
        VIBRATE(Dancer_StartVibration);
        break;
    case 902:
        VIBRATE(GameFlow_Empty76D4);
        break;
    case 903:
        VIBRATE(GameFlow_Empty76DC);
        break;
    case 1100:                         /* hand A holds something, or nothing */
        nodes[strike_hand_a1].child = &nodes[strike_held_a];
        nodes[strike_hand_a2].child = &nodes[strike_held_a];
        nodes[strike_hand_a3].child = &nodes[strike_held_a];
        break;
    case 1101:
        nodes[strike_hand_a1].child = 0;
        nodes[strike_hand_a2].child = 0;
        nodes[strike_hand_a3].child = 0;
        break;
    case 1102:                         /* hand B */
        nodes[strike_hand_b1].child = &nodes[strike_held_b1];
        nodes[strike_hand_b2].child = &nodes[strike_held_b1];
        nodes[strike_hand_b3].child = &nodes[strike_held_b1];
        break;
    case 1103:
        nodes[strike_hand_b1].child = 0;
        nodes[strike_hand_b2].child = 0;
        nodes[strike_hand_b3].child = 0;
        break;
    case 1104:
        nodes[strike_hand_b1].child = &nodes[strike_held_b2];
        nodes[strike_hand_b2].child = &nodes[strike_held_b2];
        nodes[strike_hand_b3].child = &nodes[strike_held_b2];
        break;
    case 1110:                         /* the palettes */
        Strike_PaletteRowA(a, 1);
        break;
    case 1111:
        Strike_PaletteRowA(a, 0);
        break;
    case 1112:
        Strike_PaletteRowB(a, 1);
        break;
    case 1113:
        Strike_PaletteRowB(a, 0);
        break;
    case 1114:                         /* the arms spin, or stop */
        strike_spin_a = 1;
        strike_spin_a_angle = 0;
        break;
    case 1115:
        strike_spin_a = 0;
        Strike_ArmSpinA(a, 0);
        break;
    case 1116:
        strike_spin_b = 1;
        strike_spin_b_angle = 0;
        break;
    case 1117:
        strike_spin_b = 0;
        Strike_ArmSpinB(a, 0);
        break;
    case 1118:                         /* retail had codes here that do nothing: the shape of its compare tree shows */
    case 1119:                         /* them, their number and values are not recoverable (Likely) */
        break;
    case 0:                            /* everything as at the start */
        strike_face = 0xFF;
        Strike_Event(a, 1);
        Strike_Event(a, 4);
        Strike_Event(a, 1101);
        Strike_Event(a, 1103);
        Strike_Event(a, 1111);
        Strike_Event(a, 1113);
        Strike_Event(a, 1115);
        Strike_Event(a, 1117);
        Strike_Event(a, 201);
        break;
    }
}

/* ---- what the main program calls ---- */

void Strike_AttackEvent(Actor *a, int value, int frames)
{
    Strike_AttackStart(a, frames, value);
}

void Strike_PrePose(Actor *a)
{
}

/* After the frame's pose: the face changes every 120 ticks, the arms spin on, the attack runs. */
void Strike_PostPose(Actor *a)
{
    Strike_Event(a, (g_MatchTimer / 120 & 1) + 201);
    if (strike_spin_a) {
        Strike_ArmSpinA(a, strike_spin_a_angle);
        strike_spin_a_angle += g_FrameStep * 196;
    }
    if (strike_spin_b) {
        Strike_ArmSpinB(a, strike_spin_b_angle);
        strike_spin_b_angle += g_FrameStep * 196;
    }
    Strike_AttackUpdate(a);
}

/* node `to` gets the place of node `from` on the body */
#define PLACE_LIKE(to, from) (n[to].local = n[from].local, n[to].bind = n[from].bind)

/* After every load of the overlay, and on RETRY. */
void Strike_Setup(Actor *a)
{
    Node *n;

    if (a->costume == 0) {
        strike_arm_a = 17;
        strike_arm_b = 21;
        strike_hand_a = 15;
        strike_hand_a1 = 16;
        strike_hand_a2 = 22;
        strike_hand_a3 = 24;
        strike_hand_b = 19;
        strike_hand_b1 = 20;
        strike_hand_b2 = 23;
        strike_hand_b3 = 25;
        strike_held_a = 26;
        strike_held_b1 = 27;
        strike_held_b2 = 28;
        strike_part_first = 29;
        strike_part_a = 41;
        strike_part_b = 43;
    } else {
        strike_arm_a = 16;
        strike_arm_b = 20;
        strike_hand_a = 14;
        strike_hand_a1 = 15;
        strike_hand_a2 = 21;
        strike_hand_a3 = 23;
        strike_hand_b = 18;
        strike_hand_b1 = 19;
        strike_hand_b2 = 22;
        strike_hand_b3 = 24;
        strike_held_a = 25;
        strike_held_b1 = 26;
        strike_held_b2 = 27;
        strike_part_first = 28;
        strike_part_a = 39;
        strike_part_b = 41;
    }
    n = a->nodes;
    strike_row_a = 0xFF;
    strike_row_b = 0xFF;
    PLACE_LIKE(strike_hand_a2, strike_hand_a1);
    PLACE_LIKE(strike_hand_b2, strike_hand_b1);
    PLACE_LIKE(strike_hand_a3, strike_hand_a1);
    PLACE_LIKE(strike_hand_b3, strike_hand_b1);
    PLACE_LIKE(strike_held_a, strike_arm_a);
    PLACE_LIKE(strike_held_b1, strike_arm_b);
    PLACE_LIKE(strike_held_b2, strike_arm_b);
    Strike_Event(a, 0);
    Strike_AttackReset(a);
}
