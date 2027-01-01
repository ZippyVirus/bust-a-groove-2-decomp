/*
 * shared/cage.c -- the attack that Comet and Sushi Boy have, word for word. It comes behind actors.c, and sprite_turned.c
 * and sprite_standing.c follow it. Types and numbers: cage.h.
 *
 * In plain words: sparkles rise from the attacker's hand and fly at the opponent, then six rings of a cage drop over it.
 * A hit shrinks the opponent and its companion into small hopping figures, and after a while they grow back. A miss lets
 * the rings fade. A counter bursts the sparkles and sends a new cage the other way.
 *
 * Each of the two slots goes through the states in cage_state_fn; `cage_frames` is how long the attack was asked to take.
 */

/* how high the middle of a dancer is */
#define CAGE_LIFT(a) ((a)->scale_a.vy * 2000 / 85)
/* x for a dancer of this size; 85 is the usual one */
#define CAGE_SIZED(a, x) ((a)->scale_base.vy * (x) / 85)
/* a dancer in this clip is out of the attack at once (Likely: it was hit by something else) */
#define CAGE_CLIP_OUT 93

#define STAGE_VIEW(m) \
    CompMatrix(&g_CameraView, &g_StageObject->matrix, &(m)); \
    SetRotMatrix(&(m)); \
    SetTransMatrix(&(m))

/* On every load, and when a match starts again. */
void OWN(AttackReset)(Actor *a)
{
    int i;

    OWN(GetActors)(a, cage_actor.pair);
    for (i = 0; i < CAGE_SPARKS; i++)
        cage_spark[i].life = 0;
    for (i = 0; i < CAGE_RINGS; i++)
        cage_ring[i].age = 0;
    memset(cage_bouncer, 0, sizeof(cage_bouncer));
    OWN(SparksOff)();
    OWN(ParticlesOff)();
    cage_stage_event = 0;
    cage_state[0] = cage_state[1] = cage_timer[0] = cage_timer[1] = cage_frames[0] = cage_frames[1] = 0;
    memset(cage_bouncer, 0, sizeof(cage_bouncer));
}

/* An attack starts, in the second slot if the first one is still busy. */
void OWN(AttackStart)(Actor *a, int frames, int value)
{
    OWN(GetActors)(a, cage_actor.pair);
    OWN(ParticlesOff)();
    if (ON_STAGE_11)
        Stage11_Event3C1C(1);
    if (cage_state[0] != CAGE_IDLE) {
        cage_frames[1] = frames;
        cage_state[1] = CAGE_RISE;
        cage_timer[1] = 0;
    } else {
        cage_frames[0] = frames;
        cage_state[0] = CAGE_RISE;
        cage_timer[0] = 0;
        cage_stage_event = 0;
        OWN(BouncersOn)();
    }
}

void OWN(AttackUpdate)(Actor *a)
{
    int i;

    OWN(FlashesDraw)();
    OWN(ParticlesDraw)();
    OWN(SparksDraw)();
    for (i = 0; i < CAGE_RINGS; i++)
        if (cage_ring[i].age != 0)
            OWN(RingDraw)(&cage_ring[i]);
    OWN(ParticlesMove)();
    OWN(SparksMove)();
    for (i = 0; i < 2; i++) {
        cage_state_fn[cage_state[i]](a, i);
        cage_timer[i] += g_FrameStep;
    }
    if (cage_stage_event == 1 && ON_STAGE_11)
        cage_stage_event ^= Stage11_Event3C78(1, 0, 0, 0);
}

int OWN(StateIdle)(Actor *a, int slot)
{
    return 1;
}

/* A sparkle rises from the attacker's hand in each frame. */
int OWN(StateRise)(Actor *a, int slot)
{
    SVECTOR at, speed;
    Node *hand = &cage_actor.pair[0]->nodes[CAGE_HAND];

    ApplyMatrixSV(&hand->world, &cage_rise, &at);
    at.vx += hand->world.t[0];
    at.vy += hand->world.t[1];
    at.vz += hand->world.t[2];
    Effect_DancerPoint(&at, &at, cage_actor.pair[0]->side);
    speed.vx = 0;
    speed.vy = -3;
    speed.vz = 0;
    OWN(ParticleAdd)(&at, &speed, (rand() & 15) * 8);
    if (cage_timer[slot] > cage_frames[slot] >> 1) {
        cage_state[slot]++;
        Sfx_Play(CAGE_SFX_RISE, -1, -1, -1);
    }
    return 1;
}

/* The sparkles go a quarter of the way to the opponent in each frame. Then the rings start above it, so fast that they are
 * down when the attack is judged, and the sparkles scatter. */
int OWN(StateFly)(Actor *a, int slot)
{
    SVECTOR to, at, turn;
    Particle *p;
    int i, step, gap;
    s16 up;

    for (p = cage_particle, i = 0; i < PARTICLES; i++, p++) {
        if (p->on) {
            to.vx = cage_actor.target[0]->pos.vx;
            to.vy = cage_actor.target[0]->pos.vy + CAGE_LIFT(cage_actor.target[0]);
            to.vz = cage_actor.target[0]->pos.vz;
            Effect_DancerPoint(&to, &to, cage_actor.target[0]->side);
            to.vx -= p->x;
            to.vy -= p->y;
            to.vz -= p->z;
            to.vx >>= 2;
            to.vy >>= 2;
            to.vz >>= 2;
            p->x += to.vx;
            p->y += to.vy;
            p->z += to.vz;
        }
    }
    if ((cage_frames[slot] >> 2) + (cage_frames[slot] >> 1) - cage_timer[slot] < 0) {
        at.vx = cage_actor.target[0]->pos.vx;
        at.vy = cage_actor.target[0]->spawn.vy + CAGE_LIFT(cage_actor.target[0]);
        at.vz = cage_actor.target[0]->pos.vz;
        Effect_DancerPoint(&at, &at, cage_actor.target[0]->side);
        step = CAGE_LIFT(cage_actor.target[0]);
        if (step < 2000)
            up = 2000 / (cage_frames[slot] >> 2);
        else
            up = step / (cage_frames[slot] >> 2);
        gap = 250;
        if (cage_actor.target[0]->scale_base.vy > 85)
            gap = CAGE_SIZED(cage_actor.target[0], 250);
        for (i = 0; i < CAGE_RINGS; i++) {
            at.vy += gap;
            turn.vx = (rand() & 0x1FF) - 0x100;
            turn.vy = 0;
            turn.vz = 0;
            cage_ring[i].step = -up;
            OWN(RingSpawn)(&cage_ring[i], &at, &turn, (rand() & 0xFF) + 300);
        }
        cage_state[slot]++;
        for (p = cage_particle, i = 0; i < PARTICLES; i++, p++) {
            if (p->on) {
                p->vx = (rand() & 0x3F) - 0x20;
                p->vy = -(rand() & 0xFF);
                p->vz = (rand() & 0x3F) - 0x20;
            }
        }
    }
    return 1;
}

/* The cage falls on the opponent. */
int OWN(StateDrop)(Actor *a, int slot)
{
    OWN(RingsUpdate)();
    /* the next state when the time is over: the sign bit of what is left */
    cage_state[slot] += (u32)((cage_frames[slot] >> 2) + ((cage_frames[slot] >> 2) + (cage_frames[slot] >> 1)) -
                              cage_timer[slot]) >> 31;
    return 1;
}

/* Was the opponent hit? 0 = no, 1 = yes, 2 = the attack was countered and comes back. */
int OWN(StateJudge)(Actor *a, int slot)
{
    if (g_MatchSide[cage_actor.target[0]->side].hit) {
        cage_state[slot] = CAGE_SHRINK;
        cage_timer[slot] = 0;
        OWN(BouncersInit)(slot);
        if (ON_STAGE_11 && cage_actor.target[0]->side != g_Stage11Side)
            cage_stage_event = 1;
        return 1;
    }
    if (g_MatchSide[a->side].attack_state == 2) {
        OWN(Burst)();
        cage_state[slot] = CAGE_COUNTER;
        cage_timer[slot] = 0;
        cage_frames[slot] = g_MatchSide[a->side].bar_timer;
        OWN(SwapActors)(cage_actor.pair);
        OWN(BouncersOn)();
        return 2;
    }
    cage_state[slot] = CAGE_MISS;
    cage_timer[slot] = 0;
    return 0;
}

/* Target and companion shrink. Then they are not drawn any more, and flashes fly from where they stood. */
int OWN(StateShrink)(Actor *a, int slot)
{
    int i, j, k, out;
    Bouncer *b;
    Actor *t;
    SVECTOR at;

    OWN(RingsUpdate)();
    out = 0;
    for (b = cage_bouncer, t = cage_actor.target[0], k = 0; k < 2; k++, t = cage_actor.target[k], b++) {
        if (b->on) {
            t->scale_c.vx -= 0x100;
            if (t->scale_c.vx < 0x10)
                t->scale_c.vx = 0x10;
            t->scale_c.vy -= 0x100;
            if (t->scale_c.vy < 0x10)
                t->scale_c.vy = 0x10;
            t->scale_c.vz -= 0x100;
            if (t->scale_c.vz < 0x10)
                t->scale_c.vz = 0x10;
            if (t->clip == CAGE_CLIP_OUT)
                out++;
        }
    }
    if (cage_timer[slot] > cage_frames[slot] >> 2 || out != 0) {
        cage_state[slot]++;
        if (out == 0)
            Sfx_Play(CAGE_SFX_SHRINK, -1, -1, -1);
        for (b = cage_bouncer, t = cage_actor.target[0], i = 0; i < 2; i++, t = cage_actor.target[i], b++) {
            if (b->on) {
                if (t->shown_b == 0) {
                    cage_timer[slot] = 0;
                    cage_state[slot] = CAGE_MISS;
                    break;
                }
                t->shown_b = 0;
                at.vx = t->pos.vx;
                at.vy = t->root.t[1];
                at.vz = t->pos.vz;
                Effect_DancerPoint(&at, &at, t->side);
                for (j = 0; j < 2; j++)
                    OWN(FlashAdd)(&at, (rand() & 31) - 16, rand() & 31, (rand() & 31) - 16);
            }
        }
    }
    return 1;
}

/* one frame of a small figure's hopping; the floor throws it back with a sixteenth of its speed */
#define HOP(b, t) \
    (b)->speed.vy -= 1 + CAGE_SIZED(t, 1); \
    (b)->pos.vx += (b)->speed.vx; \
    (b)->pos.vy += (b)->speed.vy; \
    (b)->pos.vz += (b)->speed.vz; \
    if ((b)->pos.vy <= 0) { \
        (b)->pos.vy = 0; \
        (b)->speed.vy = -(b)->speed.vy >> 4; \
    } \
    if ((t)->clip == CAGE_CLIP_OUT) \
        out++

int OWN(StateHop)(Actor *a, int slot)
{
    int i, out;
    Bouncer *b;
    Actor *t;

    OWN(RingsUpdate)();
    for (b = cage_bouncer, t = cage_actor.target[0], out = 0, i = 0; i < 2; i++, t = cage_actor.target[i], b++) {
        if (b->on) {
            HOP(b, t);
        }
    }
    OWN(BouncersDraw)(slot);
    if (cage_timer[slot] > cage_frames[slot] * 2 + (cage_frames[slot] >> 2) || out != 0) {
        cage_state[slot]++;
        cage_timer[slot] = cage_frames[slot] * 2 + (cage_frames[slot] >> 2);
    }
    return 1;
}

/* The end of the hopping: the figures change, glow or throw sparks. Then target and companion are drawn again, small. */
int OWN(StateHopGlow)(Actor *a, int slot)
{
    int i, j, out;
    Bouncer *b;
    Actor *t;
    SVECTOR p, at;

    OWN(RingsUpdate)();
    for (b = cage_bouncer, t = cage_actor.target[0], out = 0, i = 0; i < 2; i++, t = cage_actor.target[i], b++) {
        if (b->on) {
            if (((cage_frames[slot] >> 2) + cage_frames[slot]) * 2 - cage_timer[slot] <
                cage_frame_until[b->kind][b->frame])
                b->frame++;
            HOP(b, t);
        }
    }
    OWN(BouncersDraw)(slot);
    if (cage_timer[slot] > ((cage_frames[slot] >> 2) + cage_frames[slot]) * 2 || out != 0) {
        cage_state[slot]++;
        cage_timer[slot] = ((cage_frames[slot] >> 2) + cage_frames[slot]) * 2;
        for (b = cage_bouncer, t = cage_actor.target[0], i = 0; i < 2; i++, b++, t = cage_actor.target[i]) {
            if (b->on) {
                VECTOR *size = &t->scale_c;

                t->shown_b = 1;
                size->vx = 0x10;
                size->vy = 0x10;
                size->vz = 0x10;
                if (t->clip != CAGE_CLIP_OUT) {
                    at.vx = t->pos.vx;
                    at.vy = t->root.t[1];
                    at.vz = t->pos.vz;
                    Effect_DancerPoint(&at, &p, t->side);
                    for (j = 0; j < 4; j++)
                        OWN(FlashAdd)(&p, (rand() & 31) - 16, rand() & 31, (rand() & 31) - 16);
                }
            }
        }
        if (out == 0)
            Sfx_Play(CAGE_SFX_SHRINK, -1, -1, -1);
    }
    return 1;
}

/* They grow back to their own size. */
int OWN(StateGrow)(Actor *a, int slot)
{
    int i, done = 0, all = 0, out;
    Bouncer *b;
    Actor *t;

    OWN(RingsUpdate)();
    out = 0;
    for (b = cage_bouncer, t = cage_actor.target[0], i = 0; i < 2; i++, t = cage_actor.target[i], b++) {
        if (b->on) {
            VECTOR *size = &cage_actor.target[i]->scale_c;

            if (size->vx < 0x1000)
                size->vx += 0x100;
            if (size->vy < 0x1000)
                size->vy += 0x100;
            if (size->vz < 0x1000)
                size->vz += 0x100;
            if (t->clip == CAGE_CLIP_OUT)
                out++;
            if (size->vx >= 0x1000 && size->vy >= 0x1000 && size->vz >= 0x1000) {
                size->vx = size->vy = size->vz = 0x1000;
                done++;
            }
            all++;
        }
    }
    if (all == done || out != 0) {
        for (b = cage_bouncer, t = cage_actor.target[0], i = 0; i < 2; i++, t = cage_actor.target[i], b++) {
            if (b->on) {
                VECTOR *size = &t->scale_c;

                size->vx = 0x1000;
                size->vy = 0x1000;
                size->vz = 0x1000;
            }
        }
        cage_state[slot]++;
        cage_timer[slot] = 0;
    }
    return 1;
}

/* The rings fade. The time runs twice as fast here. */
int OWN(StateRest)(Actor *a, int slot)
{
    OWN(RingsUpdate)();
    cage_timer[slot] += g_FrameStep;
    if (cage_timer[slot] > (cage_frames[slot] >> 1) +
                               ((cage_frames[slot] >> 2) + ((cage_frames[slot] >> 2) + cage_frames[slot]) * 2)) {
        cage_state[slot] = CAGE_IDLE;
        cage_timer[slot] = 0;
    }
    return 1;
}

/* The rings of a missed attack finish on the floor. */
int OWN(StateMiss)(Actor *a, int slot)
{
    OWN(RingsUpdate)();
    if (cage_frames[slot] - cage_timer[slot] < 0)
        cage_state[slot] = CAGE_REST;
    return 1;
}

/* The old cage lies flat around the one who countered; then a new one starts above the new target. */
int OWN(StateCounter)(Actor *a, int slot)
{
    SVECTOR at, turn;
    int i, step;
    s16 up;

    OWN(RingsLand)();
    if (cage_timer[slot] > (cage_frames[slot] >> 2) + (cage_frames[slot] >> 1)) {
        at.vx = cage_actor.target[0]->pos.vx;
        at.vy = cage_actor.target[0]->pos.vy + CAGE_LIFT(cage_actor.target[0]);
        at.vz = cage_actor.target[0]->pos.vz;
        Effect_DancerPoint(&at, &at, cage_actor.target[0]->side);
        step = CAGE_LIFT(cage_actor.target[0]);
        if (step < 2000)
            up = 2000 / (cage_frames[slot] >> 2) + 1;
        else
            up = step / (cage_frames[slot] >> 2) + 1;
        for (i = 0; i < CAGE_RINGS; i++) {
            at.vy += 250;
            turn.vx = (rand() & 0x1FF) - 0x100;
            turn.vy = 0;
            turn.vz = 0;
            cage_ring[i].step = -up;
            OWN(RingSpawn)(&cage_ring[i], &at, &turn, (rand() & 0xFF) + 300);
        }
        cage_state[slot] = CAGE_FLY;
        Sfx_Play(CAGE_SFX_RISE, -1, -1, -1);
    }
    return 1;
}

/* Who can become a small figure: who is there and active, and Pander (id 6) always. */
int OWN(BouncersOn)(void)
{
    int i;
    Bouncer *b;
    Actor *t;

    for (b = cage_bouncer, t = cage_actor.target[0], i = 0; i < 2; i++, t = cage_actor.target[i], b++) {
        b->on = 0;
        if (t != 0 && (t->active || t->id == 6))
            b->on = 1;
    }
    return 1;
}

/* A counter: all sparkles burst from the target. */
int OWN(Burst)(void)
{
    SVECTOR at, speed, to;
    Particle *p;
    int i;

    OWN(ParticlesOff)();
    at.vx = cage_actor.target[0]->pos.vx;
    at.vy = cage_actor.target[0]->pos.vy;
    at.vz = cage_actor.target[0]->pos.vz;
    Effect_DancerPoint(&at, &at, cage_actor.target[0]->side);
    for (i = 0; i < PARTICLES; i++) {
        speed.vx = (rand() & 31) - 16;
        speed.vy = rand() & 15;
        speed.vz = (rand() & 31) - 16;
        p = OWN(ParticleAdd)(&at, &speed, (rand() & 15) * 8);
        to.vx = cage_actor.target[0]->spawn.vx;
        to.vy = cage_actor.target[0]->spawn.vy + CAGE_LIFT(cage_actor.target[0]);
        to.vz = cage_actor.target[0]->spawn.vz;
        Effect_DancerPoint(&to, &to, cage_actor.target[0]->side);
        p->to_x = to.vx;
        p->to_y = to.vy;
        p->to_z = to.vz;
    }
    return 1;
}

int OWN(BouncersInit)(int slot)
{
    int i;
    Bouncer *b;
    Actor *t;

    for (b = cage_bouncer, t = cage_actor.target[0], i = 0; i < 2; i++, t = cage_actor.target[i], b++) {
        SVECTOR *speed = &b->speed;

        if (b->on) {
            b->pos.vx = t->pos.vx;
            b->pos.vy = t->pos.vy;
            b->pos.vz = t->pos.vz;
            speed->vx = 0;
            speed->vy = CAGE_SIZED(t, -96);
            speed->vz = 0;
            b->kind = rand() % 4;
            b->frame = 0;
        }
    }
    return 1;
}

int OWN(BouncersDraw)(int slot)
{
    int i, kind, frame;
    Bouncer *b;
    Actor *t;
    MATRIX m;
    SVECTOR at;

    for (b = cage_bouncer, t = cage_actor.target[0], i = 0; i < 2; i++, b++, t = cage_actor.target[i]) {
        if (b->on && t->active && t->clip != CAGE_CLIP_OUT) {
            Effect_DancerPoint(&b->pos, &at, t->side);
            STAGE_VIEW(m);
            if (t->root.t[1] > 0)
                at.vy += t->root.t[1];
            kind = b->kind;
            frame = b->frame;
            OWN(SpriteStanding)(128, 128, 128, &at, CAGE_TEX.u + cage_cell[kind][frame][0],
                                CAGE_TEX.v + cage_cell[kind][frame][1], CAGE_TEX.clut + 64 + kind * 64,
                                cage_cell[kind][frame][2], cage_cell[kind][frame][3], CAGE_TEX.tpage,
                                (t->scale_b.vy >> 6) * t->scale_base.vy / 85, 0, g_OrderingTable);
            if (cage_state[slot] == CAGE_HOP_GLOW) {
                if (b->kind == 2)
                    OWN(GlowDraw)(&at, t, slot);
                if (b->kind == 1 && b->frame != 0) {
                    OWN(SparkAdd)(&at);
                    OWN(SparkAdd)(&at);
                    OWN(SparkAdd)(&at);
                }
            }
        }
    }
    return 1;
}

/* Three flames in a row over a small figure; they rise and fade. */
int OWN(GlowDraw)(SVECTOR *at, Actor *t, int slot)
{
    SVECTOR p;
    int i, cell, start, time = cage_timer[slot], end;
    u8 level;

    p.vx = at->vx + CAGE_SIZED(t, -50);
    start = cage_frames[slot] * 2 + (cage_frames[slot] >> 2);
    p.vy = at->vy + ((time - start) * 8 + 100) * t->scale_base.vy / 85;
    cell = ((time - start) >> 2) & 7;
    p.vz = at->vz;
    end = (cage_frames[slot] >> 2) + start;
    level = 0;
    if (time < end)
        level = (end - time) * 128 / (end - start);
    for (i = 0; i < 3; i++) {
        OWN(SpriteStanding)(level, level, level, &p, CAGE_TEX.u + 168 + cell * 8, CAGE_TEX.v,
                            CAGE_TEX.clut + 512, 8, 32, CAGE_TEX.tpage, CAGE_SIZED(t, 48), 2, g_OrderingTable);
        p.vx += CAGE_SIZED(t, 50);
    }
    return 1;
}

/* ---- sparkles ---- */

int OWN(ParticlesOff)(void)
{
    int i;
    Particle *p;

    for (p = cage_particle, i = 0; i < PARTICLES; i++, p++)
        p->on = 0;
    return 1;
}

Particle *OWN(ParticleAdd)(SVECTOR *at, SVECTOR *speed, s8 phase)
{
    int i;
    Particle *p;

    for (p = cage_particle, i = 0; i < PARTICLES && p->on; i++, p++)
        ;
    if (i == PARTICLES)
        return 0;
    p->on = 1;
    p->x = at->vx;
    p->y = at->vy;
    p->z = at->vz;
    p->vx = speed->vx;
    p->vy = speed->vy;
    p->vz = speed->vz;
    p->phase = phase;
    return p;
}

int OWN(ParticlesMove)(void)
{
    int i;
    Particle *p;

    for (p = cage_particle, i = 0; i < PARTICLES; i++, p++) {
        if (p->on) {
            p->vy--;
            p->x += p->vx;
            p->y += p->vy;
            p->z += p->vz;
            if (p->y < 0)
                p->on = 0;
        }
    }
    return 1;
}

int OWN(ParticlesDraw)(void)
{
    SVECTOR at[PARTICLES], *q;         /* pad: the size */
    MATRIX m;
    int i, count = 0;
    Particle *p;

    for (p = cage_particle, q = at, i = 0; i < PARTICLES; i++, p++) {
        if (p->on) {
            p->phase += 8;
            q->vx = p->x;
            q->vy = p->y;
            q->vz = p->z;
            q->pad = 32;
            count++;
            if (p->phase == 128) {
                p->phase = 0;
                q->pad = 128;
                q->vy += 90;
                q->vx -= 100;
            }
            q++;
        }
    }
    STAGE_VIEW(m);
    for (q = at, i = 0; i < count; i++, q++)
        Sprite3D_DrawFT4(128, 128, 128, q, CAGE_TEX.u, CAGE_TEX.v, CAGE_TEX.clut, 32, 32, CAGE_TEX.tpage, q->pad, 2,
                         g_OrderingTable);
    return 1;
}

/* ---- the cage's rings ---- */

/* They fall, and on the target's floor they spread and get flat, for 32 frames. */
int OWN(RingsUpdate)(void)
{
    int i, x, y, z;
    Ring *r;
    VECTOR size;

    for (r = cage_ring, i = 0; i < CAGE_RINGS; i++, r++) {
        if (r->age != 0) {
            r->m.t[1] += r->step * 2;
            if (r->m.t[1] < cage_actor.target[0]->draw.t[1] - g_StageObject->matrix.t[1]) {
                COPY_ROTATION(&r->m, &g_IdentityMatrix);
                x = cage_spread[0] * r->age + 0x1000;
                y = cage_spread[1] * r->age + 0x1000;
                z = cage_spread[2] * r->age + 0x1000;
                r->m.t[1] = cage_actor.target[0]->draw.t[1] - g_StageObject->matrix.t[1];
                size.vx = x;
                size.vy = y;
                size.vz = z;
                ScaleMatrix(&r->m, &size);
                r->age += g_FrameStep;
                if (r->age >= 32)
                    r->age = 0;
            }
            RotMatrixY(0x100, &r->m);
        }
    }
    return 1;
}

/* After a counter: they stop on the floor of who countered and get smaller. */
int OWN(RingsLand)(void)
{
    int i;
    Ring *r;
    VECTOR size;
    s32 shrink[3];

    shrink[0] = shrink[2] = CAGE_SIZED(cage_actor.pair[0], -64);
    shrink[1] = -128;
    for (r = cage_ring, i = 0; i < CAGE_RINGS; i++, r++) {
        if (r->age != 0) {
            r->m.t[1] += r->step * 2;
            if (r->m.t[1] < cage_actor.pair[0]->draw.t[1] - g_StageObject->matrix.t[1]) {
                r->step = 0;
                r->m.t[1] = cage_actor.pair[0]->draw.t[1] - g_StageObject->matrix.t[1];
                COPY_ROTATION(&r->m, &g_IdentityMatrix);
                size.vx = shrink[0] * r->age + 0x1000;
                size.vy = shrink[1] * r->age + 0x1000;
                size.vz = shrink[2] * r->age + 0x1000;
                ScaleMatrix(&r->m, &size);
                r->age += g_FrameStep;
            }
            RotMatrixY(0x100, &r->m);
        }
    }
    return 1;
}

/* ---- flashes and sparks (both in cage_spark) ---- */

/* Retail looks for a free record without an end, and only then asks whether it is one of the sixteen. */
int OWN(FlashAdd)(SVECTOR *at, s8 vx, s8 vy, s8 vz)
{
    int i;
    CageSpark *s;

    for (s = cage_spark, i = 0; s->life != 0; i++, s++)
        ;
    if (i >= CAGE_SPARKS)
        return 0;
    s->x = at->vx;
    s->y = at->vy;
    s->z = at->vz;
    s->life = 16;
    s->vx = vx;
    s->vy = vy;
    s->vz = vz;
    return 1;
}

#define FLASH_CELL cage_flash_cell[16 - s->life]

int OWN(FlashesDraw)(void)
{
    int i;
    CageSpark *s = cage_spark;
    MATRIX m;
    SVECTOR at;

    STAGE_VIEW(m);
    for (i = 0; i < CAGE_SPARKS; i++, s++) {
        if (s->life > 0 && s->life <= 16) {
            at.vx = s->x;
            at.vy = s->y;
            at.vz = s->z;
            Sprite3D_DrawFT4(128, 128, 128, &at, g_EffectSheets[0].u + FLASH_CELL[0], g_EffectSheets[0].v + FLASH_CELL[1],
                             g_EffectSheets[3].clut + 0x2C0, FLASH_CELL[2], FLASH_CELL[3], g_EffectSheets[0].tpage, 128, 2,
                             g_OrderingTable);
            s->life -= g_FrameCount & 1;
            s->x += s->vx;
            s->y += s->vy;
            s->z += s->vz;
        }
    }
    return 1;
}

/* A ring of eight points, `size` from the middle, and the same above it. */
int OWN(RingSpawn)(Ring *ring, SVECTOR *at, SVECTOR *turn, int size)
{
    SVECTOR v;
    MATRIX m, *to;
    s32 flag;
    int i, height = 250;

    ring->age = 1;
    if (cage_actor.target[0]->scale_base.vy > 85) {
        height = CAGE_SIZED(cage_actor.target[0], 250);
        size = size * cage_actor.target[0]->scale_base.vy / 85;
    }
    v.vx = 0;
    v.vy = 0;
    v.vz = size;
    m = g_IdentityMatrix;
    RotMatrixY(0x200, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    for (i = 0; i < RING_POINTS; i++) {
        SVECTOR *low = &ring->point[0][i], *up = &ring->point[1][i];

        *low = v;
        up->vx = low->vx;
        up->vy = low->vy + height;
        up->vz = low->vz;
        RotTransSV(&v, &v, &flag);
    }
    to = &ring->m;
    to->t[0] = at->vx;
    to->t[1] = at->vy;
    to->t[2] = at->vz;
    RotMatrix(turn, to);
    return 1;
}

/* the piece of a ring between its points i and j */
#define RING_PIECE(i, j) \
    poly = (*(POLY_FT4 **)&g_PrimNext)++; \
    SetPolyFT4(poly); \
    SetSemiTrans(poly, 1); \
    setRGB0(poly, 128, 128, 128); \
    setUV4(poly, CAGE_TEX.u + 32, CAGE_TEX.v, CAGE_TEX.u + 56, CAGE_TEX.v, CAGE_TEX.u + 32, CAGE_TEX.v + 64, \
           CAGE_TEX.u + 56, CAGE_TEX.v + 64); \
    poly->clut = CAGE_TEX.clut; \
    poly->tpage = CAGE_TEX.tpage |= 0x20; \
    setXY4(poly, screen[0][i].vx, screen[0][i].vy, screen[1][i].vx, screen[1][i].vy, screen[0][j].vx, screen[0][j].vy, \
           screen[1][j].vx, screen[1][j].vy)

int OWN(RingDraw)(Ring *ring)
{
    MATRIX m;
    DVECTOR screen[2][RING_POINTS];
    s32 depth[RING_POINTS];            /* of the upper edge: it is written last */
    MATRIX stage;
    s32 p, flag;
    int i, j;
    POLY_FT4 *poly;

    CompMatrix(&g_CameraView, &g_StageObject->matrix, &stage);
    CompMatrix(&stage, &ring->m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    for (i = 0; i < 2; i++)
        for (j = 0; j < RING_POINTS; j++)
            depth[j] = RotTransPers(&ring->point[i][j], &screen[i][j], &p, &flag);
    for (i = 0; i < RING_POINTS - 1; i++) {
        if (((depth[i] + depth[i + 1]) >> 1) - 0x60 <= 0x1000u) {
            RING_PIECE(i, i + 1);
            addPrim(g_OrderingTable + ((depth[i] + depth[i + 1]) >> 1) - 0x60, poly);
        }
    }
    RING_PIECE(i, 0);
    addPrim(g_OrderingTable + ((depth[i] + depth[0]) >> 1) - 0x60, poly);
    return 1;
}

int OWN(SparksOff)(void)
{
    int i;

    for (i = 0; i < CAGE_SPARKS; i++)
        cage_spark[i].life = 0;
    return 1;
}

int OWN(SparkAdd)(SVECTOR *at)
{
    int i;
    CageSpark *s;

    for (s = cage_spark, i = 0; i < CAGE_SPARKS && s->life; i++, s++)
        ;
    if (i == CAGE_SPARKS)
        return 0;
    s->life = SPARK_BOUNCES;
    s->x = at->vx;
    s->y = at->vy;
    s->z = at->vz;
    s->vx = ((rand() & 0x3F) - 0x20) * cage_actor.target[0]->scale_base.vy / 85;
    s->vy = (rand() & 0x7F) * cage_actor.target[0]->scale_base.vy / 85;
    s->vz = ((rand() & 0x3F) - 0x20) * cage_actor.target[0]->scale_base.vy / 85;
    s->angle = rand();
    return 1;
}

/* They turn while they rise. The floor throws them back with half their speed until they are too slow. */
int OWN(SparksMove)(void)
{
    int i;
    CageSpark *s;

    for (s = cage_spark, i = 0; i < CAGE_SPARKS; i++, s++) {
        if (s->life == SPARK_BOUNCES) {
            s->vy += CAGE_SIZED(cage_actor.target[0], -8);
            s->x += s->vx;
            s->y += s->vy;
            s->z += s->vz;
            if (s->vy > 0)
                s->angle += 0x400;
            if (ON_STAGE_11) {
                if (s->y < g_DancerObjects[g_Stage11Side][0]->draw.t[1]) {
                    s->y = g_DancerObjects[g_Stage11Side][0]->draw.t[1];
                    s->vy = -(s->vy >> 1);
                    if (s->vy < 4)
                        s->life = 0;
                }
            } else {
                if (s->y < 0) {
                    s->y = 0;
                    s->vy = -(s->vy >> 1);
                    if (s->vy < 4)
                        s->life = 0;
                }
            }
        }
    }
    return 1;
}

int OWN(SparksDraw)(void)
{
    int i;
    CageSpark *s;
    SVECTOR at;
    MATRIX m;

    STAGE_VIEW(m);
    for (s = cage_spark, i = 0; i < CAGE_SPARKS; i++, s++) {
        if (s->life == SPARK_BOUNCES) {
            at.vx = s->x;
            at.vy = s->y;
            at.vz = s->z;
            /* the angle's two low bits choose the colour */
            OWN(SpriteTurned)(128, 128, 128, &at, CAGE_TEX.u, CAGE_TEX.v + 32, CAGE_TEX.clut + 320 + (s->angle & 3) * 64,
                              24, 24, CAGE_TEX.tpage, CAGE_SIZED(cage_actor.target[0], 50), (s->angle & 0xFFFC) >> 2, 0,
                              g_OrderingTable);
        }
    }
    return 1;
}
