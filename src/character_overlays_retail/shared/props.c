/*
 * shared/props.c -- the attack that McLoad's overlay and Kelly's share: seven props, which are the dancer's third model in
 * seven pieces, fly one after the other at the opponent's head, bounce off it, tumble to the floor and shrink. Meanwhile four
 * rings and seven sparkles circle round the attacker, until the first prop sets off and the sparkles fly apart.
 *
 * The dancer's own file has AttackStart, PropsUpdate and what the sparkles do, which differ. Its header says what the variables
 * are called, and: PROP_MODEL (the nodes of the third model), RING_TEX and SPARK_TEX (the texture records of the rings and of the
 * sparks), RETARGET_LIFT, and the type Sparkle. The types and the launch itself are in props.h.
 */

/* Nothing of the attack is left. */
void OWN(AttackReset)(void)
{
    Prop *p = props;
    s16 i;

    for (i = 0; i < PROPS; i++) {
        p->pos.vx = 0;
        p->pos.vy = 0;
        p->pos.vz = 0;
        p->vx = 0;
        p->vy = 0;
        p->turn.vx = 0;
        p->turn.vy = 0;
        p->turn.vz = 0;
        p->shown = 0;
        p->state = PROP_WAITS;
        p->size = 0;
        p->life = 0;
        p++;
    }
    props_power = 0;
    OWN(SparksClear)();
}

/* After a counter the props start again, from the new attacker's head. The way back takes props_frames. */
void OWN(Retarget)(Actor *a)
{
    SVECTOR to, way, from;
    Prop *p = props;
    Actor *target;
    int head, target_head, vx, ax, wait, flight, circle;
    s16 i;

    LAUNCH_ALOFT(RETARGET_LIFT)
    wait = (props_frames >> 2) * 4;
    flight = props_frames - wait;
    circle = wait - 2;
    if (flight == 0)
        flight = 1;
    LAUNCH_FLIGHT(props_frames, flight)
    props_phase_step = 0x800 / circle;
    props_phase = 0;
    OWN(SparklesInit)();
    OWN(RingsInit)();
    props_show = SHOW_CIRCLES;
    OWN(SparksClear)();
}

/* One frame of the attack. */
void OWN(AttackUpdate)(Actor *a)
{
    if (props_on != 0) {
        if (g_JudgeTick == 1)
            OWN(AttackJudge)(a);
        OWN(PropsUpdate)(props_actor[0]);
    }
}

/* The bar is judged: a hit or a miss. After a counter the attack starts again, the other way round. */
void OWN(AttackJudge)(Actor *a)
{
    if (g_MatchSide[props_actor[2]->side].hit != 1)
        props_missed = 1;
    else
        props_missed = 0;
    if (props_power < g_MatchSide[a->side].attack_power) {
        if (g_MatchSide[a->side].attack_state == 2) {
            props_missed = 2;
            props_frames = g_MatchSide[a->side].bar_timer;
            OWN(SwapActors)(props_actor);
            OWN(Retarget)(props_actor[0]);
        }
        props_power = g_MatchSide[a->side].attack_power;
    }
}

/* Prop i is node i of the model. It grows, but not further than its own largest size. */
void OWN(PropDraw)(Actor *a, s16 i)
{
    Node *node[PROPS];
    VECTOR size[PROPS];
    s16 largest[PROPS] = {0x3800, 0x339C, 0x2F9C, 0x2B9C, 0x279C, 0x239C, 0x1200};
    MATRIX m = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};

    node[0] = &PROP_MODEL[0];
    node[1] = &PROP_MODEL[1];
    node[2] = &PROP_MODEL[2];
    node[3] = &PROP_MODEL[3];
    node[4] = &PROP_MODEL[4];
    node[5] = &PROP_MODEL[5];
    node[6] = &PROP_MODEL[6];
    size[i].vx = props[i].size;
    size[i].vy = props[i].size;
    size[i].vz = props[i].size;
    if (size[i].vx >= largest[i]) {
        size[i].vx = largest[i];
        size[i].vy = largest[i];
        size[i].vz = largest[i];
    }
    m.t[0] = props[i].pos.vx;
    m.t[1] = props[i].pos.vy;
    m.t[2] = props[i].pos.vz;
    RotMatrixYXZ(&props[i].turn, &m);
    Object_BuildMatrices(node[i], &m, &size[i].vx);
    ModelNode_DrawIfInFront(node[i]);
}

/* Walks `steps` steps along the line from one place to another (Bresenham's way: 1 along the longer side in each step, and 1
 * along the shorter one whenever enough has come together). 1 = there. */
int OWN(LineStep)(s16 from_x, s16 from_y, s16 to_x, s16 to_y, SVECTOR *out, s16 steps)
{
    s16 x = from_x, dx = to_x - x, y = from_y, dy = to_y - y;
    s16 step_x, step_y, sum, i;

    step_x = 1;
    if (dx < 0) {
        step_x = -1;
        dx = -dx;
    }
    step_y = 1;
    if (dy < 0) {
        step_y = -1;
        dy = -dy;
    }
    sum = 0;
    for (i = 0; i < steps; i++) {
        if (dx >= dy) {
            if (dx >= i) {
                x += step_x;
                sum += dy;
                if (sum >= dx) {
                    y += step_y;
                    sum -= dx;
                }
            }
        } else {
            if (dy >= i) {
                y += step_y;
                sum += dx;
                if (sum >= dy) {
                    x += step_x;
                    sum -= dy;
                }
            }
        }
    }
    out->vx = x;
    out->vy = y;
    if (i >= dy && i >= dx)
        return 1;
    return 0;
}

/* ---- the rings ---- */

void OWN(RingsInit)(void)
{
    Ring *r = rings;
    s16 i;

    for (i = 0; i < RINGS; i++) {
        r->pos.vx = 0;
        r->pos.vy = 0;
        r->pos.vz = 0;
        r->size.vx = 0x1000;
        r->size.vy = 0x1000;
        r->size.vz = 0x1000;
        r->frame = 0;
        r->angle = i * 0x400;
        r++;
    }
}

/* The rings go round the dancer, nearer and smaller as props_phase grows. */
void OWN(RingsUpdate)(Actor *a)
{
    SVECTOR centre;
    Ring *r = rings;
    u16 angle;
    s16 i;

    centre.vx = a->pos.vx;
    centre.vy = 0;
    centre.vz = a->pos.vz;
    ring_radius = (g_SinTable[(props_phase & 0xFFF) + 0x400] * 75 >> 10) + 300;
    for (i = 0; i < RINGS; i++) {
        angle = r->angle & 0xFFF;
        r->pos.vx = centre.vx + (g_SinTable[angle] * ring_radius >> 12);
        r->pos.vy = centre.vy;
        r->pos.vz = centre.vz + (g_SinTable[angle + 0x400] * ring_radius >> 12);
        r->angle = (r->angle + g_FrameStep * 80) & 0xFFF;
        r->size.vx = (g_SinTable[(0x400 - props_phase) & 0xFFF] * 0x800 >> 12) + 0x800;
        r->size.vy = (g_SinTable[(0x400 - props_phase) & 0xFFF] * 0x800 >> 12) + 0x800;
        r->size.vz = 0x1000;
        r->frame = (r->frame + 1) & 3;
        OWN(RingDraw)(r);
        r++;
    }
}

/* A ring: a square of 200 with its picture, added to what is behind it. */
void OWN(RingDraw)(Ring *r)
{
    SVECTOR v[4];
    MATRIX m, screen;
    POLY_FT4 *p;
    TexRecord *tex = RING_TEX;

    v[0].vx = -100;
    v[0].vy = 100;
    v[0].vz = 0;
    v[1].vx = 100;
    v[1].vy = 100;
    v[1].vz = 0;
    v[2].vx = -100;
    v[2].vy = -100;
    v[2].vz = 0;
    v[3].vx = 100;
    v[3].vy = -100;
    v[3].vz = 0;
    m = g_IdentityMatrix;
    m.t[0] = r->pos.vx;
    m.t[1] = r->pos.vy;
    m.t[2] = r->pos.vz;
    ring_scale.vx = r->size.vx * g_StageObject->scale >> 8;
    ring_scale.vy = r->size.vy * g_StageObject->scale >> 8;
    ring_scale.vz = r->size.vz * g_StageObject->scale >> 8;
    ScaleMatrix(&m, &ring_scale);
    RotMatrixY(r->angle, &m);
    CompMatrix(&props_view, &m, &screen);
    SetRotMatrix(&screen);
    SetTransMatrix(&screen);
    p = (*(POLY_FT4 **)&g_PrimNext)++;
    SetPolyFT4(p);
    SetSemiTrans(p, 1);
    setRGB0(p, 100, 100, 100);
    setUV4(p, tex->u + ring_cell[r->frame].u, tex->v + ring_cell[r->frame].v,
           tex->u + ring_cell[r->frame].u + ring_cell[r->frame].w, tex->v + ring_cell[r->frame].v,
           tex->u + ring_cell[r->frame].u, tex->v + ring_cell[r->frame].v + ring_cell[r->frame].h,
           tex->u + ring_cell[r->frame].u + ring_cell[r->frame].w, tex->v + ring_cell[r->frame].v + ring_cell[r->frame].h);
    p->clut = tex->clut;
    p->tpage = tex->tpage | 0x20;
    ring_depth = RotTransPers4(&v[0], &v[1], &v[2], &v[3], (DVECTOR *)&p->x0, (DVECTOR *)&p->x1, (DVECTOR *)&p->x2,
                               (DVECTOR *)&p->x3, &ring_p, &ring_flag) - 0x60;
    if ((u32)ring_depth < 0x1000)
        addPrim(&g_OrderingTable[ring_depth], p);
}

/* ---- the sparkles ---- */

/* The sparkles set off from the dancer's head, one every 3 frames, more or less towards the opponent's. */
void OWN(SparkleScatter)(Actor *a)
{
    SVECTOR to;
    Sparkle *s = sparkles;
    Actor *target = g_DancerObjects[a->side ^ 1][0];
    int target_head = target->head, head;
    s16 i, dx, dy, angle;

    to.vx = target->nodes[target_head].world.t[0];
    to.vy = target->nodes[target_head].world.t[1];
    to.vz = target->nodes[target_head].world.t[2];
    head = a->head;
    for (i = 0; i < SPARKLES; i++) {
        s->pos.vx = a->nodes[head].world.t[0];
        s->pos.vy = a->nodes[head].world.t[1];
        s->pos.vz = a->nodes[head].world.t[2];
        dx = to.vx - s->pos.vx;
        dy = to.vy - s->pos.vy;
        angle = ratan2(dy, dx) + (rand() % 800 - 400);
        if (ON_STAGE_11) {
            angle = rand() % 800 + 0x670;
            if (g_Stage11Side == 1)
                angle = rand() % 800 - 400;
        }
        s->delay = i * 3;
        s->unk12 = 0;
        s->dx = g_SinTable[(angle & 0xFFF) + 0x400] * 128 >> 12;
        s->dy = g_SinTable[angle & 0xFFF] * 128 >> 12;
        s++;
    }
}

/* `count` links in a row, all at one place. */
void OWN(ChainInit)(Link *link, SVECTOR *at, s16 count)
{
    s16 i;

    for (i = 0; i < count; i++) {
        link->prev = i == 0 ? 0 : link - 1;
        link->next = i == count - 1 ? 0 : link + 1;
        link->pos.vx = at->vx;
        link->pos.vy = at->vy;
        link->pos.vz = at->vz;
        link++;
    }
}

/* ---- the sparks where a prop hits ---- */

/* Clears the first spark ten times: the pointer never moves on. */
void OWN(SparksClear)(void)
{
    Spark *s = sparks;
    s16 i;

    for (i = 0; i < SPARKS; i++) {
        s->pos.vx = 0;
        s->pos.vy = 0;
        s->pos.vz = 0;
        s->frame = 0;
        s->on = 0;
    }
}

void OWN(SparkAt)(s16 i, SVECTOR *at)
{
    Spark *s = &sparks[i];

    s->pos.vx = at->vx;
    s->pos.vy = at->vy;
    s->pos.vz = at->vz;
    s->frame = 0;
    s->on = 1;
}

/* Each spark shows its four pictures. */
void OWN(SparksDraw)(void)
{
    Spark *s = sparks;
    TexRecord *tex = SPARK_TEX;
    s16 i;

    SetRotMatrix(&props_view);
    SetTransMatrix(&props_view);
    for (i = 0; i < SPARKS; i++) {
        if (s->on == 1) {
            Sprite3D_DrawFT4(128, 128, 128, &s->pos, tex->u + spark_cell[s->frame].u, tex->v + spark_cell[s->frame].v,
                             tex->clut + 64, spark_cell[s->frame].w, spark_cell[s->frame].h, tex->tpage, 128, 2,
                             g_OrderingTable - 0x100);
            s->frame++;
            if (s->frame >= 4)
                s->on = 0;
        }
        s++;
    }
}
