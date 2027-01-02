/*
 * bio_ghosts.c -- the small things that move about BAG2 Bi-O's stage: green drops, drifting ghosts, the ring of
 * spirits and the puffs of smoke they come and go in, and the event camera. Retail reconstruction.
 */
#include "bio_stage.h"

typedef struct {                /* 0x18 bytes: a drop */
    SVECTOR pos;                /* +0x00 */
    SVECTOR vel;                /* +0x08 */
    s16 shade;                  /* +0x10 */
    s16 state;                  /* +0x12 1 = in use */
    s16 tick;                   /* +0x14 */
    s16 unused16;
} BioDrip;
extern BioDrip g_BioDrips[20];              /* 801E4590 */

typedef struct {                /* 0x1C bytes: a ghost */
    SVECTOR pos;                /* +0x00 */
    SVECTOR base;               /* +0x08 */
    s16 phase;                  /* +0x10 of the sway */
    s16 frame;                  /* +0x12 0..3 */
    s16 shade;                  /* +0x14 */
    s16 glow;                   /* +0x16 phase of the shade */
    s16 tick;                   /* +0x18 */
    s16 unused1a;
} BioGhost;
extern BioGhost g_BioGhosts[6];             /* 801E2F60 */

typedef struct {                /* 0x20 bytes: a spirit of the ring */
    SVECTOR pos;                /* +0x00 */
    SVECTOR base;               /* +0x08 */
    s16 r, g, b;                /* +0x10 only g is used */
    s16 angle;                  /* +0x16 on the ring */
    s16 picture;                /* +0x18 0..4 */
    s16 state;                  /* +0x1A 0 appears, 1 flies, 2 goes, 3 gone */
    s16 spin;                   /* +0x1C */
    s16 time;                   /* +0x1E frames left */
} BioSpirit;
extern BioSpirit g_BioSpirits[10];          /* 801E4790 */

typedef struct {                /* 0x24 bytes: a puff of smoke */
    SVECTOR pos;                /* +0x00 */
    SVECTOR unused08[2];
    s16 size;                   /* +0x18 */
    s16 unused1a;
    s16 active;                 /* +0x1C */
    s16 shade;                  /* +0x1E */
    s16 unused20;
    s16 frame;                  /* +0x22 0..15 */
} BioPuff;
extern BioPuff g_BioPuffs[10];              /* 801E48D0 */

extern ShortyRect g_BioGhostRects[4];       /* 801E2AA8 */
extern ShortyRect g_BioSpiritRects[5];      /* 801E2AC8 */
extern ShortyRect g_BioPuffRects[16];       /* 801E2AF0 */
extern s32 g_GeomScreenH;                   /* 8006EE84 the GTE projection distance */

extern u8 g_HypeLevelUpTick;                /* 8005FC90 */
extern u8 g_HypeVoiceTick;                  /* 8005FC91 */
extern u8 g_HypeShotRequest;                /* 8005FC93 */
extern s8 g_HypeShotLevel;                  /* 8005FBBF */
extern s8 g_HypeLevel;                      /* 8005FB70 */
extern u8 g_8005FCA0;                       /* 8005FCA0 */
extern u8 g_8005FBC4;                       /* 8005FBC4 */

void BioPuffs_Init(void);                                         /* 801E16E8 */
void BioPuffs_Add(SVECTOR *pos);                                  /* 801E1738 */
s32 BioPuffs_Step(void);                                          /* 801E17DC */
void BioSprite_DrawTurned(u8 r, u8 g, u8 b, SVECTOR *pos, /* 801E196C */
     u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, u16 angle, s32 semi, u32 *ot);

/* 801E0AD8 */
void BioDrips_Init(void)
{
    BioDrip *d = g_BioDrips;
    s16 i;

    for (i = 0; i < 20; i++) {
        d->pos.vx = 0;
        d->pos.vy = 0;
        d->pos.vz = 0;
        d->vel.vx = 0;
        d->vel.vy = 0;
        d->vel.vz = 0;
        d->shade = 0x80;
        d->tick = 0;
        d->state = 0;
        d++;
    }
}

/* 801E0B30 */
void BioDrips_Add(s8 from)
{
    BioDrip *d = g_BioDrips;
    StageMesh *m = NODE(4)->mesh;
    s16 i, angle;

    for (i = 0; i < 20; i++) {
        if (d->state == 0) {
            d->pos.vx = -1900;
            d->pos.vy = 330;
            d->pos.vz = -500;
            if (from == 1) {
                d->pos.vx = m->v[45].vx >> 2;
                d->pos.vy = m->v[45].vy >> 2;
                d->pos.vz = m->v[45].vz >> 2;
            }
            angle = rand() % 0x300 - 0x180;
            d->vel.vx = SIN(angle) * 5 >> 9;
            d->vel.vy = COS(angle) * 5 >> 9;
            d->vel.vz = 0;
            d->shade = 120;
            d->tick = 0;
            d->state = 1;
            break;
        }
        d++;
    }
}

/* 801E0CB0 */
void BioDrips_Step(void)
{
    BioDrip *d = g_BioDrips;
    StageMesh *m = NODE(4)->mesh;
    s16 i;
    s16 floor;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 20; i++) {
        if (d->state == 1) {
            d->pos.vx += d->vel.vx;
            d->pos.vy += d->vel.vy;
            d->tick = (d->tick + 1) & 3;
            if (d->tick == 0)
                d->shade -= 4;
            floor = m->v[46].vy;
            if (d->pos.vy >= (floor >> 2) - 100)
                d->pos.vy = (floor >> 2) - 100;
            if (d->shade <= 0)
                d->state = 0;
            Sprite3D_DrawFT4(0, d->shade, 0, &d->pos, g_EffectSheets[0].u + 40, g_EffectSheets[0].v + 18,
                             g_EffectSheets[3].clut + 0x2C0, g_EffectSheets[0].u + 40, g_EffectSheets[0].v + 29,
                             g_EffectSheets[0].tpage, 0xA0, 2, g_OrderingTable);
        }
        d++;
    }
}

/* 801E0E4C */
void BioGhosts_Init(void)
{
    BioGhost *g = g_BioGhosts;
    StageMesh *m = NODE(4)->mesh;
    s16 i;

    for (i = 0; i < 6; i++) {
        g->pos.vx = g->base.vx = m->v[i + 39].vx >> 2;
        g->pos.vy = g->base.vy = m->v[i + 39].vy >> 2;
        g->pos.vz = g->base.vz = m->v[i + 39].vz >> 2;
        g->phase = rand() % 0x1000;
        g->frame = rand() % 4;
        g->shade = 0x80;
        g->glow = i * 0x200;
        g->tick = 0;
        g++;
    }
}

/* 801E0F88 */
void BioGhosts_Step(void)
{
    BioGhost *g = g_BioGhosts;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 6; i++) {
        g->pos.vx = g->base.vx + (SIN(g->phase) * 25 >> 11);
        g->pos.vy = 250;
        g->phase += 0x40;
        g->phase &= 0xFFF;
        g->shade = (SIN(g->glow) * 0x40 >> 12) + 0x40;
        g->glow += g_FrameStep * 16;
        g->glow &= 0xFFF;
        if (g->tick == 0)
            g->frame = (g->frame + 1) & 3;
        g->tick = (g->tick + 1) & 3;
        if (g->pos.vx < 0)
            BioSprite_DrawCam(g->shade, g->shade, g->shade, &g->pos, g_BioSheets[2].u + g_BioGhostRects[g->frame].u,
                              g_BioSheets[2].v + g_BioGhostRects[g->frame].v, g_BioSheets[2].clut + 0xC0,
                              g_BioGhostRects[g->frame].w, g_BioGhostRects[g->frame].h, g_BioSheets[2].tpage,
                              140, 1, g_OrderingTable);
        else
            Sprite3D_DrawFT4Base(g->shade, g->shade, g->shade, &g->pos,
                                 g_BioSheets[2].u + g_BioGhostRects[g->frame].u,
                                 g_BioSheets[2].v + g_BioGhostRects[g->frame].v, g_BioSheets[2].clut + 0xC0,
                                 g_BioGhostRects[g->frame].w, g_BioGhostRects[g->frame].h, g_BioSheets[2].tpage,
                                 140, 1, g_OrderingTable);
        g++;
    }
}

/* 801E1218: cue 0 asks for event shot 27 (8 beats), cues 1 and 2 for shots 28 and 3 (4 beats) */
void BioStage_EventCamera(void)
{
    if (g_HypeLevelUpTick == 1) {
        g_HypeShotRequest = 1;
        g_HypeShotLevel = g_HypeLevel;
    }
    if (g_HypeVoiceTick != 0) {
        g_8005FCA0 = 1;
        g_8005FBC4 = 1;
    }
    if (g_StageEventCueChanged == 1) {
        switch (g_StageEventCue) {
        case 0:
            g_StageEventShotType = 0;
            g_StageEventShotLen = 0x800;
            g_StageEventShotSlot = 27;
            g_StageLookTarget.on = 0;
            g_8005FB6E = 0;
            break;
        case 1:
            g_StageEventShotType = 0;
            g_StageEventShotLen = 0x400;
            g_StageEventShotSlot = 28;
            g_StageLookTarget.on = 0;
            g_8005FB6E = 0;
            g_StageRigOff = 0;
            break;
        case 2:
            g_StageEventShotType = 2;
            g_StageEventShotLen = 0x400;
            g_StageEventShotSlot = 3;
            g_StageLookTarget.on = 0;
            g_8005FB6E = 0;
            g_StageRigOff = 0;
            break;
        }
    }
}

/* 801E133C */
void BioSpirits_Init(void)
{
    BioSpirit *s = g_BioSpirits;
    s16 i;

    for (i = 0; i < 10; i++) {
        s->r = 0;
        s->g = 100;
        s->b = 0;
        s->angle = i * 0x199;
        s->base.vx = COS(i * 0x199) * 0x145 >> 10;
        s->base.vy = 200;
        s->base.vz = SIN(i * 0x199) * 0x145 >> 10;
        s->picture = rand() % 5;
        s->state = 0;
        s->spin = rand() & 0xFFF;
        s->time = i * 16 + 850;
        s++;
    }
    BioPuffs_Init();
}

/* 801E1464 */
void BioSpirits_Step(void)
{
    BioSpirit *s = g_BioSpirits;
    s16 i;
    s32 c;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 10; i++) {
        switch (s->state) {
        case 0:
            BioPuffs_Add(&s->base);
            s->state = 1;
            break;
        case 1:
            c = COS(s->angle);
            s->pos.vx = c * 0x145 >> 10;
            s->pos.vz = SIN(s->angle) * 0x145 >> 10;
            s->pos.vy = s->base.vy + (SIN(c) * 75 >> 10) + 300;
            s->angle += 0x20;
            s->angle &= 0xFFF;
            s->spin += g_FrameStep * 0x40;
            s->spin &= 0xFFF;
            BioSprite_DrawTurned(s->g, s->g, s->g, &s->pos, g_BioSheets[2].u + g_BioSpiritRects[s->picture].u,
                                 g_BioSheets[2].v + g_BioSpiritRects[s->picture].v, g_BioSheets[2].clut + 0xC0,
                                 g_BioSpiritRects[s->picture].w, g_BioSpiritRects[s->picture].h,
                                 g_BioSheets[2].tpage, 80, s->spin, 0, g_OrderingTable);
            s->time -= g_FrameStep;
            if (s->time <= 0)
                s->state = 2;
            break;
        case 2:
            BioPuffs_Add(&s->pos);
            s->state = 3;
            break;
        }
        s++;
    }
    BioPuffs_Step();
}

/* 801E16E8 */
void BioPuffs_Init(void)
{
    BioPuff *p = g_BioPuffs;
    s16 i;

    for (i = 0; i < 10; i++) {
        p->pos.vx = 0;
        p->pos.vy = 0;
        p->pos.vz = 0;
        p->size = 0;
        p->active = 0;
        p->shade = 0x80;
        p->frame = 0;
        p++;
    }
}

/* 801E1738 */
void BioPuffs_Add(SVECTOR *pos)
{
    BioPuff *p = g_BioPuffs;
    s16 i;

    for (i = 0; i < 10; i++) {
        if (p->active == 0) {
            p->pos.vx = pos->vx;
            p->pos.vy = pos->vy;
            p->pos.vz = pos->vz;
            p->size = 120;
            p->active = 1;
            p->shade = 0x80;
            p->frame = 0;
            break;
        }
        p++;
    }
}

/* 801E17DC */
s32 BioPuffs_Step(void)
{
    BioPuff *p = g_BioPuffs;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 10; i++) {
        if (p->active == 1) {
            p->shade -= 6;
            p->size++;
            p->frame++;
            if (p->frame >= 15)
                p->frame = 15;
            if (p->shade <= 0) {
                p->shade = 0;
                p->active = 0;
                return 1;
            }
            Sprite3D_DrawFT4(p->shade, p->shade, p->shade, &p->pos,
                             g_EffectSheets[0].u + g_BioPuffRects[p->frame].u,
                             g_EffectSheets[0].v + g_BioPuffRects[p->frame].v, g_EffectSheets[3].clut + 0x2C0,
                             g_BioPuffRects[p->frame].w, g_BioPuffRects[p->frame].h, g_EffectSheets[0].tpage,
                             p->size, 2, g_OrderingTable - 0x100);
        }
        p++;
    }
    return 0;
}

/* 801E196C: a billboard centred on its point and turned by `angle` in the screen plane, sized against the live
 * projection distance */
void BioSprite_DrawTurned(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                          s32 scale, u16 angle, s32 semi, u32 *ot)
{
    SVECTOR sxy;                /* RotTransPers stores one screen position (x, y) */
    s32 depth, flag;
    s32 otz, d, c, s, ax, ay, bx, by;
    POLY_FT4 *p;

    otz = RotTransPers(pos, (s32 *)&sxy, &depth, &flag);
    if (otz - 0x60 >= 0 && otz - 0x60 < 0x1000 && flag >= 0) {
        d = (otz * 0x18000) / g_GeomScreenH;
        c = COS(angle);
        s = SIN(angle);
        ax = (c * w - s * h) * scale >> 12;
        ay = (s * w + c * h) * scale >> 12;
        bx = (c * -w - s * h) * scale >> 12;
        by = (s * -w + c * h) * scale >> 12;
        ax = ((ax * 32 / 5) << 8) / d;
        ay = ay * 0x400 / d;
        bx = ((bx * 32 / 5) << 8) / d;
        by = by * 0x400 / d;
        p = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(p);
        if (semi != 0) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        p->r0 = r;
        p->g0 = g;
        p->b0 = b;
        p->u0 = p->u2 = u;
        p->v0 = p->v1 = v;
        p->clut = clut;
        p->u1 = p->u3 = u + w - 1;
        p->tpage = tpage;
        p->v2 = p->v3 = v + h - 1;
        p->x0 = sxy.vx - ax;
        p->y0 = sxy.vy - ay;
        p->x1 = sxy.vx - bx;
        p->y1 = sxy.vy - by;
        p->x2 = sxy.vx + bx;
        p->y2 = sxy.vy + by;
        p->x3 = sxy.vx + ax;
        p->y3 = sxy.vy + ay;
        addPrim(&ot[otz - 0x60], p);
    }
}
