/*
 * shared/card.c -- the attack that Hustle Kong and Hiro have. It comes behind actors.c. Types, numbers and what a
 * character's header has to define: card.h.
 *
 * In plain words: the attacker holds a card and throws it in an arc to a place in front of the camera, on the opponent's
 * side. It turns with its way; its back is white. Its four corners leave ribbons in rainbow colours on the screen. A hit
 * puts the card flat over the opponent: the ribbons fly apart, then the card falls out of the picture. A miss shows it there
 * only for a moment. After a counter the card circles the dancer who countered, and is thrown back.
 *
 * Each of the two slots goes through the states in card_state_fn; `card_frames` is how long the attack was asked to take.
 */

#define CARD_LEAD 20                   /* the card leaves the hand this many frames before the attack is judged */
#define CARD_SPEED 0x2E8E              /* its speed at first */
#define CARD_FASTER 0x43B              /* and what each frame adds */
#define CARD_HALF_WIDTH 191            /* of the card that lies flat on the screen */
#define CARD_HALF_HEIGHT 120

/* the bands between the ribbons of neighbouring corners */
#define RIBBONS_DRAW(draw) \
    draw(&card_ribbon[0], &card_ribbon[1]); \
    draw(&card_ribbon[1], &card_ribbon[3]); \
    draw(&card_ribbon[3], &card_ribbon[2]); \
    draw(&card_ribbon[2], &card_ribbon[0]);

#define RIBBONS_CLEAR() \
    for (i = 0; i < CARD_RIBBONS; i++) \
        OWN(RibbonClear)(&card_ribbon[i]);

/* the corners of the flat card join the ribbons */
#define RIBBONS_FROM_FLAT() \
    OWN(RibbonAddXY)(&card_ribbon[0], card.m.t[0], card.m.t[1] - CARD_HALF_HEIGHT); \
    OWN(RibbonAddXY)(&card_ribbon[1], card.m.t[0] + CARD_HALF_WIDTH, card.m.t[1]); \
    OWN(RibbonAddXY)(&card_ribbon[2], card.m.t[0] - CARD_HALF_WIDTH, card.m.t[1]); \
    OWN(RibbonAddXY)(&card_ribbon[3], card.m.t[0], card.m.t[1] + CARD_HALF_HEIGHT);

/* where the card flies to: in front of the camera, a little to the opponent's side */
#define CARD_AIM(seen, to) \
    memset(&to, 0, sizeof(to)); \
    to.vx = card_actor.target[0]->side * 128 - 64; \
    to.vz = 394; \
    seen = to; \
    OWN(ViewToWorld)(&seen, &to);

/* On every load, and when a match starts again. */
void OWN(AttackReset)(Actor *a)
{
    int i;

    OWN(GetActors)(a, card_actor.pair);
    OWN(CardReset)();
    card_stage_event = 0;
    card_frames[0] = card_frames[1] = 0;
    card_timer[0] = card_timer[1] = 0;
    card_state[0] = card_state[1] = 0;
    setVector(&card_start[0], 0, 0, 0);
    setVector(&card_start[1], 0, 0, 0);
    RIBBONS_CLEAR()
}

/* An attack starts, in the second slot if the first one is still busy. Only the clip's event with the value 0 does it. */
void OWN(AttackStart)(Actor *a, int frames, int value)
{
    int i;

    if (value != 0)
        return;
    if (card_state[0] != CARD_IDLE) {
        card_state[1] = CARD_HOLD;
        card_timer[1] = 0;
        card_frames[1] = frames;
    } else {
        card_state[0] = CARD_HOLD;
        card_timer[0] = 0;
        card_frames[0] = frames;
        card_stage_event = 0;
    }
    OWN(CardReset)();
    if (ON_STAGE_11)
        Stage11_Event3C1C(1);
    RIBBONS_CLEAR()
    OWN(GetActors)(a, card_actor.pair);
}

void OWN(AttackUpdate)(Actor *a)
{
    int i;

    for (i = 0; i < 2; i++)
        card_state_fn[card_state[i]](a, i);
    if (card_stage_event == 1 && ON_STAGE_11)
        card_stage_event ^= Stage11_Event3C78(1, 0, 0, 0);
}

int OWN(StateIdle)(Actor *a, int slot)
{
    return 1;
}

/* The card is in the attacker's hand, half as large as in flight. */
int OWN(StateHold)(Actor *a, int slot)
{
    SVECTOR at;

    at.vx = card_actor.pair[0]->nodes[CARD_HAND].world.t[0];
    at.vy = card_actor.pair[0]->nodes[CARD_HAND].world.t[1];
    at.vz = card_actor.pair[0]->nodes[CARD_HAND].world.t[2];
    Effect_DancerPoint(&at, &at, card_actor.pair[0]->side);
    card.m.t[0] = at.vx;
    card.m.t[1] = at.vy;
    card.m.t[2] = at.vz;
    RIBBONS_DRAW(OWN(RibbonDraw))
    OWN(CardDraw)(6);
    card_timer[slot] += g_FrameStep;
    if (card_timer[slot] > card_frames[slot] - CARD_LEAD) {
        card_state[slot]++;
        setVector(&card_start[slot], card_actor.pair[0]->nodes[CARD_HAND].world.t[0],
                  card_actor.pair[0]->nodes[CARD_HAND].world.t[1], card_actor.pair[0]->nodes[CARD_HAND].world.t[2]);
    }
    return 1;
}

/* The card flies, faster and faster. */
int OWN(StateThrow)(Actor *a, int slot)
{
    SVECTOR seen, to;
    int i;

    CARD_AIM(seen, to)
    OWN(CardMove)(&card_start[slot], &to, &card);
    RIBBONS_DRAW(OWN(RibbonDraw))
    for (i = 0; i < g_FrameStep; i++) {
        card.speed += CARD_FASTER;
        card.angle += card.speed;
    }
    OWN(CardDraw)(5);
    card_timer[slot] += g_FrameStep;
    if (card_timer[slot] > card_frames[slot])
        card_state[slot]++;
    return 1;
}

/* Was the opponent hit? 0 = no, 1 = yes, 2 = the attack was countered and comes back. */
int OWN(StateJudge)(Actor *a, int slot)
{
    SVECTOR seen, to;

    CARD_AIM(seen, to)
    OWN(CardMove)(&card_start[slot], &to, &card);
    RIBBONS_DRAW(OWN(RibbonDraw))
    OWN(CardDraw)(5);
    card_ribbon[0].count = card_ribbon[1].count = card_ribbon[2].count = card_ribbon[3].count = 0;
    if (g_MatchSide[card_actor.target[0]->side].hit) {
        Sfx_Play(CARD_SFX_HIT, -1, -1, -1);
        if (ON_STAGE_11 && card_actor.target[0]->side != g_Stage11Side)
            card_stage_event = 1;
        OWN(CardToScreen)();
        card_timer[slot] = 0;
        card_state[slot] = CARD_HIT;
    } else if (g_MatchSide[a->side].attack_state == 2) {
        card_state[slot] = CARD_COUNTER;
        card_timer[slot] = 0;
        card_frames[slot] = g_MatchSide[a->side].bar_timer >> 1;
        OWN(SwapActors)(card_actor.pair);
        setVector(&card_start[slot], card.m.t[0], card.m.t[1], card.m.t[2]);
        return 2;
    } else {
        OWN(CardToScreen)();
        card_timer[slot] = 0;
        card_state[slot] = CARD_MISS;
        return 0;
    }
    return 1;
}

/* The card lies flat over the opponent, and the ribbons fly apart. */
int OWN(StateHit)(Actor *a, int slot)
{
    OWN(CardFlat)(card.m.t[0], card.m.t[1], CARD_HALF_WIDTH, CARD_HALF_HEIGHT, 0, 0);
    RIBBONS_FROM_FLAT()
    card_timer[slot] += g_FrameStep;
    OWN(RibbonsSpread)();
    RIBBONS_DRAW(OWN(RibbonDraw))
    if (card_timer[slot] > card_frames[slot] >> 1)
        card_state[slot]++;
    return 1;
}

/* It falls, and the ribbons go out. The time runs twice as fast here. */
int OWN(StateFall)(Actor *a, int slot)
{
    OWN(CardFlat)(card.m.t[0], card.m.t[1], CARD_HALF_WIDTH, CARD_HALF_HEIGHT, 0,
                  (card_timer[slot] - (card_frames[slot] >> 1)) << 2);
    card_timer[slot] += g_FrameStep;
    OWN(RibbonsSpread)();
    RIBBONS_DRAW(OWN(RibbonDrawLate))
    card_timer[slot] += g_FrameStep;
    if (card_timer[slot] > card_frames[slot])
        card_state[slot]++;
    return 1;
}

int OWN(StateDone)(Actor *a, int slot)
{
    card_state[slot] = CARD_IDLE;
    return 1;
}

/* The card circles the dancer who countered, once in 64 frames, and is thrown from there. */
int OWN(StateCounter)(Actor *a, int slot)
{
    DVECTOR round = {
        g_SinTable[card_timer[slot] * 64 & 0xFFF] >> 3,
        g_SinTable[(card_timer[slot] * 64 & 0xFFF) + 0x400] >> 3,
    };
    SVECTOR at;

    at.vx = card_actor.pair[0]->pos.vx + round.vx;
    at.vy = card_actor.pair[0]->pos.vy;
    at.vz = card_actor.pair[0]->pos.vz + round.vy;
    Effect_DancerPoint(&at, &at, card_actor.pair[0]->side);
    card.m.t[0] = at.vx;
    card.m.t[1] = at.vy;
    card.m.t[2] = at.vz;
    RIBBONS_DRAW(OWN(RibbonDraw))
    OWN(CardDraw)(6);
    card_timer[slot] += g_FrameStep;
    if (card_timer[slot] > card_frames[slot] * 2 - CARD_LEAD) {
        card_timer[slot] -= card_frames[slot];
        card_state[slot] = CARD_THROW;
        card.angle = 0;
        card.speed = CARD_SPEED;
        setVector(&card_start[slot], card.m.t[0], card.m.t[1], card.m.t[2]);
    }
    return 1;
}

/* The card lies flat on the screen for a moment. */
int OWN(StateMiss)(Actor *a, int slot)
{
    OWN(CardFlat)(card.m.t[0], card.m.t[1], CARD_HALF_WIDTH, CARD_HALF_HEIGHT, 0, 0);
    RIBBONS_FROM_FLAT()
    card_timer[slot] += g_FrameStep;
    RIBBONS_DRAW(OWN(RibbonDraw))
    card_timer[slot] += g_FrameStep;
    if (card_timer[slot] > card_frames[slot] >> 1)
        card_state[slot] = CARD_DONE;
    return 1;
}

/* From here on the card's place is the opponent's on the screen. */
int OWN(CardToScreen)(void)
{
    MATRIX m;
    SVECTOR at;
    DVECTOR screen;
    s32 p, flag;

    at.vx = card_actor.target[0]->pos.vx;
    at.vy = card_actor.target[0]->pos.vy;
    at.vz = card_actor.target[0]->pos.vz;
    Effect_DancerPoint(&at, &at, card_actor.target[0]->side);
    CompMatrix(&g_CameraView, &g_StageObject->matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransPers(&at, &screen, &p, &flag);
    card.m.t[0] = screen.vx;
    card.m.t[1] = screen.vy;
    return 1;
}

/* A new card in the hand, with one of its two pictures. */
int OWN(CardReset)(void)
{
    Card *c = &card;

    COPY_ROTATION(&c->m, &g_IdentityMatrix);
    card.m.t[0] = card_actor.pair[0]->nodes[CARD_HAND].world.t[0];
    card.m.t[1] = card_actor.pair[0]->nodes[CARD_HAND].world.t[1];
    card.m.t[2] = card_actor.pair[0]->nodes[CARD_HAND].world.t[2];
    card.picture = rand() & 1;
    card.angle = 0;
    card.speed = CARD_SPEED;
    return 1;
}

/* One step of the way from `from` to `to`. Along the ground the card is where the sine of its angle says; its height is the
 * goal's, less a sixteenth of the sine of twice the angle. It faces along its way: row 1 is the direction, row 2 down. */
int OWN(CardMove)(SVECTOR *from, SVECTOR *to, Card *c)
{
    SVECTOR way, step;

    way.vx = to->vx - from->vx;
    way.vy = to->vy - from->vy;
    way.vz = to->vz - from->vz;
    step.vx = c->m.t[0];
    step.vy = c->m.t[1];
    step.vz = c->m.t[2];
    c->m.t[0] = from->vx + (g_SinTable[c->angle >> 9 & 0xFFF] * way.vx >> 12);
    c->m.t[1] = to->vy + (-g_SinTable[c->angle >> 8 & 0xFFF] >> 4);
    c->m.t[2] = from->vz + (g_SinTable[c->angle >> 9 & 0xFFF] * way.vz >> 12);
    step.vx -= c->m.t[0];
    step.vy -= c->m.t[1];
    step.vz -= c->m.t[2];
    step.vx *= -1;
    step.vy *= -1;
    step.vz *= -1;
    VectorNormalSS(&step, &step);
    c->m.m[2][0] = 0;
    c->m.m[2][1] = -0x1000;
    c->m.m[2][2] = 0;
    c->m.m[1][0] = step.vx;
    c->m.m[1][1] = step.vy;
    c->m.m[1][2] = step.vz;
    MatrixNormal_1(&c->m, &c->m);
    return 1;
}

/* The card flat on the screen, on its corner: its middle at x, y, moved by dx, dy; w and h are half its size. */
int OWN(CardFlat)(s16 x, s16 y, s16 w, s16 h, s16 dx, s16 dy)
{
    x += dx;
    y += dy;
    OWN(QuadGT4)(128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, x, y - h, x + w, y, x - w, y, x, y + h,
                 CARD_FLAT_U, CARD_FLAT_V, CARD_CLUT, 127, 127, CARD_TEX.tpage, 0, g_OrderingTable);
    return 1;
}

/* corner n: the card's middle, and half of a row of its rotation to one side of it */
#define CORNER(n, sign, row) \
    { \
        SVECTOR *v = &corner[n]; \
\
        setVector(v, card.m.t[0] sign (card.m.m[row][0] >> shift), card.m.t[1] sign (card.m.m[row][1] >> shift), \
                  card.m.t[2] sign (card.m.m[row][2] >> shift)); \
    }

/* The card in the stage; each step of `shift` halves it. The cross product of two of its edges on the screen tells which side
 * is seen: the picture, or the white back. Its corners join the ribbons. */
int OWN(CardDraw)(s8 shift)
{
    SVECTOR corner[4];
    DVECTOR screen[4];
    s32 z[4];
    VECTOR right, left, cross;
    MATRIX m;
    DVECTOR *at;

    CORNER(0, +, 0)
    CORNER(1, +, 1)
    CORNER(2, -, 1)
    CORNER(3, -, 0)
    CompMatrix(&g_CameraView, &g_StageObject->matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    at = screen;
    PointList_Project(corner, at, z, 4);
    right.vx = at[1].vx - at[0].vx;
    right.vy = at[1].vy - at[0].vy;
    right.vz = 0;
    left.vx = at[2].vx - at[0].vx;
    left.vy = at[2].vy - at[0].vy;
    left.vz = 0;
    OuterProduct0(&right, &left, &cross);
    if (cross.vz > 0)
        OWN(QuadGT4)(128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, at[0].vx, at[0].vy,
                     at[1].vx, at[1].vy, at[2].vx, at[2].vy, at[3].vx, at[3].vy, CARD_U, CARD_V,
                     CARD_CLUT, 127, 127, CARD_TEX.tpage, 0, g_OrderingTable + (z[0] >> 2) - 0x60);
    else
        OWN(QuadG4)(255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, at[0].vx, at[0].vy,
                    at[1].vx, at[1].vy, at[2].vx, at[2].vy, at[3].vx, at[3].vy, 0,
                    g_OrderingTable + (z[0] >> 2) - 0x60);
    OWN(RibbonAdd)(&card_ribbon[0], &at[0]);
    OWN(RibbonAdd)(&card_ribbon[1], &at[1]);
    OWN(RibbonAdd)(&card_ribbon[2], &at[2]);
    OWN(RibbonAdd)(&card_ribbon[3], &at[3]);
    return 1;
}

/* A point that the camera sees, as a place in the stage: turned back by the view's rotation (its columns for its rows), and
 * the camera's own place added. */
int OWN(ViewToWorld)(SVECTOR *in, SVECTOR *out)
{
    MATRIX m;
    SVECTOR v;

    v = *in;
    CompMatrix(&g_CameraView, &g_StageObject->matrix, &m);
    out->vx = (v.vx * m.m[0][0] + v.vy * m.m[1][0] + v.vz * m.m[2][0]) >> 12;
    out->vy = (v.vx * m.m[0][1] + v.vy * m.m[1][1] + v.vz * m.m[2][1]) >> 12;
    out->vz = (v.vx * m.m[0][2] + v.vy * m.m[1][2] + v.vz * m.m[2][2]) >> 12;
    out->vx += g_CameraPos.vx;
    out->vy += g_CameraPos.vy;
    out->vz += g_CameraPos.vz;
    return 1;
}

/* A new point at the head of a ribbon; the others move on. */
int OWN(RibbonAdd)(Ribbon *r, DVECTOR *at)
{
    int i;

    for (i = r->count; i > 0; i--)
        r->point[i] = r->point[i - 1];
    r->point[0] = *at;
    r->count++;
    if (r->count >= RIBBON_POINTS)
        r->count = RIBBON_POINTS - 1;
    return 1;
}

int OWN(RibbonAddXY)(Ribbon *r, s16 x, s16 y)
{
    int i;

    for (i = r->count; i > 0; i--)
        r->point[i] = r->point[i - 1];
    r->point[0].vx = x;
    r->point[0].vy = y;
    r->count++;
    if (r->count >= RIBBON_POINTS)
        r->count = RIBBON_POINTS - 1;
    return 1;
}

/* The ribbons fly apart: every point but the newest moves on, each ribbon in its corner's direction. */
int OWN(RibbonsSpread)(void)
{
    DVECTOR *top, *right, *left, *bottom;
    int i;

    top = &card_ribbon[0].point[card_ribbon[0].count];
    right = &card_ribbon[1].point[card_ribbon[1].count];
    left = &card_ribbon[2].point[card_ribbon[2].count];
    bottom = &card_ribbon[3].point[card_ribbon[3].count];
    for (i = card_ribbon[0].count; i > 0; i--) {
        top->vy -= 40;
        top--;
        right->vx += 64;
        right--;
        left->vx -= 64;
        left--;
        bottom->vy += 40;
        bottom--;
    }
    return 1;
}

int OWN(RibbonClear)(Ribbon *r)
{
    int i;

    for (i = 0; i < RIBBON_POINTS; i++) {
        r->point[i].vx = 0;
        r->point[i].vy = 0;
    }
    r->count = 0;
    return 1;
}

/* the rainbow: an eighth of the colour circle for each point, every colour between 32 and 160 */
#define RAINBOW_R(i) ((g_SinTable[((i) * 512 & 0xFFF) + 0x400] >> 6) + 96)
#define RAINBOW_G(i) ((g_SinTable[(i) * 512 & 0xFFF] >> 6) + 96)
#define RAINBOW_B(i) ((-g_SinTable[(i) * 512 & 0xFFF] >> 6) + 96)

/* The band between two ribbons, one quad for each step, added to the picture. The older, the darker. */
int OWN(RibbonDraw)(Ribbon *a, Ribbon *b)
{
    int i;
    u8 r0, g0, b0, r1, g1, b1;

    for (i = 0; i < a->count - 1; i++) {
        r0 = RAINBOW_R(i) - RAINBOW_R(i) * i / 8;
        g0 = RAINBOW_G(i) - RAINBOW_G(i) * i / 8;
        b0 = RAINBOW_B(i) - RAINBOW_B(i) * i / 8;
        r1 = RAINBOW_R(i + 1) - RAINBOW_R(i + 1) * (i + 1) / 8;
        g1 = RAINBOW_G(i + 1) - RAINBOW_G(i + 1) * (i + 1) / 8;
        b1 = RAINBOW_B(i + 1) - RAINBOW_B(i + 1) * (i + 1) / 8;
        OWN(QuadG4)(r0, g0, b0, r0, g0, b0, r1, g1, b1, r1, g1, b1, a->point[i].vx, a->point[i].vy, b->point[i].vx,
                    b->point[i].vy, a->point[i + 1].vx, a->point[i + 1].vy, b->point[i + 1].vx, b->point[i + 1].vy, 2,
                    &g_OrderingTable[1]);
    }
    return 1;
}

/* The same band, but the newest end is dark: so the ribbons go out. */
int OWN(RibbonDrawLate)(Ribbon *a, Ribbon *b)
{
    int i;
    u8 r0, g0, b0, r1, g1, b1;

    for (i = 0; i < a->count - 1; i++) {
        r0 = RAINBOW_R(i) * i / 8;
        g0 = RAINBOW_G(i) * i / 8;
        b0 = RAINBOW_B(i) * i / 8;
        r1 = RAINBOW_R(i + 1) * (i + 1) / 8;
        g1 = RAINBOW_G(i + 1) * (i + 1) / 8;
        b1 = RAINBOW_B(i + 1) * (i + 1) / 8;
        OWN(QuadG4)(r0, g0, b0, r0, g0, b0, r1, g1, b1, r1, g1, b1, a->point[i].vx, a->point[i].vy, b->point[i].vx,
                    b->point[i].vy, a->point[i + 1].vx, a->point[i + 1].vy, b->point[i + 1].vx, b->point[i + 1].vy, 2,
                    &g_OrderingTable[1]);
    }
    return 1;
}

/* A quad with a picture and a colour at each corner. `semi`: 0 = solid, else 1 more than the GPU's way to blend. Nothing is
 * drawn while the screen effects are off. */
int OWN(QuadGT4)(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2, u8 r3, u8 g3, u8 b3, s32 x0, s32 y0, s32 x1,
                 s32 y1, s32 x2, s32 y2, s32 x3, s32 y3, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 semi, u32 *ot)
{
    POLY_GT4 *poly;

    if (g_CamFlagE524 == 0 || g_StageEventShotType != 0) {
        poly = (*(POLY_GT4 **)&g_PrimNext)++;
        SetPolyGT4(poly);
        if (semi != 0) {
            SetSemiTrans(poly, 1);
            tpage |= (semi - 1) << 5;
        }
        setRGB0(poly, r0, g0, b0);
        setRGB1(poly, r1, g1, b1);
        setRGB2(poly, r2, g2, b2);
        setRGB3(poly, r3, g3, b3);
        setUV4(poly, u, v, u + w, v, u, v + h, u + w, v + h);
        poly->clut = clut;
        poly->tpage = tpage;
        setXY4(poly, x0, y0, x1, y1, x2, y2, x3, y3);
        addPrim(ot, poly);
    }
    return 1;
}

/* The same without a picture. The way to blend needs a packet of its own here, linked in front of the quad. */
int OWN(QuadG4)(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2, u8 r3, u8 g3, u8 b3, s32 x0, s32 y0, s32 x1,
                s32 y1, s32 x2, s32 y2, s32 x3, s32 y3, s32 semi, u32 *ot)
{
    POLY_G4 *poly;
    u32 mode;

    if (g_CamFlagE524 == 0 || g_StageEventShotType != 0) {
        poly = (*(POLY_G4 **)&g_PrimNext)++;
        SetPolyG4(poly);
        setRGB0(poly, r0, g0, b0);
        setRGB1(poly, r1, g1, b1);
        setRGB2(poly, r2, g2, b2);
        setRGB3(poly, r3, g3, b3);
        setXY4(poly, x0, y0, x1, y1, x2, y2, x3, y3);
        addPrim(ot, poly);
        if (semi != 0) {
            poly->code |= 2;
            *(u32 *)g_PrimNext = 0x01000000;
            mode = 0xE1000600;
            mode |= (semi - 1) << 5;
            ((u32 *)g_PrimNext)[1] = mode;
            addPrim(ot, g_PrimNext);
            g_PrimNext += sizeof(DR_TPAGE);
        }
    }
    return 1;
}
