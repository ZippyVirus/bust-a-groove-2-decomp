/*
 * shared/ufo.c -- the attack of Capoeira and of Chichi and Sally: a flying saucer shrinks the opponent. Both overlays have
 * these 16 routines, the same instructions in the same order but for one pair. How shared files work:
 * decomp/character_overlays/HOW_TO_ADD.md.
 *
 * The saucer (the third model of the character's package) comes in on a circle round the target and draws ten plates
 * behind it. Over the target it lets down a beam, which swings. A hit makes the target small; the saucer flies off, and the
 * target grows again. A counter sends the saucer over the attacker instead.
 *
 * The including file has to define, besides OWN(): UFO_SFX(n), a sound of the character's bank; BEAM_TEX, the texture
 * record of the beam; and SET_WHOLE(scale), which sets width and height to 1.0: the only place where the two overlays
 * differ, in the order of two stores. Its header declares the variables (ufo.h has their types).
 */

#define SET3(v, x) ((v).vx = (x), (v).vy = (x), (v).vz = (x))
#define COPY3(v, w) ((v).vx = (w).vx, (v).vy = (w).vy, (v).vz = (w).vz)
#define ADD3(v, d) ((v).vx += (d), (v).vy += (d), (v).vz += (d))
#define SUB3(v, d) ((v).vx -= (d), (v).vy -= (d), (v).vz -= (d))

/* On stage 11 the dancer on the giant's side is the small one. */
#define FAR_SIDE(a) (ON_STAGE_11 && ((a)->side ^ 1) != g_Stage11Side)

#define STOP_HUM() \
    if (g_SfxSlots[ufo_hum][0] != 0xFFFF && g_SfxSlots[ufo_hum][3] == UFO_SFX(9)) \
        Sfx_StopVoice(ufo_hum)

void OWN(AttackReset)(void)
{
    ufo_attack.hold = 0;
    ufo_attack.hold_frames = 0;
    ufo_attack.wait = 0;
    ufo_attack.shrunk = 0;
    ufo_attack.swing = 0;
    ufo_attack.swing_step = 0;
    ufo_attack.state = UFO_WAITS;
    ufo_missed = 0;
    ufo_power = 0;
    ufo_on = 0;
    ufo_hum = 0;
    ufo_judged = 0;
}

/* The attack is launched: `frames` until it is judged. Who was small gets its own size back first. */
void OWN(AttackStart)(Actor *a, u32 frames, int value)
{
    Actor *c;
    int head;

    if (a->shrinks < 2) {
        head = a->head;
        SET3(a->nodes[head].bind.scale, 0x1000);
        SET3(a->scale_b, 0x1000);
        c = g_DancerObjects[a->side][1];
        if (c != 0) {
            head = c->head;
            SET3(c->nodes[head].bind.scale, 0x1000);
            SET3(c->scale_b, 0x1000);
        }
    }
    OWN(GetActors)(a, attack_actors);
    ufo_attack.frames = frames / 4 * 2;
    ufo_attack.left = ufo_attack.frames;
    ufo_attack.hold_frames = 0;
    ufo_attack.wait = 0;
    ufo_attack.shrunk = 0;
    ufo_attack.state = UFO_WAITS;
    ufo_missed = 0;
    ufo_power = 0;
    OWN(UfoArrive)(a);
    ufo_on = 1;
    ufo_judged = 0;
    if (ON_STAGE_11) {
        Stage11_Event3C1C(4);
        stage_told = 0;
    }
}

void OWN(AttackUpdate)(Actor *a)
{
    if (ufo_on == 0)
        return;
    if (g_JudgeTick == 1)
        OWN(AttackJudge)(a);
    OWN(UfoUpdate)(attack_actors[0]);
}

/* One frame of the attack: what the saucer does now, and how the target shrinks and grows. */
void OWN(UfoUpdate)(Actor *a)
{
    VECTOR big = {0x3800, 0x3800, 0x3800};
    SVECTOR at;
    VECTOR unused;
    Actor *opp, *c;
    Node *n;
    int head;

    ufo_view = g_CameraView;
    CompMatrix(&ufo_view, &attack_actors[2]->draw, &ufo_view);
    SetRotMatrix(&ufo_view);
    SetTransMatrix(&ufo_view);
    opp = g_DancerObjects[a->side ^ 1][0];
    head = opp->head;
    switch (ufo_attack.state) {
    case UFO_RETURNS:
        OWN(UfoArrive)(a);
        ufo_attack.state = UFO_WAITS;
        break;
    case UFO_WAITS:
        ufo_attack.wait -= g_FrameStep;
        if (ufo_attack.wait <= 0)
            ufo_attack.state = UFO_COMES;
        break;
    case UFO_COMES:
        OWN(UfoCircleIn)(a);
        break;
    case UFO_BEAM:
        OWN(BeamUpdate)(a);
        break;
    case UFO_SHRINKS:
        if (ufo_missed == 0) {
            ufo_attack.shrunk = 1;
            ufo_attack.hold = ufo_attack.hold_frames;
            switch (opp->id) {
            case 16:
                SET3(opp->scale_b, 0x800);
                opp->root.t[1] = opp->root.t[1] / 3 * 2;
                if (opp->id != 11)
                    COPY3(opp->nodes[head].bind.scale, big);
                break;
            case 17:
                SET3(opp->scale_b, 0x800);
                COPY3(opp->nodes[11].bind.scale, big);
                break;
            case 14:
                opp->scale_b.vy = 0x1280;
                opp->scale_b.vx = 0xE00;
                c = g_DancerObjects[a->side ^ 1][1];
                if (c != 0) {
                    c->scale_b.vy = 0xD80;
                    c->root.t[1] += 10;
                }
                opp->root.t[1] -= 10;
                break;
            case 13:
                opp->nodes[4].bind.scale.vx = big.vx / 2;
                opp->nodes[4].bind.scale.vy = big.vy / 2;
                opp->nodes[4].bind.scale.vz = big.vz / 2;
                break;
            case 6:
                SET3(opp->scale_b, 0x800);
                COPY3(opp->nodes[head].bind.scale, big);
                if (g_DancerObjects[a->side ^ 1][1] != 0) {
                    c = g_DancerObjects[a->side ^ 1][1];
                    SET3(c->scale_b, 0x2000);
                }
                break;
            default:
                SET3(opp->scale_b, 0x800);
                if (opp->id != 11) {
                    COPY3(opp->nodes[head].bind.scale, big);
                } else {
                    COPY3(opp->nodes[13].bind.scale, big);
                    COPY3(opp->nodes[24].bind.scale, big);
                }
                if (g_DancerObjects[a->side ^ 1][1] != 0) {
                    c = g_DancerObjects[a->side ^ 1][1];
                    head = c->head;
                    SET3(c->scale_b, 0x800);
                    COPY3(c->nodes[head].bind.scale, big);
                }
                break;
            }
        }
        ufo_attack.state = UFO_LEAVES;
        break;
    case UFO_LEAVES:
        OWN(UfoCircleOut)(a);
        break;
    case UFO_HOLDS:
        ufo_attack.hold -= g_FrameStep;
        if (ufo_attack.hold <= 0)
            ufo_attack.state = UFO_GROWS;
        break;
    case UFO_GROWS:
        if (opp->shrinks < 2) {
            switch (opp->id) {
            case 17:
                if (opp->nodes[11].bind.scale.vx > 0x1000) {
                    SUB3(opp->nodes[11].bind.scale, g_FrameStep * 0x100);
                } else if (opp->scale_b.vx < 0x1000) {
                    ADD3(opp->scale_b, g_FrameStep * 0x100);
                } else {
                    SET3(opp->nodes[11].bind.scale, 0x1000);
                    SET3(opp->scale_b, 0x1000);
                    ufo_on = 0;
                }
                break;
            case 14:
                if (opp->scale_b.vy > 0x1000) {
                    opp->scale_b.vy -= g_FrameStep * 16;
                } else {
                    SET_WHOLE(opp->scale_b);
                    ufo_on = 0;
                }
                if (g_DancerObjects[a->side ^ 1][1] != 0) {
                    c = g_DancerObjects[a->side ^ 1][1];
                    if (c->scale_b.vy < 0x1000)
                        c->scale_b.vy += g_FrameStep * 16;
                    else
                        c->scale_b.vy = 0x1000;
                }
                break;
            case 13:
                if (opp->nodes[4].bind.scale.vx > 0x1000) {
                    SUB3(opp->nodes[4].bind.scale, g_FrameStep * 0x100);
                } else {
                    SET3(opp->nodes[4].bind.scale, 0x1000);
                    ufo_on = 0;
                }
                break;
            case 6:
                if (opp->nodes[head].bind.scale.vx > 0x1000) {
                    SUB3(opp->nodes[head].bind.scale, g_FrameStep * 0x100);
                } else if (opp->scale_b.vx < 0x1000) {
                    ADD3(opp->scale_b, g_FrameStep * 0x100);
                } else {
                    SET3(opp->nodes[head].bind.scale, 0x1000);
                    SET3(opp->scale_b, 0x1000);
                    ufo_on = 0;
                }
                if (g_DancerObjects[a->side ^ 1][1] != 0) {
                    c = g_DancerObjects[a->side ^ 1][1];
                    if (c->scale_b.vy > 0x1000)
                        SUB3(c->scale_b, g_FrameStep * 0x80);
                    else
                        c->scale_b.vy = 0x1000;
                }
                break;
            default:
                if (opp->nodes[head].bind.scale.vx > 0x1000) {
                    if (opp->id != 11) {
                        SUB3(opp->nodes[head].bind.scale, g_FrameStep * 0x100);
                    } else {
                        SUB3(opp->nodes[13].bind.scale, g_FrameStep * 0x100);
                        SUB3(opp->nodes[24].bind.scale, g_FrameStep * 0x100);
                    }
                } else if (opp->scale_b.vx < 0x1000) {
                    ADD3(opp->scale_b, g_FrameStep * 0x100);
                } else {
                    SET3(opp->nodes[head].bind.scale, 0x1000);
                    SET3(opp->scale_b, 0x1000);
                    ufo_on = 0;
                }
                c = g_DancerObjects[a->side ^ 1][1];
                if (c != 0) {
                    if (c->nodes[head].bind.scale.vx > 0x1000) {
                        SUB3(c->nodes[head].bind.scale, g_FrameStep * 0x100);
                    } else if (c->scale_b.vx < 0x1000) {
                        ADD3(c->scale_b, g_FrameStep * 0x100);
                    } else {
                        SET3(c->nodes[head].bind.scale, 0x1000);
                        SET3(c->scale_b, 0x1000);
                    }
                }
                break;
            }
        } else {
            ufo_on = 0;
        }
        break;
    }
    OWN(UfoDraw)(a);
    memset(&at, 0, sizeof(at));
    memset(&unused, 0, sizeof(unused));
    if (FAR_SIDE(a) && ufo_missed == 0 && ufo_attack.state >= UFO_SHRINKS && stage_told == 0)
        stage_told = Stage11_Event3C78(4, &at, &unused, 7);
}

/* The bar is judged: a hit or a miss. After a counter the attack starts again, the other way round. */
void OWN(AttackJudge)(Actor *a)
{
    if (ufo_judged != 0)
        return;
    if (g_MatchSide[attack_actors[2]->side].hit != 1) {
        ufo_missed = 1;
    } else {
        Sfx_Play(UFO_SFX(10), -1, -1, -1);
        ufo_missed = 0;
        g_DancerObjects[attack_actors[2]->side][0]->shrinks++;
    }
    if (ufo_power < g_MatchSide[a->side].attack_power) {
        if (g_MatchSide[a->side].attack_state == 2) {
            ufo_attack.frames = g_MatchSide[a->side].bar_timer / 4 * 2;
            ufo_attack.left = g_MatchSide[a->side].bar_timer / 4 * 2;
            if (ufo_attack.frames <= 0)
                ufo_attack.frames = 1;
            if (ufo_attack.left <= 0)
                ufo_attack.left = 1;
            OWN(SwapActors)(attack_actors);
            ufo_missed = 0;
            ufo_attack.state = UFO_RETURNS;
        }
        ufo_power = g_MatchSide[a->side].attack_power;
    }
    ufo_judged = 1;
}

/* ---- the beam ---- */

void OWN(BeamReset)(void)
{
    SVECTOR zero;
    SVECTOR *at = &zero;

    memset(at, 0, sizeof(zero));
    OWN(ChainInit)(beam, at, BEAM_LINKS);
    ufo_attack.swing = 0;
    ufo_attack.swing_step = 0x2000 / ufo_attack.left;
}

/* One frame of the beam: its end swings on a circle of 500, two turns in all, and the links follow. */
void OWN(BeamUpdate)(Actor *a)
{
    SVECTOR from, to;
    s16 i;

    from.vx = ufo.pos.vx;
    from.vy = ufo.pos.vy;
    from.vz = ufo.pos.vz;
    to.vx = ufo.pos.vx + (s16)(g_SinTable[ufo_attack.swing & 0xFFF] * 125 >> 10);
    to.vy = 0;
    to.vz = ufo.pos.vz + (s16)(g_SinTable[(ufo_attack.swing & 0xFFF) + 0x400] * 125 >> 10);
    OWN(ChainFollow)(&to, beam);
    beam_point[0].vx = ufo.pos.vx;
    beam_point[0].vy = ufo.pos.vy;
    beam_point[0].vz = ufo.pos.vz;
    for (i = 1; i < BEAM_LINKS; i++) {
        beam_point[i].vx = beam[i].pos.vx;
        beam_point[i].vy = beam[i].pos.vy;
        beam_point[i].vz = beam[i].pos.vz;
    }
    OWN(LineDraw)(&from, &to, 128, 255, 128, 128, 255, 128);
    OWN(BeamDraw)();
    ufo_attack.left -= g_FrameStep;
    ufo_attack.swing += ufo_attack.swing_step * g_FrameStep;
    if (ufo_attack.left <= 0) {
        ufo_attack.swing = 0x2000;
        ufo_attack.state = UFO_SHRINKS;
        STOP_HUM();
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
        if (i == 0) {
            link->rgb[0] = 128;
            link->rgb[1] = 255;
            link->rgb[2] = 128;
        }
        link++;
    }
}

/* The head goes to `at`, and every other link to where the one before it was. */
void OWN(ChainFollow)(SVECTOR *at, Link *link)
{
    link->old.vx = link->pos.vx = at->vx;
    link->old.vy = link->pos.vy = at->vy;
    link->old.vz = link->pos.vz = at->vz;
    for (link = link->next; link != 0; link = link->next) {
        link->old.vx = link->pos.vx;
        link->old.vy = link->pos.vy;
        link->old.vz = link->pos.vz;
        link->pos.vx = link->prev->old.vx;
        link->pos.vy = link->prev->old.vy;
        link->pos.vz = link->prev->old.vz;
    }
}

/* The beam: a fan of 16 triangles from the saucer to each pair of neighbours in the chain, darker towards its end. */
void OWN(BeamDraw)(void)
{
    DVECTOR screen[BEAM_LINKS];
    s32 z[BEAM_LINKS];
    POLY_GT3 *p;
    DR_TPAGE *mode;
    TexRecord *tex = BEAM_TEX;
    s16 i;
    s32 depth;

    if (++beam_frame > 13)
        beam_frame = 0;
    PointList_Project(beam_point, screen, z, BEAM_LINKS);
    for (i = 0; i < BEAM_LINKS - 2; i++) {
        p = (*(POLY_GT3 **)&g_PrimNext)++;
        mode = (*(DR_TPAGE **)&g_PrimNext)++;
        SetPolyGT3(p);
        SetSemiTrans(p, 1);
        setRGB0(p, 0, 0, 0);
        setRGB1(p, 255 - i * 25, 255 - i * 25, 255 - i * 25);
        setRGB2(p, 255 - i * 25, 255 - i * 25, 255 - i * 25);
        p->u0 = tex->u + beam_picture.x;
        p->v0 = tex->v + beam_picture.y;
        p->u1 = tex->u + beam_picture.x;
        p->v1 = tex->v + beam_picture.y + beam_picture.h;
        p->u2 = tex->u + beam_picture.x + beam_picture.w;
        p->v2 = tex->v + beam_picture.y + beam_picture.h;
        p->clut = tex->clut + beam_palette[beam_frame] * 64;
        p->tpage = tex->tpage;
        depth = ((z[0] + z[i + 1]) >> 3) - 0x60;
        if ((u32)depth < 0x1000) {
            *(s32 *)&p->x0 = *(s32 *)&screen[0];
            *(s32 *)&p->x1 = *(s32 *)&screen[i + 1];
            *(s32 *)&p->x2 = *(s32 *)&screen[i + 2];
            SetDrawTPage(mode, 1, 1, GetTPage(0, 1, 0, 0));
            addPrim(&g_OrderingTable[depth], p);
            addPrim(&g_OrderingTable[depth], mode);
        }
    }
}

/* A line between two places, each end in its own colour. */
void OWN(LineDraw)(SVECTOR *from, SVECTOR *to, int r0, int g0, int b0, int r1, int g1, int b1)
{
    LINE_G2 *p;
    SVECTOR v[2];
    s32 depth[2];
    s32 interp, flag;
    s32 z;

    p = (*(LINE_G2 **)&g_PrimNext)++;
    SetLineG2(p);
    setRGB0(p, r0, g0, b0);
    setRGB1(p, r1, g1, b1);
    v[0].vx = from->vx;
    v[0].vy = from->vy;
    v[0].vz = from->vz;
    v[1].vx = to->vx;
    v[1].vy = to->vy;
    v[1].vz = to->vz;
    depth[0] = RotTransPers(&v[0], (DVECTOR *)&p->x0, &interp, &flag) - 0x60;
    z = depth[1] = RotTransPers(&v[1], (DVECTOR *)&p->x1, &interp, &flag) - 0x60;
    if ((u32)z < 0x1000)
        addPrim(&g_OrderingTable[z], p);
}

/* ---- the saucer ---- */

/* The place over the target that the saucer circles round: between it and its companion, if there is one. */
#define TARGET_CENTRE() \
    opp = g_DancerObjects[a->side ^ 1][0]; \
    head = opp->head; \
    centre.vx = opp->nodes[head].world.t[0]; \
    centre.vy = opp->nodes[head].world.t[1]; \
    centre.vz = opp->nodes[head].world.t[2]; \
    c = g_DancerObjects[a->side ^ 1][1]; \
    if (c != 0 && c->active != 0) { \
        centre.vx = (c->nodes[c->head].world.t[0] + centre.vx) >> 1; \
        centre.vz = (c->nodes[c->head].world.t[2] + centre.vz) >> 1; \
    }

/* The saucer's first place, 200 over the target's head. */
void OWN(UfoArrive)(Actor *a)
{
    SVECTOR centre;
    Actor *opp, *c;
    int head;

    TARGET_CENTRE();
    ufo.radius = 900;
    ufo.angle = 0;
    ufo.pos.vx = ufo.start.vx = centre.vx;
    ufo.pos.vy = ufo.start.vy = centre.vy + 200;
    ufo.pos.vz = ufo.start.vz = centre.vz;
    ufo.radius_step = 900 / ufo_attack.frames;
    OWN(BeamReset)();
    OWN(ChainInit)(plates, &ufo.pos, PLATES);
    ufo_judged = 0;
    STOP_HUM();
}

/* It comes in on a narrowing circle, going up and down a little; in the middle the beam goes on. */
void OWN(UfoCircleIn)(Actor *a)
{
    SVECTOR centre;
    Actor *opp, *c;
    int head, slot;
    s16 i;

    TARGET_CENTRE();
    ufo.pos.vx = centre.vx + (s16)(g_SinTable[ufo.angle & 0xFFF] * ufo.radius >> 12);
    ufo.pos.vy = centre.vy + (s16)(g_SinTable[ufo.angle & 0xFFF] * 25 >> 12) + 300;
    ufo.pos.vz = centre.vz + (s16)(g_SinTable[(ufo.angle & 0xFFF) + 0x400] * ufo.radius >> 12);
    ufo.angle = (ufo.angle + g_FrameStep * 44) & 0xFFF;
    if (ufo.radius > 0) {
        ufo.radius -= ufo.radius_step * g_FrameStep;
    } else {
        slot = Sfx_Play(UFO_SFX(9), -1, -1, -1);
        ufo_hum = slot;
        ufo_attack.state = UFO_BEAM;
    }
    OWN(ChainFollow)(&ufo.pos, plates);
    for (i = 0; i < PLATES; i++)
        OWN(PlateDraw)(a, &plates[i], i);
}

/* And off again: up, and out on a widening circle. */
void OWN(UfoCircleOut)(Actor *a)
{
    SVECTOR centre;
    Actor *opp, *c;
    int head;
    s16 i;

    TARGET_CENTRE();
    ufo.pos.vx = centre.vx + (s16)(g_SinTable[ufo.angle & 0xFFF] * ufo.radius >> 12);
    ufo.pos.vy += 50;
    ufo.pos.vz = centre.vz + (s16)(g_SinTable[(ufo.angle & 0xFFF) + 0x400] * ufo.radius >> 12);
    ufo.angle = (ufo.angle + g_FrameStep * 88) & 0xFFF;
    ufo.radius += ufo.radius_step;
    if (ufo.radius > 900)
        ufo_attack.state = UFO_HOLDS;
    OWN(ChainFollow)(&ufo.pos, plates);
    for (i = 0; i < PLATES; i++)
        OWN(PlateDraw)(a, &plates[i], i);
}

void OWN(UfoDraw)(Actor *a)
{
    MATRIX m = g_IdentityMatrix;
    MATRIX view;

    Copy32Bytes(&view, &g_CameraView);
    CompMatrix(&g_CameraView, &attack_actors[2]->draw, &g_CameraView);
    RotMatrixY(ufo_turn, &m);
    m.t[0] = ufo.pos.vx;
    m.t[1] = ufo.pos.vy;
    m.t[2] = ufo.pos.vz;
    ufo_turn = (ufo_turn + 128) & 0xFFF;
    SET3(ufo_scale, g_StageObject->scale * 6);
    if (FAR_SIDE(a)) {
        SET3(ufo_scale, g_StageObject->scale * 6 / 8);
    }
    if (P2) {
        Object_BuildMatrices(g_PropNodesP2, &m, &ufo_scale.vx);
        ModelNode_DrawIfInFront(g_PropNodesP2);
    } else {
        Object_BuildMatrices(g_PropNodesP1, &m, &ufo_scale.vx);
        ModelNode_DrawIfInFront(g_PropNodesP1);
    }
    Copy32Bytes(&g_CameraView, &view);
}

/* A plate behind the saucer: green at its lower edge, and darker the further back it is. */
void OWN(PlateDraw)(Actor *a, Link *plate, s16 number)
{
    SVECTOR v[4];
    MATRIX m, screen;
    POLY_G4 *p;
    DR_TPAGE *mode;

    v[0].vx = -70;
    v[0].vy = 20;
    v[0].vz = 0;
    v[1].vx = 70;
    v[1].vy = 20;
    v[1].vz = 0;
    v[2].vx = -30;
    v[2].vy = -20;
    v[2].vz = 0;
    v[3].vx = 30;
    v[3].vy = -20;
    v[3].vz = 0;
    m = g_IdentityMatrix;
    m.t[0] = plate->pos.vx;
    m.t[1] = plate->pos.vy;
    m.t[2] = plate->pos.vz;
    SET3(plate_scale, g_StageObject->scale * 16);
    if (FAR_SIDE(a)) {
        SET3(plate_scale, (g_StageObject->scale << 4) / 8);
    }
    ScaleMatrix(&m, &plate_scale);
    CompMatrix(&ufo_view, &m, &screen);
    SetRotMatrix(&screen);
    SetTransMatrix(&screen);
    p = (*(POLY_G4 **)&g_PrimNext)++;
    mode = (*(DR_TPAGE **)&g_PrimNext)++;
    SetPolyG4(p);
    SetSemiTrans(p, 1);
    setRGB0(p, 0, 0, 0);
    setRGB1(p, 0, 0, 0);
    setRGB2(p, 190 - number * 19, 255 - number * 25, 190 - number * 19);
    setRGB3(p, 190 - number * 19, 255 - number * 25, 190 - number * 19);
    plate_depth = RotTransPers4(&v[0], &v[1], &v[2], &v[3], (DVECTOR *)&p->x0, (DVECTOR *)&p->x1, (DVECTOR *)&p->x2,
                                (DVECTOR *)&p->x3, &plate_p, &plate_flag) - 0x60;
    if ((u32)plate_depth < 0x1000) {
        plate_tpage = GetTPage(0, 1, 0, 0);
        SetDrawTPage(mode, 1, 1, plate_tpage);
        addPrim(&g_OrderingTable[plate_depth], p);
        addPrim(&g_OrderingTable[plate_depth], mode);
    }
}
