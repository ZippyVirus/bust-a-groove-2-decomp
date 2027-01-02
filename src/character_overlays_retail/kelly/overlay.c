/*
 * Kelly (character id 4): all routines of her overlay.
 *
 * Her attack is the seven props of ../shared/props.c, which McLoad has too. Besides that her overlay has her hair, four nodes that
 * hang and swing behind her head, a ribbon that trails from one hand, and the shapes of her hands, eyes and mouth.
 *
 * Checked against retail by tools/test_character_overlays.py and, for the bytes, by tools/overlay_copies_diff.py.
 */
#include "kelly.h"

/* ---- the attack ---- */

#include "../shared/actors.c"

/* An attack starts: the props wait over her head, the rings and the sparkles begin to circle. The sounds wait for 5/6 of the
 * time that the props wait. */
void Kelly_AttackStart(Actor *a, u32 frames, int value)
{
    SVECTOR to, way, from;
    Prop *p = props;
    Actor *target;
    int head, target_head, vx, ax, wait, flight, circle;
    s16 i;

    if (value != 0)
        return;
    Kelly_SoundsInit();
    Kelly_GetActors(a, props_actor);
    LAUNCH_ALOFT(500)
    wait = (frames >> 2) * 4 - (frames >> 5);
    flight = frames - wait;
    circle = wait - 2;
    if (flight == 0)
        flight = 1;
    LAUNCH_FLIGHT(wait, flight)
    props_missed = 0;
    props_power = 0;
    props_on = 1;
    props_phase_step = 0x800 / circle;
    props_phase = 0;
    Kelly_SparklesInit();
    Kelly_RingsInit();
    props_show = SHOW_CIRCLES;
    Kelly_SparksClear();
    if (ON_STAGE_11) {
        Stage11_Event3C1C(1);
        props_stage_told = 0;
    }
    kelly_sounds_wait = wait / 6 * 5;
}

/* Moves and draws the props, then the rings, the sparkles and the sparks. */
void Kelly_PropsUpdate(Actor *a)
{
    Prop *p = props;
    Actor *target = g_DancerObjects[a->side ^ 1][0];    /* read again where it is used, which the choice of registers shows */
    int head, there;
    s16 i;

    for (i = 0; i < PROPS; i++) {
        switch (p->state) {
        case PROP_WAITS:
            p->delay -= g_FrameStep;
            if (p->delay <= 0) {
                if (props_show == SHOW_CIRCLES)
                    props_show = SHOW_BURSTS;
                p->shown = 1;
                p->state = PROP_FLIES;
            }
            if (i == 0) {
                kelly_sounds_wait -= g_FrameStep;
                if (kelly_sounds_wait <= 0)
                    kelly_sounds_on = 1;
            }
            break;
        case PROP_FLIES:
            if (props_missed == 1)
                p->state = PROP_MISSES;
            target = g_DancerObjects[a->side ^ 1][0];
            head = target->head;
            props_target.vx = target->nodes[head].world.t[0];
            props_target.vy = target->nodes[head].world.t[1];
            props_target.vz = target->nodes[head].world.t[2];
            Effect_DancerPoint(&props_target, &props_target, a->side ^ 1);
            there = Kelly_LineStep(p->pos.vx, p->pos.vy, props_target.vx, props_target.vy, &p->pos, p->vx);
            p->vx += p->ax;
            p->size += 100;
            if (there == 1) {
                Kelly_SparkAt(i, &props_target);
                p->vx = rand() % 128 - 64;
                p->state = PROP_TUMBLES;
            }
            break;
        case PROP_MISSES:
            p->size -= 200;
            if (p->size <= 0)
                p->size = 0;
            Kelly_LineStep(p->pos.vx, p->pos.vy, props_target.vx, props_target.vy, &p->pos, p->vx);
            break;
        case PROP_TUMBLES:
            p->pos.vy -= p->vy;
            p->pos.vx += p->vx;
            p->pos.vz += p->vx >> 1;
            p->vy += 25;
            p->turn.vz += p->vy * 2;
            p->turn.vx += 50;
            if (p->turn.vx > 0x400)
                p->turn.vx = 0x400;
            if (p->pos.vy <= 50)
                p->state = PROP_LIES;
            break;
        case PROP_LIES:
            p->life -= g_FrameStep;
            p->size -= 50;
            if (p->size <= 0)
                p->size = 0;
            p->turn.vx += 50;
            if (p->turn.vx > 0x400)
                p->turn.vx = 0x400;
            if (p->life <= 0) {
                p->shown = 0;
                p->state = PROP_GONE;
            }
            break;
        case PROP_GONE:
            break;
        }
        p++;
    }
    Kelly_SoundsUpdate();
    {
        VECTOR unused = {0x1000, 0x1000, 0x1000, 0};
        SVECTOR at = {0, 0, 0, 0};
        MATRIX view;

        if (ON_STAGE_11 && (a->side ^ 1) != g_Stage11Side && props[0].state >= PROP_TUMBLES && props_stage_told == 0)
            props_stage_told = Stage11_Event3C78(1, &at, &unused, 0);
        if (props[PROPS - 1].state == PROP_GONE || props[PROPS - 1].size <= 0)
            props_on = 0;
        Copy32Bytes(&view, &g_CameraView);
        CompMatrix(&g_CameraView, &g_StageObject->matrix, &g_CameraView);
        p = props;
        for (i = 0; i < PROPS; i++) {
            if (p->shown == 1)
                Kelly_PropDraw(a, i);
            p++;
        }
        Copy32Bytes(&g_CameraView, &view);
    }
    props_view = g_CameraView;
    CompMatrix(&props_view, &props_actor[0]->draw, &props_view);
    switch (props_show) {
    case SHOW_CIRCLES:
        props_phase += props_phase_step * g_FrameStep;
        if (props_phase > 0x800)
            props_phase = 0x800;
        Kelly_SparklesUpdate(a);
        Kelly_RingsUpdate(a);
        break;
    case SHOW_BURSTS:
        Kelly_SparkleScatter(a);
        props_show = SHOW_FALLS;
        break;
    case SHOW_FALLS:
        Kelly_SparkleFall(a);
        break;
    }
    Kelly_SparksDraw();
}

#include "../shared/chain_follow.c"
#include "../shared/props.c"

/* a sparkle */
#define SPARKLE_DRAW(s) \
    Sprite3D_DrawFT4(128, 128, 128, &s->pos, tex->u + sparkle_cell.u, tex->v + sparkle_cell.v, tex->clut + 64, \
                     sparkle_cell.w, sparkle_cell.h, tex->tpage, s->size, 2, g_OrderingTable - 0x20)

/* the trails of all sparkles, smaller and darker */
#define TRAILS_DRAW() \
    for (i = 0; i < SPARKLES; i++) { \
        for (j = 0; j < TRAIL; j++) { \
            Sprite3D_DrawFT4(100, 100, 100, &trails[i][j].pos, tex->u + sparkle_cell.u, tex->v + sparkle_cell.v, \
                             tex->clut + 64, sparkle_cell.w, sparkle_cell.h, tex->tpage, 32, 2, g_OrderingTable - 0x20); \
        } \
    }

void Kelly_SparklesInit(void)
{
    Sparkle *s = sparkles;
    s16 i;

    for (i = 0; i < SPARKLES; i++) {
        s->pos.vx = 0;
        s->pos.vy = 0;
        s->pos.vz = 0;
        s->angle = i * 585;
        s->height = rand() % 0x1000;
        s->size = rand() % 48 + 48;
        s++;
    }
    {
        SVECTOR zero = {0, 0, 0, 0};
        s16 k;

        for (k = 0; k < SPARKLES; k++)
            Kelly_ChainInit(trails[k], &zero, TRAIL);
    }
}

/* The sparkles circle on a sphere round a place 300 behind her head. */
void Kelly_SparklesUpdate(Actor *a)
{
    SVECTOR centre;
    Sparkle *s = sparkles;
    TexRecord *tex = RING_TEX;
    int head = a->head;
    u16 angle, height;
    s16 i, j;

    centre.vx = a->nodes[head].world.t[0];
    centre.vy = a->nodes[head].world.t[1];
    centre.vz = a->nodes[head].world.t[2] + 300;
    sparkle_radius = (g_SinTable[(props_phase & 0xFFF) + 0x400] * 25 >> 8) + 400;
    SetRotMatrix(&props_view);
    SetTransMatrix(&props_view);
    for (i = 0; i < SPARKLES; i++) {
        height = s->height & 0xFFF;
        angle = s->angle & 0xFFF;
        s->height = (s->height + g_FrameStep * 50) & 0xFFF;
        s->angle = (s->angle + g_FrameStep * 40) & 0xFFF;
        s->pos.vx = centre.vx + (g_SinTable[angle] * sparkle_radius >> 12);
        s->pos.vy = centre.vy + (g_SinTable[height + 0x400] * sparkle_radius >> 12);
        s->pos.vz = centre.vz + (g_SinTable[angle + 0x400] * sparkle_radius >> 12);
        SPARKLE_DRAW(s);
        Kelly_ChainFollow(&s->pos, trails[i]);
        s++;
    }
    TRAILS_DRAW()
}

/* The sparkles fly apart, each one from its own frame on. */
void Kelly_SparkleFall(Actor *a)
{
    Sparkle *s = sparkles;
    TexRecord *tex = RING_TEX;
    s16 i, j;

    SetRotMatrix(&props_view);
    SetTransMatrix(&props_view);
    for (i = 0; i < SPARKLES; i++) {
        s->delay -= g_FrameStep;
        if (s->delay <= 0) {
            s->pos.vx += s->dx;
            s->pos.vy += s->dy;
            s->dx -= 2;
            SPARKLE_DRAW(s);
            Kelly_ChainFollow(&s->pos, trails[i]);
        }
        s++;
    }
    TRAILS_DRAW()
}

/* ---- the attack's sounds ---- */

void Kelly_SoundsInit(void)
{
    Sound *s = kelly_sounds;
    s16 delay[3] = {0, 20, 40};
    s16 i;

    for (i = 0; i < 3; i++) {
        s->played = 0;
        s->delay = delay[i];
        s++;
    }
    kelly_sounds_on = 0;
    kelly_sounds_wait = 0;
}

/* Once kelly_sounds_on is set, each sound plays when its time has come. */
void Kelly_SoundsUpdate(void)
{
    Sound *s = kelly_sounds;
    s16 i;

    if (kelly_sounds_on == 1) {
        for (i = 0; i < 3; i++) {
            s->delay -= g_FrameStep;
            if (s->delay <= 0 && s->played == 0) {
                Sfx_Play((u16)kelly_sfx[i], -1, -1, -1);
                s->played = 1;
            }
            s++;
        }
    }
}

/* ---- the ribbon, in the first costume only ---- */

void Kelly_RibbonOff(Actor *a)
{
    if (a->costume == 0)
        ribbon_on = 0;
}

/* One edge of the ribbon at the hand: from the hand's axes to the dancer's space. */
#define RIBBON_EDGE(head, edge) \
    ApplyMatrixSV(&hand->world, &(edge), &(head)); \
    (head).vx += hand->world.t[0]; \
    (head).vy += hand->world.t[1]; \
    (head).vz += hand->world.t[2]

/* The ribbon starts: all of it is at the hand. */
void Kelly_RibbonStart(Actor *a)
{
    Node *hand = &a->nodes[kelly_hand_b_shown];

    if (a->costume == 0) {
        RIBBON_EDGE(ribbon_head_b, ribbon_start_b);
        RIBBON_EDGE(ribbon_head_a, ribbon_start_a);
        Kelly_RibbonInit();
        ribbon_on = 1;
    }
}

/* In every frame, if the ribbon is on and she is drawn. */
void Kelly_RibbonUpdate(Actor *a)
{
    Node *hand;

    if (a->costume == 0 && ribbon_on == 1 && a->active == 1 && a->shown_a == 1 && a->shown_b == 1) {
        hand = &a->nodes[kelly_hand_b_shown];
        RIBBON_EDGE(ribbon_head_b, ribbon_edge_b);
        RIBBON_EDGE(ribbon_head_a, ribbon_edge_a);
        Kelly_RibbonDraw(a);
    }
}
void Kelly_RibbonInit(void)
{
    RibbonLink *l = ribbon;
    s16 i;

    for (i = 0; i < RIBBON; i++) {
        l->prev = i == 0 ? 0 : l - 1;
        l->next = i == RIBBON - 1 ? 0 : l + 1;
        l->a.vx = ribbon_head_a.vx;
        l->a.vy = ribbon_head_a.vy;
        l->a.vz = ribbon_head_a.vz;
        l->b.vx = ribbon_head_b.vx;
        l->b.vy = ribbon_head_b.vy;
        l->b.vz = ribbon_head_b.vz;
        l->red = 0x100 - i * 0x20;
        l++;
    }
}

/* The first link goes to the hand, and every other one to where the one before it was. Between each link and the next there is a
 * quad, red, which gets darker along the ribbon and is added to what is behind it. The first link's red, 256, does not fit in the
 * colour's byte, so the ribbon starts black at the hand. */
void Kelly_RibbonDraw(Actor *a)
{
    RibbonLink *l = ribbon;
    MATRIX m;
    s32 p, flag, depth;
    POLY_G4 *poly;
    DR_TPAGE *mode;
    u8 *next;
    int i;

    l->old_a.vx = l->a.vx = ribbon_head_a.vx;
    l->old_a.vy = l->a.vy = ribbon_head_a.vy;
    l->old_a.vz = l->a.vz = ribbon_head_a.vz;
    l->old_b.vx = l->b.vx = ribbon_head_b.vx;
    l->old_b.vy = l->b.vy = ribbon_head_b.vy;
    l->old_b.vz = l->b.vz = ribbon_head_b.vz;
    for (l = l->next; l != 0; l = l->next) {
        l->old_a.vx = l->a.vx;
        l->old_a.vy = l->a.vy;
        l->old_a.vz = l->a.vz;
        l->old_b.vx = l->b.vx;
        l->old_b.vy = l->b.vy;
        l->old_b.vz = l->b.vz;
        l->a.vx = l->prev->old_a.vx;
        l->a.vy = l->prev->old_a.vy;
        l->a.vz = l->prev->old_a.vz;
        l->b.vx = l->prev->old_b.vx;
        l->b.vy = l->prev->old_b.vy;
        l->b.vz = l->prev->old_b.vz;
    }
    CompMatrix(&g_CameraView, &a->draw, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    for (i = 0; i < RIBBON - 1; i++) {
        l = &ribbon[i];
        poly = (POLY_G4 *)g_PrimNext;
        depth = RotTransPers4(&l->a, &l->next->a, &l->b, &l->next->b, (DVECTOR *)&poly->x0, (DVECTOR *)&poly->x1,
                              (DVECTOR *)&poly->x2, (DVECTOR *)&poly->x3, &p, &flag);
        if ((u32)(depth - 0x60) < 0x1000 && flag >= 0) {
            g_PrimNext += sizeof(POLY_G4);
            SetPolyG4(poly);
            SetSemiTrans(poly, 1);
            poly->r0 = l->red;
            poly->r1 = l->next->red;
            poly->r2 = l->red;
            poly->r3 = l->next->red;
            poly->g0 = 0;
            poly->g1 = 0;
            poly->g2 = 0;
            poly->g3 = 0;
            poly->b0 = 0;
            poly->b1 = 0;
            poly->b2 = 0;
            poly->b3 = 0;
            addPrim(&g_OrderingTable[depth - 0x60], poly);
            next = g_PrimNext;
            mode = (DR_TPAGE *)next;
            next += sizeof(DR_TPAGE);
            g_PrimNext = next;
            SetDrawTPage(mode, 1, 1, GetTPage(0, 1, 0, 0));
            addPrim(&g_OrderingTable[depth - 0x60], mode);
        }
    }
}

/* ---- the hair ---- */

#include "../shared/matrix_normal.c"

/* Where the tip of hair node m would be if the hair did not bend: HAIR_LENGTH / 32 units down the node's own y axis (which is 4096
 * long). Shorty's overlay has the same routine, once for each of her two strands (../shared/hair_tip.c). */
#define DOWN(axis) ((axis) * -HAIR_LENGTH / 0x80000 * 4)

void Kelly_HairTip(MATRIX *m, VECTOR *tip)
{
    tip->vx = m->t[0] + DOWN(m->m[0][1]);
    tip->vy = m->t[1] + DOWN(m->m[1][1]);
    tip->vz = m->t[2] + DOWN(m->m[2][1]);
}

/* where a guard plane is: on node n, and 1/48 or 1/32 of its z axis (85 or 128 units) behind it */
#define GUARD(n, way) \
    guard = &a->nodes[n].world; \
    v.vx = guard->t[0] - way(guard->m[0][2]); \
    v.vy = guard->t[1] - way(guard->m[1][2]); \
    v.vz = guard->t[2] - way(guard->m[2][2])
#define NEAR_WAY(axis) (s16)((axis) / 48)
#define FAR_WAY(axis) (axis) / 32

/*
 * Node i of her hair, right after it is posed: it is turned so that it points at the place where its tip was in the frame before.
 * Then the tip goes to where the turned node has it, so the hair follows her late.
 *
 * The stage's wind moves the tip, it stays above the floor, and it does not go through her: a plane behind her neck or her back
 * stops it.
 */
void Kelly_HairUpdate(Actor *a, int i)
{
    MATRIX *hair = &a->nodes[kelly_hair + i].world;
    MATRIX *parent = &a->nodes[kelly_hair + i - 1].world;
    MATRIX *guard, *head;
    VECTOR v;
    s32 wind;

    if (a->posed == 0) {
        Kelly_HairTip(hair, &kelly_hair_tip[i]);
        return;
    }
    if (g_StageObject->wind.xy != 0 || g_StageObject->wind.v[2] != 0) {
        wind = ((g_SinTable[(g_MatchTimer << 7) & 0xFFF] + 0x1000) >> 2) + 0x800;
        kelly_hair_tip[i].vx += g_StageObject->wind.v[0] * wind >> 12;
        kelly_hair_tip[i].vy += g_StageObject->wind.v[1] * wind >> 12;
        kelly_hair_tip[i].vz += g_StageObject->wind.v[2] * wind >> 12;
    }
    if (kelly_hair_tip[i].vy < 0)
        kelly_hair_tip[i].vy = 0;
    switch (i) {
    case 0:
        GUARD(kelly_guard_1, NEAR_WAY);
        break;
    case 1:
        GUARD(kelly_guard_2, NEAR_WAY);
        break;
    default:
        GUARD(kelly_guard_3, FAR_WAY);
        break;
    }
    {
        VECTOR from, to, p0, p1, p2, hit;

        from.vx = guard->m[0][2];
        from.vy = guard->m[1][2];
        from.vz = guard->m[2][2];
        to.vx = v.vx - kelly_hair_tip[i].vx;
        to.vy = v.vy - kelly_hair_tip[i].vy;
        to.vz = v.vz - kelly_hair_tip[i].vz;
        if (Gte_Dot(&from, &to) < 0) {
            from.vx = kelly_hair_tip[i].vx;
            from.vy = kelly_hair_tip[i].vy;
            from.vz = kelly_hair_tip[i].vz;
            to.vx = from.vx + guard->m[0][2] / 16;
            to.vy = from.vy + guard->m[1][2] / 16;
            to.vz = from.vz + guard->m[2][2] / 16;
            p0.vx = v.vx;
            p0.vy = v.vy;
            p0.vz = v.vz;
            p1.vx = v.vx + guard->m[0][0] / 16;
            p1.vy = v.vy + guard->m[1][0] / 16;
            p1.vz = v.vz + guard->m[2][0] / 16;
            p2.vx = v.vx + guard->m[0][1] / 16;
            p2.vy = v.vy + guard->m[1][1] / 16;
            p2.vz = v.vz + guard->m[2][1] / 16;
            if (Segment_HitPlane(&from, &to, &p0, &p1, &p2, &hit) == 0)
                kelly_hair_tip[i] = hit;
        }
    }
    v.vx = hair->t[0] - kelly_hair_tip[i].vx;
    v.vy = 32 - (kelly_hair_tip[i].vy - hair->t[1]);
    v.vz = hair->t[2] - kelly_hair_tip[i].vz;
    VectorNormal(&v, &v);
    hair->m[0][1] = v.vx + parent->m[0][1] / (i * 4 + 4);
    hair->m[1][1] = v.vy + parent->m[1][1] / (i * 4 + 4);
    hair->m[2][1] = v.vz + parent->m[2][1] / (i * 4 + 4);
    hair->m[0][0] = parent->m[0][0];
    hair->m[1][0] = parent->m[1][0];
    hair->m[2][0] = parent->m[2][0];
    hair->m[0][2] = parent->m[0][2];
    hair->m[1][2] = parent->m[1][2];
    hair->m[2][2] = parent->m[2][2];
    {
        MATRIX rows;

        TransposeMatrix(hair, &rows);
        Kelly_MatrixNormal(&rows, &rows);
        TransposeMatrix(&rows, hair);
    }
    Kelly_HairTip(hair, &kelly_hair_tip[i]);
    if (a->scale_a.vz < a->scale_base.vz) {
        head = &a->nodes[a->head].world;
        hair->t[0] -= (s16)(head->m[0][2] >> 6);
        hair->t[1] -= (s16)(head->m[1][2] >> 6);
        hair->t[2] -= (s16)(head->m[2][2] >> 6);
    }
}

/* the scale a node hands on to its children */
#define CHILD_SCALE(out, scale, node) \
    (out).vx = (scale)->vx * (node)->bind.scale.vx >> 12; \
    (out).vy = (scale)->vy * (node)->bind.scale.vy >> 12; \
    (out).vz = (scale)->vz * (node)->bind.scale.vz >> 12

/* The executable's walk over a model's nodes (Pose_NodeTree), which also counts them: the four that are her hair have their own
 * place and turn worked out as soon as they are posed, so that the next one hangs from it. */
void Kelly_PoseNodes(Node *node, MATRIX *parent, VECTOR *scale)
{
    VECTOR own;
    MATRIX world;

    if (node == 0)
        return;
    kelly_posed++;
    CHILD_SCALE(own, scale, node);
    node->local->t[0] = node->bind.place.vx * scale->vx >> 12;
    node->local->t[1] = node->bind.place.vy * scale->vy >> 12;
    node->local->t[2] = node->bind.place.vz * scale->vz >> 12;
    CompMatrix(parent, node->local, &node->world);
    if (kelly_posed == kelly_hair)
        Kelly_HairUpdate(g_PoseActor_Kelly, 0);
    else if (kelly_posed == kelly_hair_2)
        Kelly_HairUpdate(g_PoseActor_Kelly, 1);
    else if (kelly_posed == kelly_hair_3)
        Kelly_HairUpdate(g_PoseActor_Kelly, 2);
    else if (kelly_posed == kelly_hair_4)
        Kelly_HairUpdate(g_PoseActor_Kelly, 3);
    world = node->world;
    Kelly_PoseNodes(node->sibling, parent, scale);
    Kelly_PoseNodes(node->child, &world, &own);
}

/* Her pose, in place of the executable's Pose_RootTree, which does the same for everyone else: the root goes `blend` / 4096 of
 * the way from where it was to where the clip has it, then come the other nodes. */
void Kelly_Pose(Node *node, MATRIX *place, VECTOR *scale, MATRIX *root, s32 blend, VECTOR *pos)
{
    VECTOR own;
    MATRIX world;
    VECTOR target;

    kelly_posed = 0;
    CHILD_SCALE(own, scale, node);
    node->local->t[0] = node->local->t[0] * scale->vx >> 7;
    node->local->t[1] = node->local->t[1] * scale->vy >> 7;
    node->local->t[2] = node->local->t[2] * scale->vz >> 7;
    if (blend < 0x1000) {
        target.vx = place->t[0] + node->local->t[0];
        target.vy = place->t[1] + node->local->t[1];
        target.vz = place->t[2] + node->local->t[2];
        LoadAverage12(&target.vx, &pos->vx, blend, 0x1000 - blend, &pos->vx);
    } else {
        pos->vx = place->t[0] + node->local->t[0];
        pos->vy = place->t[1] + node->local->t[1];
        pos->vz = place->t[2] + node->local->t[2];
    }
    CompMatrix(place, node->local, &world);
    if (blend < 0x1000) {
        Pose_BlendMatrix(&world, root, root, blend, 1);
        LoadAverage12(world.t, root->t, blend, 0x1000 - blend, root->t);
    } else {
        *root = world;
    }
    node->world = *root;
    Kelly_PoseNodes(node->sibling, place, scale);
    Kelly_PoseNodes(node->child, root, &own);
}

/* ---- Kelly herself ---- */

/* Which channel of a clip moves which node (each its own), and which node each body part is. Her second costume's model has fewer
 * nodes. */
void Kelly_NodeMap(Actor *a)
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
        channel[13] = 12;
        channel[21] = 13;
        channel[22] = 14;
        channel[23] = 15;
        channel[24] = 16;
        channel[25] = 17;
        channel[26] = 18;
        part[0] = 0;
        part[1] = 1;
        part[2] = 2;
        part[3] = 3;
        part[4] = 4;
        part[5] = 6;
        part[6] = 8;
        part[7] = 24;
        part[8] = 21;
        part[9] = 11;
        part[10] = 14;
        part[11] = 16;
        part[12] = 22;
        part[13] = 23;
        part[14] = 25;
        part[15] = 26;
        a->head = 13;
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
        channel[17] = 13;
        channel[18] = 14;
        channel[19] = 15;
        channel[20] = 16;
        channel[21] = 17;
        channel[22] = 18;
        part[0] = 0;
        part[1] = 1;
        part[2] = 2;
        part[3] = 3;
        part[4] = 4;
        part[5] = 6;
        part[6] = 8;
        part[7] = 20;
        part[8] = 17;
        part[9] = 11;
        part[10] = 13;
        part[11] = 15;
        part[12] = 18;
        part[13] = 19;
        part[14] = 21;
        part[15] = 22;
        a->head = 12;
        a->chest = 8;
        a->hand_a = 7;
        a->hand_b = 5;
    }
}

/* a hand shows the shape of node `shape`, and so does the body part that the hand is */
#define HAND(shown, hand, shape, number) \
    nodes[hand].child = &nodes[shape]; \
    a->part[number - kelly_first_part] = shape; \
    shown = shape;

/* Copies picture n of an eye over the one that shows, unless it is there already. Both eyes' pictures are the same ones. */
#define EYE(shown, n, right, down) \
    if (shown != (n)) { \
        tex = CharTexSlots[a->side][KELLY]; \
        r.x = tex[1].x; \
        r.y = tex[1].y + (n) * 64; \
        r.w = 16; \
        r.h = 64; \
        MoveImage(&r, tex->x + (right), tex->y + (down)); \
        shown = (n); \
    }

/* The same for the mouth, whose pictures are elsewhere in each costume. */
#define MOUTH(n) \
    if (kelly_mouth_shown != (n)) { \
        tex = CharTexSlots[a->side][KELLY]; \
        if (a->costume == 0) { \
            r.x = tex->x; \
            r.y = tex->y + 152 + (n) * 40; \
        } else { \
            r.x = tex->x + 16; \
            r.y = tex->y + 160 + (n) * 40; \
        } \
        r.w = 16; \
        r.h = 40; \
        MoveImage(&r, tex->x, tex->y + 112); \
        kelly_mouth_shown = (n); \
    }

/* a player's own dancer in a match: only then does the pad shake */
#define PAD_SHAKES (a->no_vibration == 0 && (g_GameType == 1 || g_GameType == 2))

/* The events her clips send: 0 all as at the start; 1..3, 1400 and 1401 the first hand, 4..6 the second; 101..103 and 104..106 the
 * eyes, 201 and 202 the mouth; 301 and 302 allow and forbid the blink, 303 and 304 shut one eye for longer; 901..903 shake the pad
 * of a player in a match; 1410 and 1411 start and end the ribbon. */
void Kelly_Event(Actor *a, unsigned code)
{
    Node *nodes = a->nodes;
    TexRecord *tex;
    RECT r;

    switch (code) {
    case 1:
        HAND(kelly_hand_a_shown, kelly_hand_a, kelly_hand_a1, kelly_part_a)
        break;
    case 2:
        HAND(kelly_hand_a_shown, kelly_hand_a, kelly_hand_a2, kelly_part_a)
        break;
    case 3:
        HAND(kelly_hand_a_shown, kelly_hand_a, kelly_hand_a3, kelly_part_a)
        break;
    case 4:
        HAND(kelly_hand_b_shown, kelly_hand_b, kelly_hand_b1, kelly_part_b)
        break;
    case 5:
        HAND(kelly_hand_b_shown, kelly_hand_b, kelly_hand_b2, kelly_part_b)
        break;
    case 6:
        HAND(kelly_hand_b_shown, kelly_hand_b, kelly_hand_b3, kelly_part_b)
        break;
    case 301:
        kelly_no_blink = 0;
        break;
    case 302:
        kelly_no_blink = 1;
        break;
    case 303:
        Kelly_Blink(a, BLINK_A);
        break;
    case 304:
        Kelly_Blink(a, BLINK_B);
        break;
    case 1400:
        HAND(kelly_hand_a_shown, kelly_hand_a, kelly_hand_a4, kelly_part_a)
        break;
    case 1401:
        HAND(kelly_hand_a_shown, kelly_hand_a, kelly_hand_a5, kelly_part_a)
        break;
    case 1410:
        Kelly_RibbonStart(a);
        break;
    case 1411:
        Kelly_RibbonOff(a);
        break;
    case 101:
        EYE(kelly_eye_a_shown, 0, 0, 0)
        break;
    case 102:
        EYE(kelly_eye_a_shown, 1, 0, 0)
        break;
    case 103:
        EYE(kelly_eye_a_shown, 2, 0, 0)
        break;
    case 104:
        EYE(kelly_eye_b_shown, 0, 36, 192)
        break;
    case 105:
        EYE(kelly_eye_b_shown, 1, 36, 192)
        break;
    case 106:
        EYE(kelly_eye_b_shown, 2, 36, 192)
        break;
    case 201:
        MOUTH(0)
        break;
    case 202:
        MOUTH(1)
        break;
    case 901:
        if (PAD_SHAKES)
            Dancer_StartVibration(a);
        break;
    case 902:
        if (PAD_SHAKES)
            GameFlow_Empty76D4(a);
        break;
    case 903:
        if (PAD_SHAKES)
            GameFlow_Empty76DC(a);
        break;
    case 0:
        kelly_eye_a_shown = 0xFF;
        kelly_eye_b_shown = 0xFF;
        kelly_mouth_shown = 0xFF;
        Kelly_Event(a, 1);
        Kelly_Event(a, 4);
        Kelly_Event(a, 101);
        Kelly_Event(a, 104);
        Kelly_Event(a, 201);
        Kelly_Event(a, 301);
        break;
    }
}

/* An attack clip starts the attack. */
void Kelly_AttackEvent(Actor *a, int value, int frames)
{
    Kelly_AttackStart(a, frames, value);
}

#include "../shared/blink.c"

void Kelly_PrePose(Actor *a)
{
}

/* After the pose: the mouth, which changes every 120 frames, the blink (a new one starts in 1 of 256 frames), the attack and the
 * ribbon. */
void Kelly_PostPose(Actor *a)
{
    u32 i;

    Kelly_Event(a, g_MatchTimer / 120 % 2 + 201);
    for (i = 0; i < g_FrameStep; i++) {
        if ((rand() & 0xFF) == 0 && g_PauseFlag == 0 && kelly_no_blink == 0)
            Kelly_Blink(a, BLINK_BOTH);
        else
            Kelly_Blink(a, BLINK_OFF);
    }
    Kelly_AttackUpdate(a);
    Kelly_RibbonUpdate(a);
}

/* When the overlay is loaded, and when the match starts again. The shapes of a hand start as its first one does. */
void Kelly_Setup(Actor *a)
{
    Node *nodes;

    if (a->costume == 0) {
        kelly_hand_a = 22;
        kelly_hand_a1 = 23;
        kelly_hand_a2 = 27;
        kelly_hand_a3 = 29;
        kelly_hand_b = 25;
        kelly_hand_b1 = 26;
        kelly_hand_b2 = 28;
        kelly_hand_b3 = 30;
        kelly_hand_a4 = 31;
        kelly_hand_a5 = 32;
        kelly_hair = 14;
        kelly_guard_1 = 8;
        kelly_guard_2 = 1;
        kelly_guard_3 = 0;
        kelly_hair_2 = 15;
        kelly_hair_3 = 16;
        kelly_hair_4 = 17;
        kelly_first_part = 33;
        kelly_part_a = 46;
        kelly_part_b = 48;
    } else {
        kelly_hand_a = 18;
        kelly_hand_a1 = 19;
        kelly_hand_a2 = 23;
        kelly_hand_a3 = 25;
        kelly_hand_b = 21;
        kelly_hand_b1 = 22;
        kelly_hand_b2 = 24;
        kelly_hand_b3 = 26;
        kelly_hand_a4 = 27;
        kelly_hand_a5 = 28;
        kelly_hair = 13;
        kelly_guard_1 = 8;
        kelly_guard_2 = 1;
        kelly_guard_3 = 0;
        kelly_hair_2 = 14;
        kelly_hair_3 = 15;
        kelly_hair_4 = 16;
        kelly_first_part = 29;
        kelly_part_a = 42;
        kelly_part_b = 44;
    }
    nodes = a->nodes;
    COPY_POSE(nodes, kelly_hand_a2, kelly_hand_a1);
    COPY_POSE(nodes, kelly_hand_b2, kelly_hand_b1);
    COPY_POSE(nodes, kelly_hand_a3, kelly_hand_a1);
    COPY_POSE(nodes, kelly_hand_b3, kelly_hand_b1);
    COPY_POSE(nodes, kelly_hand_a4, kelly_hand_a1);
    COPY_POSE(nodes, kelly_hand_a5, kelly_hand_a1);
    Kelly_Event(a, 0);
    Kelly_Blink(a, -1);
    Kelly_AttackReset();
    Kelly_RibbonOff(a);
}

/* what VecNormalize (matrix_normal.c) looks up; retail has it behind the other constants, ovl+0x0064 */
#include "../shared/inverse_sqrt.c"
