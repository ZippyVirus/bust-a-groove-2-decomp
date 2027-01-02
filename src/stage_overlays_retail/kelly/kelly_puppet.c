/*
 * kelly_puppet.c -- the paper man of BAG2 Kelly's stage (cue 2; BUST2.BIN entry 236 item 0, 801DB1B8): a flat figure of
 * 21 paper parts that is painted on the street, stands up and dances one of three dances until the effect ends. Every part
 * hangs on another one: its own angle turns it about a corner, its parent's angles turn it along. Retail reconstruction.
 *
 * Parts: 0 head, 1..6 down the body, 7..9 one arm, 10..12 the other, 13 hips, 14..16 one leg, 17, 18..20 the other leg.
 *
 *   801DF470  KellyPuppet_Step
 *   801DF564  KellyPuppet_Start        801E6C48, the steps
 *   801DFA78  KellyPuppet_PopUp
 *   801DFAEC  KellyPuppet_Choose           one of three dances, by chance
 *   801DFB90  KellyPuppet_Nothing
 *   801DFB98  KellyPuppet_CleanFloor       paints the floor over the place it lay at
 *   801DFD34  KellyPuppet_Stand            the height that puts the lower foot on the ground
 *   801DFD8C  KellyPuppet_Sway             parts of a dance
 *   801DFDEC  KellyPuppet_Nod
 *   801DFE38  KellyPuppet_SwingArms
 *   801DFEB4  KellyPuppet_Walk             dance 1
 *   801DFF38  KellyPuppet_Crouch           dance 2: a backward flip
 *   801E0088  KellyPuppet_Flip
 *   801E01A0  KellyPuppet_FlipOver
 *   801E036C  KellyPuppet_FlipLand
 *   801E04F4  KellyPuppet_Wave
 *   801E056C  KellyPuppet_Bow
 *   801E0644  KellyPuppet_StepLegs
 *   801E06E8  KellyPuppet_Jump             dance 3: two jumps, the second one with a turn
 *   801E0778  KellyPuppet_JumpSplit
 *   801E0888  KellyPuppet_JumpLand
 *   801E09CC  KellyPuppet_Leap
 *   801E0A8C  KellyPuppet_LeapTurn
 *   801E0B50  KellyPuppet_LeapLand
 *   801E0C24  KellyPuppet_Place
 *   801E0CB0  KellyPuppet_PlacePart
 *   801E0F44  KellyPuppet_Draw
 */
#include "kelly_stage.h"

#define PARTS 21
#define NONE 99

typedef struct { s16 u, v, w, h; } PartRect;

typedef struct KellyPart {      /* 0x58 bytes */
    SVECTOR rot;                /* +0x00 its own angle */
    SVECTOR turn;               /* +0x08 the angles of the parts it hangs on */
    SVECTOR phase;              /* +0x10 of a swing; some steps keep other values of theirs here */
    s16 w, h;                   /* +0x18 */
    s16 corner[4];              /* +0x1C the corners that the joint picture connects; 0 and 1: the one it turns about */
    s16 pad24[2];
    PartRect rect;              /* +0x28 */
    PartRect joint;             /* +0x30 */
    SVECTOR place;              /* +0x38 */
    SVECTOR offset;             /* +0x40 from its parent */
    s32 index;                  /* +0x48 */
    struct KellyPart *parent;   /* +0x4C */
    struct KellyPart *child, *second;   /* +0x50 */
} KellyPart;

typedef struct {                /* 0x76C bytes */
    s16 state;                  /* +0x000 */
    s16 time;                   /* +0x002 */
    s16 pad004[4];
    KellyPart part[PARTS];      /* +0x00C */
    MATRIX m;                   /* +0x744 */
    u32 pad764[2];
} KellyPuppet;

typedef s32 (*PuppetStep)(KellyPuppet *p);

extern KellyPuppet g_KellyPuppets[1];       /* 801E7504 */
extern PuppetStep g_KellyPuppetSteps[18];   /* 801E6C48 */
extern PartRect g_KellyPartRects[PARTS];    /* 801E6C90 u, v: from the parent's picture */
extern s16 g_KellyPartParents[PARTS];       /* 801E6D38 */
extern s16 g_KellyPartChildren[PARTS];      /* 801E6D64 */
extern s16 g_KellyPartSeconds[4][2];        /* 801E6D90 {part, its second child} */
extern u16 g_KellyPartTops[6];              /* 801E6DA0 */
extern u16 g_KellyPartBottoms[6];           /* 801E6DAC */
extern PartRect g_KellyArmJoint;            /* 801E6DB8 */
extern PartRect g_KellyLegJoint;            /* 801E6DC0 */
extern s16 g_KellyDances[3];                /* 801E6DC8 the first step of each dance */
extern POLY_FT4 *g_KellyFloorQuads;         /* 801E6F70: 2 x 24 x 12 */

s32 KellyPuppet_CleanFloor(void);                                 /* 801DFB98 */
s32 KellyPuppet_Stand(KellyPuppet *p);                            /* 801DFD34 */
s32 KellyPuppet_StepLegs(KellyPuppet *p);                         /* 801E0644 */
s32 KellyPuppet_Place(KellyPuppet *p);                            /* 801E0C24 */
s32 KellyPuppet_PlacePart(KellyPart *q);                          /* 801E0CB0 */
s32 KellyPuppet_Draw(KellyPuppet *p);                             /* 801E0F44 */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 55 of 61 words, same size; one address addition comes earlier and two registers change places. */
s32 KellyPuppet_Step(void)                                              /* 801DF470 */
{
    KellyPuppet *p;
    s32 i;

    for (i = 0; i < 1; i++) {
        g_KellyPuppetSteps[g_KellyPuppets[i].state](&g_KellyPuppets[i]);
        if (g_KellyPuppets[i].state) {
            KellyPuppet_Place(&g_KellyPuppets[i]);
            KellyPuppet_Draw(&g_KellyPuppets[i]);
        }
        if ((u32)((u16)g_KellyPuppets[i].state - 11) < 4) {
            MATRIX *m = &g_KellyPuppets[i].m;

            s32 x = g_KellyPuppets[i].m.t[0], z;
            
            x = m->t[0] - (x >> 6);
            m->t[0] = x;
            z = m->t[2] - (g_KellyPuppets[i].m.t[2] >> 6);
            m->t[2] = z;
        }
    }
    return 1;
}

s32 KellyPuppet_Start(KellyPuppet *p)                                   /* 801DF564 */
{
    StageMesh *mesh;
    KellyPart *q;
    SVECTOR v;
    s32 i, n;

    memset(p, 0, sizeof *p);
    p->m = g_IdentityMatrix;
    for (i = 0, n = 0, q = p->part; i < PARTS; i++, n++, q++) {
        if (g_KellyPartParents[i] != NONE) q->parent = &p->part[g_KellyPartParents[i]];
        if (g_KellyPartChildren[i] != NONE) q->child = &p->part[g_KellyPartChildren[i]];
        if (g_KellyPartSeconds[n][0] == i) {        /* never true: n runs away from the table */
            q->second = &p->part[g_KellyPartSeconds[n][1]];
            n++;
        }
        if (q->parent) {
            q->rect = g_KellyPartRects[i];
            q->rect.u += q->parent->rect.u;
            q->rect.v += q->parent->rect.v;
        } else {
            q->rect = g_KellyPartRects[i];
        }
        VEC_SET(SVECTOR, &q->place, (q->rect.u - 0x20) << 3, (q->rect.v - 0x6C) << 3, 0)
        q->w = g_KellyPartRects[i].w << 3;
        q->h = g_KellyPartRects[i].h << 3;
        q->index = i;
    }
    for (n = 0, q = p->part, i = 0; i < PARTS; i++, q++) {
        q->corner[0] = (s16)g_KellyPartTops[n] >> 4;
        q->corner[1] = g_KellyPartTops[n] & 0xF;
        q->corner[2] = g_KellyPartBottoms[n] & 0xF;
        q->corner[3] = (s16)g_KellyPartBottoms[n] >> 4;
        q->joint.u = q->rect.u;
        q->joint.v = q->rect.v + q->rect.h;
        q->joint.w = q->rect.w;
        q->joint.h = 1;
        if ((u32)(i - 7) < 6) q->joint = g_KellyArmJoint;
        if ((u32)(i - 13) < 8) q->joint = g_KellyLegJoint;
        if (!q->child) n++;
    }
    for (i = 0, q = p->part; i < PARTS; i++, q++) {
        if (q->parent) {
            VEC_SET(SVECTOR, &q->offset, g_KellyPartRects[i].u << 3, -(g_KellyPartRects[i].v << 3), 0)
        }
    }
    mesh = NODE(LOCATORS)->mesh;
    setVector(&v, mesh->v[29].vx >> 2, mesh->v[29].vy >> 2, mesh->v[29].vz >> 2);
    MAT_PLACE(&p->m, v.vx, v.vy, v.vz)
    for (i = 0; i < 20; i++)
        KellySpark_Add(&v, rand() % 30 - 15, rand() % 20, rand() % 30 - 15, 0, 0);
    RotMatrixX(0x400, &p->m);
    p->time = 0;
    p->state++;
    return 1;
}

s32 KellyPuppet_PopUp(KellyPuppet *p)                                   /* 801DFA78 */
{
    if (++p->time > 8) {
        p->state++;
        KellyPuppet_CleanFloor();
        RotMatrixX(-0x400, &p->m);
        p->m.t[1] = KellyPuppet_Stand(p);
    }
    return 1;
}

s32 KellyPuppet_Choose(KellyPuppet *p)                                  /* 801DFAEC */
{
    KellyPuppet_CleanFloor();
    p->state = g_KellyDances[rand() % 3];
    p->time = 0;
    COPY_ROTATION(&p->m, &g_IdentityMatrix);
    return 1;
}

s32 KellyPuppet_Nothing(KellyPuppet *p)                                 /* 801DFB90 */
{
    return 1;
}

s32 KellyPuppet_CleanFloor(void)                                        /* 801DFB98 */
{
    POLY_FT4 *to, *from;
    s32 i;

    for (i = 0; i < 4; i++) {
        to = g_KellyFloorQuads + (g_DisplayBuffer ^ 1) * 288 + (3 - i) * 12 + 8;
        from = g_KellyFloorQuads + (g_DisplayBuffer ^ 1) * 288 + (3 - i) * 12 + 4;
        *to = *from;
        to++, from++;
        *to = *from;
        to++, from++;
        *to = *from;
        to++, from++;
        *to = *from;
    }
    return 1;
}

s32 KellyPuppet_Stand(KellyPuppet *p)                                   /* 801DFD34 */
{
    SVECTOR unused[3];
    s32 foot = 16;

    if (p->part[16].place.vy > p->part[20].place.vy) foot = 20;
    foot = p->part[0].place.vy - p->part[foot].place.vy;
    return foot + p->part[16].h;
}

s32 KellyPuppet_Sway(KellyPuppet *p)                                    /* 801DFD8C */
{
    KellyPart *q = &p->part[5];
    s32 i;

    p->part[0].phase.vx = (p->part[0].phase.vx + 0x40) & 0xFFF;
    p->part[6].rot.vx = SIN(p->part[0].phase.vx) >> 4;
    for (i = 3; i >= 0; i--, q--) q->rot.vx = q[1].rot.vx - (q[1].rot.vx >> 5);
    return 1;
}

s32 KellyPuppet_Nod(KellyPuppet *p)                                     /* 801DFDEC */
{
    s32 i, wave;

    p->part[0].phase.vx = (p->part[0].phase.vx + 0x80) & 0xFFF;
    wave = SIN(p->part[0].phase.vx);
    for (i = 15; i >= 0; i--) p->part[i].rot.vx = wave >> 5;
    return 1;
}

s32 KellyPuppet_SwingArms(KellyPuppet *p, s16 speed)                    /* 801DFE38 */
{
    p->part[7].phase.vz = (p->part[7].phase.vz + speed) & 0xFFF;
    p->part[10].phase.vz = (p->part[10].phase.vz + speed) & 0xFFF;
    p->part[7].rot.vz = SIN(p->part[7].phase.vz) >> 4;
    p->part[8].rot.vz = p->part[7].rot.vz;
    p->part[9].rot.vz = p->part[7].rot.vz;
    p->part[10].rot.vz = -SIN(p->part[10].phase.vz) >> 4;
    p->part[11].rot.vz = -p->part[7].rot.vz;
    p->part[12].rot.vz = -p->part[7].rot.vz;
    return 1;
}

s32 KellyPuppet_Walk(KellyPuppet *p)                                    /* 801DFEB4 */
{
    KellyPuppet_StepLegs(p);
    KellyPuppet_Sway(p);
    KellyPuppet_SwingArms(p, 0x40);
    RotMatrixY(0x80, &p->m);
    p->part[0].phase.vy = (p->part[0].phase.vy + 0x40) & 0xFFF;
    if (p->part[14].rot.vz == 0) p->time++;
    if (p->part[0].phase.vy == 0) p->state = 2;
    return 1;
}

s32 KellyPuppet_Crouch(KellyPuppet *p)                                  /* 801DFF38 */
{
    s32 i;

    p->part[7].rot.vz = -0x200;
    p->part[8].rot.vz = -0x180;
    p->part[9].rot.vz = -0x80;
    p->part[10].rot.vz = 0x200;
    p->part[11].rot.vz = 0x180;
    p->part[12].rot.vz = 0x80;
    p->part[1].phase.vx = (p->part[1].phase.vx + 0x40) & 0xFFF;
    for (i = 0; i < 13; i++) p->part[i].rot.vx = SIN(p->part[1].phase.vx) >> 4;
    p->part[14].rot.vx = p->part[18].rot.vx = -p->part[0].rot.vx;
    p->part[18].rot.vx += -SIN(p->part[1].phase.vx) >> 3;
    p->part[19].rot.vx = p->part[0].rot.vx + (SIN(p->part[1].phase.vx) >> 2);
    p->part[14].rot.vx += -SIN(p->part[1].phase.vx) >> 3;
    p->part[15].rot.vx = p->part[0].rot.vx + (SIN(p->part[1].phase.vx) >> 2);
    p->m.t[1] = KellyPuppet_Stand(p);
    if (p->part[1].rot.vx >= 0x100) p->state++;
    return 1;
}

s32 KellyPuppet_Flip(KellyPuppet *p)                                    /* 801E0088 */
{
    KellyPart *q;
    s32 i;

    p->part[7].rot.vz = 0x200;
    p->part[8].rot.vz = 0x180;
    p->part[9].rot.vz = 0x80;
    p->part[10].rot.vz = -0x200;
    p->part[11].rot.vz = -0x180;
    p->part[12].rot.vz = -0x80;
    for (i = 0; i < 13; i++) p->part[i].rot.vx = -0x80;
    for (i = 13; i < PARTS; i++) p->part[i].rot.vx = 0x80;
    RotMatrixX(-0x40, &p->m);
    p->part[2].phase.vx -= 0x40;
    p->m.t[1] += ((p->time >> 6) + 8) * 8;
    p->time -= 0x40;
    if (p->part[12].rot.vx + p->part[12].turn.vx + p->time < -0x7FF) {
        p->state++;
        p->time = 0;
        p->part[0].phase.vx = 0x20;
        p->part[0].phase.vy = 0;
        p->part[0].phase.vz = p->part[0].place.vz - p->part[12].place.vz;
    }
    return 1;
}

s32 KellyPuppet_FlipOver(KellyPuppet *p)                                /* 801E01A0 */
{
    SVECTOR v;
    s32 i, angle;

    for (i = 0; i < 13; i++) p->part[i].rot.vx += p->part[0].phase.vx;
    for (; i < PARTS; i++) p->part[i].rot.vx -= p->part[0].phase.vx;
    angle = 0x800 - (p->part[12].rot.vx + p->part[12].turn.vx);
    setVector(&v, p->m.t[0], p->m.t[1], p->m.t[2]);
    p->m = g_IdentityMatrix;
    RotMatrixX(angle, &p->m);
    p->part[2].phase.vx += angle;
    MAT_PLACE(&p->m, v.vx, v.vy, v.vz)
    p->m.t[1] += (10 - p->time) * 4;
    p->time++;
    if (p->part[20].rot.vx + p->part[20].turn.vx < -0x1FF) {
        p->state++;
        p->part[2].phase.vx = p->part[2].phase.vx % 0x1000 - 450;
        p->part[3].phase.vx = -p->part[2].phase.vx / 10;
    }
    return 1;
}

s32 KellyPuppet_FlipLand(KellyPuppet *p)                                /* 801E036C */
{
    s32 i;

    for (i = 0; i < 13; i++) p->part[i].rot.vx -= p->part[0].phase.vx;
    for (; i < PARTS; i++) p->part[i].rot.vx += p->part[0].phase.vx;
    p->part[2].phase.vx += p->part[3].phase.vx;
    COPY_ROTATION(&p->m, &g_IdentityMatrix);
    RotMatrixX(p->part[2].phase.vx, &p->m);
    p->m.t[1] += (10 - p->time) * 8;
    if (p->m.t[1] < KellyPuppet_Stand(p)) p->m.t[1] = KellyPuppet_Stand(p);
    if (++p->time == 21) {
        p->time = 0;
        p->state++;
        for (i = 0; i < PARTS; i++) p->part[i].rot.vx = 0;
        COPY_ROTATION(&p->m, &g_IdentityMatrix);
    }
    return 1;
}

s32 KellyPuppet_Wave(KellyPuppet *p)                                    /* 801E04F4 */
{
    KellyPuppet_Nod(p);
    KellyPuppet_SwingArms(p, 0x200);
    p->time += 4;
    if (p->time > 0x7F) {
        p->time = 0;
        p->part[4].phase.vx = p->part[4].rot.vx >> 6;
        p->state++;
    }
    return 1;
}

s32 KellyPuppet_Bow(KellyPuppet *p)                                     /* 801E056C */
{
    s32 i;

    for (i = 0; i < 13; i++) p->part[i].rot.vx += p->part[4].phase.vx;
    for (; i < PARTS; i++) p->part[i].rot.vx = -p->part[4].phase.vx;
    p->time += 4;
    if (p->time > 0x7F) {
        for (i = 0; i < PARTS; i++) {
            setVector(&p->part[i].rot, 0, 0, 0);
            setVector(&p->part[i].phase, 0, 0, 0);
            {
                MATRIX *to_ = &p->m, *from_ = &g_IdentityMatrix;
                COPY_ROTATION(to_, from_);
            }
        }
        p->state = 2;
    }
    return 1;
}

s32 KellyPuppet_StepLegs(KellyPuppet *p)                                /* 801E0644 */
{
    p->m.t[1] = KellyPuppet_Stand(p);
    p->part[14].phase.vz = (p->part[14].phase.vz + 0x40) & 0xFFF;
    p->part[18].phase.vz = (p->part[18].phase.vz + 0x40) & 0xFFF;
    p->part[14].rot.vz = SIN(p->part[14].phase.vz) >> 3;
    p->part[15].rot.vz = -p->part[14].rot.vz >> 1;
    p->part[16].rot.vz = -p->part[14].rot.vz >> 1;
    p->part[18].rot.vz = -SIN(p->part[18].phase.vz) >> 3;
    p->part[19].rot.vz = -p->part[18].rot.vz >> 1;
    p->part[20].rot.vz = -p->part[18].rot.vz >> 1;
    return 1;
}

s32 KellyPuppet_Jump(KellyPuppet *p)                                    /* 801E06E8 */
{
    s32 i;

    for (i = 0; i < PARTS; i++) p->part[i].rot.vx = 0;
    p->part[10].rot.vz = -0x200;
    p->part[11].rot.vz = -0x200;
    p->part[12].rot.vz = -0x100;
    p->part[7].rot.vz = 0x200;
    p->part[8].rot.vz = 0x200;
    p->part[9].rot.vz = 0x100;
    p->m.t[1] += 0x20 - p->time * 2;
    if (++p->time > 16) p->state++;
    return 1;
}

s32 KellyPuppet_JumpSplit(KellyPuppet *p)                               /* 801E0778 */
{
    p->part[10].rot.vz += 0x20;
    p->part[11].rot.vz += 0x20;
    p->part[12].rot.vz += 0x10;
    p->part[7].rot.vz -= 0x20;
    p->part[8].rot.vz -= 0x20;
    p->part[9].rot.vz -= 0x10;
    p->part[18].rot.vz -= 8;
    p->part[19].rot.vz += 4;
    p->part[20].rot.vz += 4;
    p->part[14].rot.vz += 8;
    p->part[15].rot.vz -= 4;
    p->part[16].rot.vz -= 4;
    p->m.t[1] += 0x20 - p->time * 2;
    if (++p->time > 32) {
        p->part[18].rot.vz = -0x180;
        p->part[19].rot.vz = 0xC0;
        p->part[20].rot.vz = 0xC0;
        p->part[14].rot.vz = 0x180;
        p->part[15].rot.vz = -0xC0;
        p->part[16].rot.vz = -0xC0;
        p->part[1].phase.vx = 0x400;
        p->time = 0;
        p->state++;
    }
    return 1;
}

s32 KellyPuppet_JumpLand(KellyPuppet *p)                                /* 801E0888 */
{
    s32 i;

    p->part[18].rot.vz -= 0x20;
    p->part[19].rot.vz += 0x10;
    p->part[20].rot.vz += 0x10;
    p->part[14].rot.vz += 0x20;
    p->part[15].rot.vz -= 0x10;
    p->part[16].rot.vz -= 0x10;
    for (i = 1; i < 7; i++) p->part[i].rot.vx = SIN(p->part[1].phase.vx) >> 4;
    p->part[7].rot.vx = -SIN(p->part[1].phase.vx) >> 4;
    p->part[10].rot.vx = -SIN(p->part[1].phase.vx) >> 4;
    p->time++;
    p->m.t[1] = KellyPuppet_Stand(p);
    if (p->time > 8) {
        for (i = 0; i < PARTS; i++) {
            setVector(&p->part[i].rot, 0, 0, 0);
            setVector(&p->part[i].phase, 0, 0, 0);
        }
        p->time = 0;
        p->state++;
    }
    return 1;
}

s32 KellyPuppet_Leap(KellyPuppet *p)                                    /* 801E09CC */
{
    s32 i;
    s32 n;

    for (i = 0; i < PARTS; i++) p->part[i].rot.vx = 0;
    n = 0x3C0;
    n -= p->time * 40;
    p->part[10].rot.vz = n;
    p->part[7].rot.vz = p->time * 40 - 0x3C0;
    p->part[1].phase.vy += 8;
    RotMatrixY(p->part[1].phase.vy, &p->m);
    p->m.t[1] += 0x60 - p->time * 4;
    if (++p->time > 24) p->state++;
    return 1;
}

s32 KellyPuppet_LeapTurn(KellyPuppet *p)                                /* 801E0A8C */
{
    s32 i;

    for (i = 0; i < PARTS; i++) p->part[i].rot.vx = 0;
    p->part[1].phase.vy += 8;
    RotMatrixY(p->part[1].phase.vy, &p->m);
    p->m.t[1] += 0x60 - p->time * 4;
    if (++p->time > 48) {
        p->part[18].rot.vz = -0x200;
        p->part[19].rot.vz = 0x100;
        p->part[20].rot.vz = 0x100;
        p->part[14].rot.vz = 0x200;
        p->part[15].rot.vz = -0x100;
        p->part[16].rot.vz = -0x100;
        p->time = 0;
        p->state++;
    }
    return 1;
}

s32 KellyPuppet_LeapLand(KellyPuppet *p)                                /* 801E0B50 */
{
    s32 i;

    for (i = 0; i < PARTS; i++) p->part[i].rot.vx = 0;
    p->part[18].rot.vz += 0x20;
    p->part[19].rot.vz -= 0x10;
    p->part[20].rot.vz -= 0x10;
    p->part[14].rot.vz -= 0x20;
    p->part[15].rot.vz += 0x10;
    p->part[16].rot.vz += 0x10;
    p->part[1].phase.vy -= 0x18;
    RotMatrixY(p->part[1].phase.vy, &p->m);
    p->m.t[1] = KellyPuppet_Stand(p);
    if (++p->time > 16) {
        p->time = 0;
        p->state = 2;
    }
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 31 of 35 words, same size; the address of the first part is formed before the loop counter in the preamble. */
s32 KellyPuppet_Place(KellyPuppet *p)                                   /* 801E0C24 */
{
    KellyPart *q, *o;
    s32 i;

    for (i = 1, q = &p->part[1]; i < PARTS; q++, i++) {
        o = p->part[i].parent;
        VEC_SET(SVECTOR, &p->part[i].turn, o->turn.vx + o->rot.vx, o->turn.vy + o->rot.vy, o->turn.vz + o->rot.vz)
        KellyPuppet_PlacePart(q);
    }
    return 1;
}

s32 KellyPuppet_PlacePart(KellyPart *q)                                 /* 801E0CB0 */
{
    SVECTOR v, c;
    MATRIX m;
    s32 flag;
    s32 bit;

    q->place = q->offset;
    if (q->rot.vx + q->rot.vy + q->rot.vz && q->corner[NEGATIVE(q->rot.vz)]) {
        m = g_IdentityMatrix;
        RotMatrix(&q->rot, &m);
        SetRotMatrix(&m);
        c.vx = -(q->corner[NEGATIVE(q->rot.vz)] & 1) * q->w;
        bit = q->corner[NEGATIVE(q->rot.vz)] & 2;
        bit = bit != 0;
        c.vy = (u16)q->h * bit;
        m.t[0] = -c.vx;
        m.t[1] = -c.vy;
        m.t[2] = 0;
        SetTransMatrix(&m);
        setVector(&v, c.vx, c.vy, 0);
        RotTransSV(&v, &v, &flag);
        VEC_ADD(SVECTOR, q->place, v.vx, v.vy, v.vz)
    }
    if (q->turn.vx + q->turn.vy + q->turn.vz) {
        m = g_IdentityMatrix;
        RotMatrix(&q->turn, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&q->place, &q->place, &flag);
    }
    VEC_ADD(SVECTOR, q->place, q->parent->place.vx, q->parent->place.vy, q->parent->place.vz)
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 524 of 535 words, same size; three stack slots that hold addresses change places. */
s32 KellyPuppet_Draw(KellyPuppet *p)                                    /* 801E0F44 */
{
    SVECTOR v[PARTS][4];
    DVECTOR xy[PARTS][4];
    MATRIX m, turn;
    DVECTOR joint[4];
    s32 flag, depth;
    s32 otz, i;
    KellyPart *q;
    SVECTOR *a, *b, *c, *d;
    POLY_FT4 *f;

    for (i = 0, q = p->part, a = v[0], b = v[0] + 1, c = v[0] + 2, d = v[0] + 3; i < PARTS; a += 4, b += 4, c += 4, d += 4, i++, q++) {
        VEC_SET(SVECTOR, a, 0, 0, 0)
        VEC_SET(SVECTOR, b, q->w, 0, 0)
        VEC_SET(SVECTOR, c, 0, -q->h, 0)
        VEC_SET(SVECTOR, d, q->w, -q->h, 0)
        m = g_IdentityMatrix;
        RotMatrix(&q->rot, &m);
        RotMatrix(&q->turn, &turn);
        CompMatrix(&turn, &m, &m);
        SetRotMatrix(&m);
        m.t[0] = q->place.vx;
        m.t[1] = q->place.vy;
        m.t[2] = q->place.vz;
        SetTransMatrix(&m);
        RotTransSV(a, a, &flag);
        RotTransSV(b, b, &flag);
        RotTransSV(c, c, &flag);
        RotTransSV(d, d, &flag);
    }
    SetRotMatrix(&p->m);
    SetTransMatrix(&p->m);
    for (i = 0, a = v[0], b = v[0] + 1, c = v[0] + 2, d = v[0] + 3; i < PARTS; a += 4, b += 4, c += 4, d += 4, i++) {
        RotTransSV(a, a, &flag);
        RotTransSV(b, b, &flag);
        RotTransSV(c, c, &flag);
        RotTransSV(d, d, &flag);
    }
    q = p->part;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0, q = p->part, a = v[0], b = v[0] + 1, c = v[0] + 2, d = v[0] + 3; i < PARTS; a += 4, b += 4, c += 4, d += 4, i++, q++) {
        otz = RotAverage4(a, b, c, d, (s32 *)&xy[i][0], (s32 *)&xy[i][1], (s32 *)&xy[i][2],
                          (s32 *)&xy[i][3], &depth, &flag);
        if ((u32)(otz - 0x60) < 0x1000) {
            f = NEXT_PRIM(POLY_FT4);
            SetPolyFT4(f);
            f->r0 = 0x80;
            f->g0 = 0x80;
            f->b0 = 0x80;
            SetSemiTrans(f, 0);
            setUVWH(f, q->rect.u, q->rect.v, q->rect.w, q->rect.h);
            f->tpage = g_KellySheets[0].tpage;
            f->clut = g_KellySheets[0].clut;
            if ((u32)(q->index - 14) < 3 || (u32)(q->index - 18) < 3) {
                if (xy[i][0].vy > xy[q->parent->index][0].vy || xy[i][1].vy > xy[q->parent->index][1].vy) {
                    xy[i][0].vx = xy[q->parent->index][2].vx;
                    xy[i][0].vy = xy[q->parent->index][2].vy;
                    xy[i][1].vx = xy[q->parent->index][3].vx;
                    xy[i][1].vy = xy[q->parent->index][3].vy;
                }
            }
            f->x0 = xy[i][0].vx;
            f->y0 = xy[i][0].vy;
            f->x1 = xy[i][1].vx;
            f->y1 = xy[i][1].vy;
            f->x2 = xy[i][2].vx;
            f->y2 = xy[i][2].vy;
            f->x3 = xy[i][3].vx;
            f->y3 = xy[i][3].vy;
            addPrim(g_OrderingTable + otz - 0x60, f);
            if (q->parent && q->rot.vz) {
                joint[q->corner[0]] = xy[i][q->corner[0]];
                joint[q->corner[1]] = xy[i][q->corner[1]];
                joint[q->corner[2]] = xy[q->parent->index][q->corner[2]];
                joint[q->corner[3]] = xy[q->parent->index][q->corner[3]];
                f = NEXT_PRIM(POLY_FT4);
                SetPolyFT4(f);
                SetSemiTrans(f, 0);
                f->r0 = 0x80;
                f->g0 = 0x80;
                f->b0 = 0x80;
                setUVWH(f, q->joint.u, q->joint.v, q->joint.w, q->joint.h);
                f->tpage = g_KellySheets[0].tpage;
                f->clut = g_KellySheets[0].clut;
                f->x0 = joint[0].vx;
                f->y0 = joint[0].vy;
                f->x1 = joint[1].vx;
                f->y1 = joint[1].vy;
                f->x2 = joint[2].vx;
                f->y2 = joint[2].vy;
                f->x3 = joint[3].vx;
                f->y3 = joint[3].vy;
                addPrim(g_OrderingTable + otz - 0x60, f);
            }
        }
    }
    return 1;
}
