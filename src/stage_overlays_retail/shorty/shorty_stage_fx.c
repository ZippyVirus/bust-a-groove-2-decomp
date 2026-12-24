/* shorty_stage_fx.c -- the scripted effects of BAG2 Shorty's stage overlay (stage kind 5, entry 242 item 0, base
 * 801DB1B8): curtain, ribbons, balloon, beacons, sprite flock, fans, gate leaves, doors, and the textured strips
 * they draw with. How it works ------------ Most effects are one of two kinds of object: - a NODE ANIMATION: the
 * effect turns a model node of the stage (a gate leaf, a fan, a door) by rebuilding its local matrix:
 * Node_RotMatrix(&node->rot, node->local) restores the file rotation, then RotMatrixX/Y adds the animated angle.
 * The executable draws the node as usual (Exe_FrameUpdateB). Example, the gate swing 801DCEA8: angle = 0x180 +
 * 125/2048 * sin(t) with t += 10 * g_FrameStep from 0xC00 to 0x1C00 (one swing, ~6.8 s at 30 fps). - a TEXTURED
 * STRIP (ShortyStrip, 0xCC bytes): 18 points in pairs (left, right) per row, projected in one call to
 * PointList_Project 8001F278 (RTPT, three points at a time) and drawn as a column of POLY_FT4 quads, one per row
 * pair, each sampling the next `vstep` texel rows of one sprite rectangle; quad k is depth-sorted at (sz[2k] +
 * sz[2k + 3]) / 8 - 0x60, i.e. the average depth of its two diagonal corners. The curtain (801E54D4) is a strip
 * under its own matrix (rotation +0xA0, scale +0xA8, position +0x08, composed onto g_CameraView); the three ribbons
 * (801E55A4) are strips in world space whose rows follow a CHAIN: each ribbon drags a 4-link chain (0x24-byte
 * links, 801E5814 + 0x90 i) in which every link takes the previous frame's position of the link in front of it
 * (ShortyChain_Follow 801E0CD8), so the ribbon trails behind the platform like a streamer. All angles are 4096 to
 * the turn; g_SinTable[a & 0xFFF] is sin(a) * 4096 and g_SinTable[(a & 0xFFF) + 0x400] the cosine. "x * 0x19 >> 9"
 * is x * 25/512 (about x / 20.5): the effects scale a unit sine into world units with such fixed-point fractions. */
#include "shorty_stage.h"

typedef struct {
    SVECTOR origin;             /* +0x00 rest position (the curtain's top) */
    SVECTOR pos;                /* +0x08 current position */
    SVECTOR pt[18];             /* +0x10 strip points: row r = pt[2r] (left), pt[2r + 1] (right) */
    SVECTOR rot;                /* +0xA0 */
    VECTOR scale;               /* +0xA8 */
    s16 phase;                  /* +0xB8 */
    s16 rect;                   /* +0xBA sprite rectangle (g_ShortyRects) */
    s16 clut;                   /* +0xBC CLUT row offset (x 0x40) */
    s16 vstep;                  /* +0xBE texel rows per quad */
    s16 rows;                   /* +0xC0 quads drawn */
    s16 pad_c2;                 /* +0xC2 (set 5, not read) */
    s16 pad_c4;                 /* +0xC4 */
    s16 state;                  /* +0xC6 */
    s16 timer;                  /* +0xC8 */
    s16 shade;                  /* +0xCA (its low byte is the ribbons' colour) */
} ShortyStrip;

typedef struct ShortyLink {     /* 0x24 bytes */
    SVECTOR pos;                /* +0x00 */
    SVECTOR prev;               /* +0x08 last frame's position */
    u8 pad10[0x0C];
    struct ShortyLink *front;   /* +0x1C */
    struct ShortyLink *back;    /* +0x20 */
} ShortyLink;

typedef struct { s16 u, v, w, h; } ShortyRect;          /* only the low bytes of u, v, w, h are used */

/* a stage TIM row (0x30 bytes): the uploaded texture's u/v corner, CLUT and texture page */
typedef struct { u8 pad[0x0E]; u8 u, v; u8 pad10[4]; u16 clut; u16 tpage; u8 pad18[0x18]; } TimRow;

extern TimRow g_TimRow55244;            /* 80055244 */
extern TimRow g_TimRow55274;            /* 80055274 */
extern TimRow g_TimRow552A4;            /* 800552A4 */
extern TimRow g_TimRow552D4;            /* 800552D4 */
extern TimRow g_TimRow55FCC;            /* 80055FCC */
extern TimRow g_TimRow56060;            /* 80056060 */
extern ShortyRect g_ShortyRects[];      /* 801E4084 (data) */
extern ShortyRect g_ShortyRectsB[];     /* 801E416C (data) */
extern ShortyRect g_ShortyFireflyRect;  /* 801E4054 (data) */
extern ShortyRect g_ShortyBalloonRects[2];  /* 801E411C (data) */
extern s16 g_ShortyBeaconFrames[8];     /* 801E419C (data) */
extern u16 g_ShortyRibbonWave[3];       /* 801E4194 (data) */

extern u8  g_ShortyFinaleOn;            /* 801E663C */
extern u8  g_ShortyGateSwingOn;         /* 801E663D */
extern u8  g_ShortyFlockState;          /* 801E663E */
extern u8  g_ShortyCurtainOn;           /* 801E663F */
extern u8  g_ShortyRibbonsOn;           /* 801E6640 */
extern u8  g_ShortyBalloonOn;           /* 801E6641 */

extern ShortyStrip g_ShortyCurtain;     /* 801E54D4 */
extern ShortyStrip g_ShortyRibbon[3];   /* 801E55A4 */
extern ShortyLink g_ShortyChain[3][4];  /* 801E5814 */
extern ShortyStrip g_ShortyBalloon;     /* 801E59C4 */
extern SVECTOR g_ShortyBeacon[2][2];    /* 801E5A94 (pos, swing pos) */
extern ShortyLink g_ShortyBeaconChain[8];   /* 801E5AB4 */

typedef struct { s16 x, y, z; } XYZ;
extern XYZ g_ShortyPlatformPos;         /* 801E4A94 */

/* the 32-sprite flock: records of 0x38 bytes from 801E4394 (layout in readable/shorty_sprite.c) */
extern u8 g_ShortyFlock[32][0x38];      /* 801E4394 */
extern s16 g_ShortyFlockGoal[3];        /* 801E4374 (data) */
extern VECTOR g_ShortyFlockOrigin;       /* 801DB1F8 (data) */

/* fans, gate, doors */
extern s32 g_ShortyFanSwayX;            /* 801E41AC (data) */
extern s32 g_ShortyFanSwayY;            /* 801E41B0 (data) */
extern u16 g_ShortyFanPhase;            /* 801E41B4 (data) */
extern s32 g_ShortyFanTurn;             /* 801E41B8 (data) */
extern u16 g_ShortyFanPhase2;           /* 801E41BC (data) */
extern s16 g_ShortyGateAngle;           /* 801E5BD4 */
extern s16 g_ShortyGateLift;            /* 801E5BD6 */
extern u16 g_ShortyGatePhase;           /* 801E5BD8 */
extern u16 g_ShortyGateState;           /* 801E5BDA */
extern u16 g_ShortyGateDelay;           /* 801E5BDC */
extern u16 g_ShortyGateDone;            /* 801E5BDE */
extern s16 g_ShortyDoorAngle;           /* 801E5BF4 */
extern u16 g_ShortyDoorPhase;           /* 801E5BF6 */
extern u16 g_ShortyDoorHold;            /* 801E5BF8 */
extern u16 g_ShortyDoorState;           /* 801E5BFA */
extern u16 g_ShortyBeaconPhase;         /* 801E436A (data) */
extern u16 g_ShortyBeaconFrame;         /* 801E436C (data) */

s32 Stepper(s16 x, s16 y, s16 tx, s16 ty, s16 *out, s16 n);  /* 801DEB10 */
void ShortySprite_Draw(s32 i);                               /* 801E2E64 */
void ShortyFx_FlockMove(s16 i, s16 *goal);                  /* 801DCD40 */
void ShortyFx_ResetFlock(s32 i);                            /* 801DCC10 */
void ShortyFx_InitCurtain(void);                            /* 801DBB84 */
void ShortyFx_InitBalloon(void);                            /* 801DC31C */
void ShortyStrip_DrawRigged(ShortyStrip *s);                /* 801E02E8 */
void ShortyStrip_DrawWorld(ShortyStrip *s);                 /* 801E0718 */
void ShortyChain_Link(ShortyLink *c, SVECTOR *start, s16 n);/* 801E0C50 */
void ShortyChain_Follow(SVECTOR *lead, ShortyLink *c);      /* 801E0CD8 */

#define SIN(a) g_SinTable[(a) & 0xFFF]
#define COS(a) g_SinTable[((a) & 0xFFF) + 0x400]

/* ============================================================================================================ */
/* 801DBB84: the curtain at rest, hanging from locator 20's vertex 0 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 81 words, 60 bytes shorter. */
void ShortyFx_InitCurtain(void)
{
    ShortyStrip *c = &g_ShortyCurtain;
    SVECTOR *v = g_StageObject->node[20].mesh->v;
    s32 i;
    s16 y;

    c->origin.vx = v[0].vx >> 2;
    c->origin.vy = v[0].vy >> 2;
    c->pos.vy = 0x956;
    c->rect = 0x11;
    c->clut = 1;
    c->rows = 8;
    c->origin.vz = v[0].vz >> 2;
    c->timer = 100;
    c->pad_c2 = 5;
    c->vstep = 0x12;
    c->state = 0;
    c->scale.vx = 0x1000;
    c->scale.vy = 0x1000;
    c->scale.vz = 0x1000;
    c->rot.vx = 0;
    c->rot.vy = 0x400;
    c->rot.vz = 0;
    c->phase = 0;
    c->pos.vx = c->origin.vx;
    c->pos.vz = c->origin.vz;
    for (i = 0, y = 0; i < 9; i++, y -= 100) {
        c->pt[2 * i].vx = -100;
        c->pt[2 * i].vy = y;
        c->pt[2 * i].vz = 0;
        c->pt[2 * i + 1].vx = 100;
        c->pt[2 * i + 1].vy = y;
        c->pt[2 * i + 1].vz = 0;
    }
}

/* 801DBCC8: the curtain drops 15 units a frame to its rest height, waits `timer` vblanks, rises back to 0x956 and
 * resets; meanwhile rows 1..7 wave sideways (x = +-100 + sin(phase + 0x300 k) / 64) and the bottom rows copy row 6 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 11 of 111 words, 24 bytes shorter. */
void ShortyFx_Curtain(void)
{
    ShortyStrip *c = &g_ShortyCurtain;
    s32 k;
    s16 *px;
    s32 a;

    if (c->state == 1) {
        s16 t = c->timer - (u16)g_FrameStep;
        c->timer = t;
        if (t < 0) {
            c->timer = 0;
            c->state = 2;
        }
    } else if (c->state < 2) {
        if (c->state == 0) {
            c->pos.vy -= 15;
            if (c->pos.vy < c->origin.vy) {
                c->pos.vy = c->origin.vy;
                c->state = 1;
            }
        }
    } else if (c->state == 2) {
        c->pos.vy += 15;
        if (c->pos.vy > 0x956) {
            ShortyFx_InitCurtain();
            g_ShortyCurtainOn = 0;
        }
    }
    c->phase = (c->phase + 0x40) & 0xFFF;
    px = &c->pt[2].vx;
    a = 0x300;
    for (k = 1; k < 8; k++, a += 0x300, px += 8) {
        px[0] = (SIN(c->phase + a) >> 6) - 100;
        px[4] = (SIN(c->phase + a) >> 6) + 100;
        if (k >= 6) {
            c->pt[14].vx = c->pt[12].vx;
            c->pt[16].vx = c->pt[12].vx;
            c->pt[15].vx = c->pt[13].vx;
            c->pt[17].vx = c->pt[13].vx;
        }
    }
    ShortyStrip_DrawRigged(c);
}

/* 801DBE84: three ribbons above the platform, 4 rows each (x +-150, rows 200 apart), random wave phase, and their
 * three chains */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 33 of 109 words, 4 bytes longer. */
void ShortyFx_InitRibbons(void)
{
    ShortyStrip *r = g_ShortyRibbon;
    s32 i, k;
    s16 y;

    for (i = 0; i < 3; i = (s16)(i + 1), r++) {
        s16 x = g_ShortyPlatformPos.x;
        s16 yy = g_ShortyPlatformPos.y + 1000;
        s16 z;

        r->origin.vx = x;
        r->origin.vy = yy;
        z = g_ShortyPlatformPos.z;
        r->pos.vx = x;
        r->pos.vy = yy;
        r->rect = 0x12;
        r->clut = 2;
        r->rows = 3;
        r->origin.vz = z;
        r->pos.vz = z;
        r->phase = rand() & 0xFFF;
        r->pad_c4 = 0;
        r->vstep = 0x90 / r->rows;
        r->shade = 0;
        r->scale.vx = 0x1000;
        r->scale.vy = 0x1000;
        r->scale.vz = 0x1000;
        r->rot.vx = 0;
        r->rot.vy = 0;
        r->rot.vz = 0;
        for (k = 0, y = 0; k < 4; k++, y -= 200) {
            r->pt[2 * k].vx = -150;
            r->pt[2 * k].vy = y;
            r->pt[2 * k].vz = 0;
            r->pt[2 * k + 1].vx = 150;
            r->pt[2 * k + 1].vy = y;
            r->pt[2 * k + 1].vz = 0;
        }
    }
    ShortyChain_Link(g_ShortyChain[0], (SVECTOR *)r, 4);    /* r = one past the last ribbon: its first words */
    ShortyChain_Link(g_ShortyChain[1], (SVECTOR *)r, 4);
    ShortyChain_Link(g_ShortyChain[2], (SVECTOR *)r, 4);
}

/* 801DC034: state 0 fades the ribbons in (shade +2 to 0x40), 1 flies them round the platform, 2 fades them out.
 * Retail quirk kept: at the finale the "stop" store goes to a fourth ribbon that does not exist (801E58CE, inside
 * chain 1), so the fade-out state is never entered from here. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 15 of 186 words, 4 bytes shorter. */
s32 ShortyFx_Ribbons(void)
{
    ShortyStrip *r = g_ShortyRibbon;
    s32 i, k;

    if (r->state == 1) {
        for (i = 0; i < 3; i = (s16)(i + 1)) {
            u32 a = (u16)r->phase & 0xFFF;
            ShortyLink *l = g_ShortyChain[i];
            s16 dy;

            r->pos.vx = g_ShortyPlatformPos.x + (g_SinTable[a] >> 3);
            r->pos.vy = g_ShortyPlatformPos.y + (SIN(g_ShortyRibbonWave[i]) >> 4) + 0x4B0;
            r->phase = (r->phase + 0x40) & 0xFFF;
            r->pos.vz = g_ShortyPlatformPos.z + (g_SinTable[a + 0x400] >> 2);
            ShortyChain_Follow(&r->pos, l);
            for (k = 0, dy = 0; k < 4; k++, dy += 200, l++) {
                r->pt[2 * k].vx = l->pos.vx - 150;
                r->pt[2 * k + 1].vx = l->pos.vx + 150;
                r->pt[2 * k].vy = l->pos.vy - dy;
                r->pt[2 * k + 1].vy = l->pos.vy - dy;
                r->pt[2 * k].vz = r->pos.vz;
                r->pt[2 * k + 1].vz = r->pos.vz;
            }
            r->shade = (SIN(g_ShortyRibbonWave[i]) >> 6) + 0x40;
            g_ShortyRibbonWave[i] = (g_ShortyRibbonWave[i] + 0x80) & 0xFFF;
            ShortyStrip_DrawWorld(r);
            r++;
        }
        if (g_ShortyFinaleOn == 1)
            r->state = 2;
    } else if (r->state < 2) {
        if (r->state == 0) {
            for (i = 0; i < 3; i = (s16)(i + 1), r++) {
                r->shade += 2;
                if (r->shade > 0x40) {
                    r->shade = 0x40;
                    r->state = 1;
                }
            }
        }
    } else if (r->state == 2) {
        for (i = 0; i < 3; i = (s16)(i + 1), r++) {
            r->shade -= 2;
            if (r->shade < 1) {
                r->shade = 0;
                r->state = 0;
                g_ShortyRibbonsOn = 0;
            }
        }
    }
    return 0;
}

/* 801DC31C: the balloon starts at locator 20's vertex 4 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 6 of 36 words, 16 bytes shorter. */
void ShortyFx_InitBalloon(void)
{
    ShortyStrip *b = &g_ShortyBalloon;
    SVECTOR *v = g_StageObject->node[20].mesh->v;

    b->origin.vx = v[4].vx >> 2;
    b->origin.vy = v[4].vy >> 2;
    b->pos.vy = b->origin.vy;
    b->pos.vx = b->origin.vx;
    b->timer = 100;
    b->pad_c2 = 5;
    b->phase = 0;
    b->origin.vz = v[4].vz >> 2;
    b->pos.vz = b->origin.vz;
}

/* 801DC3AC: the balloon walks (Stepper, 10 steps a frame) toward locator 20's vertex 2 (z - 600), bobbing, drawn as
 * two camera-facing sprites (balloon and basket); on arrival it resets and switches itself off */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 15 of 163 words, 20 bytes shorter. */
void ShortyFx_Balloon(void)
{
    ShortyStrip *b = &g_ShortyBalloon;
    SVECTOR *v = g_StageObject->node[20].mesh->v;
    SVECTOR top, basket, goal;
    s32 arrived;
    u32 a;

    goal.vx = v[2].vx >> 2;
    goal.vy = v[2].vy >> 2;
    goal.vz = (v[2].vz >> 2) - 600;
    arrived = Stepper(b->pos.vx, b->pos.vz, goal.vx, goal.vz, &b->pos.vx, 10);
    a = (u16)b->phase;
    top.vx = b->pos.vx;
    top.vz = b->pos.vz;
    basket.vx = b->pos.vx;
    basket.vz = b->pos.vz;
    b->phase = (b->phase + 100) & 0xFFF;
    b->pos.vy = (b->origin.vy - (s16)(g_SinTable[a & 0xFFF] * 0x19 >> 10)) - 900;
    top.vy = b->pos.vy + (g_SinTable[(a & 0x3FF) * 4] >> 7);
    basket.vy = (b->pos.vy - (g_SinTable[(a & 0x3FF) * 4] >> 7)) - 0xF7;
    Sprite3D_DrawFT4Cam(0x80, 0x80, 0x80, &top, g_TimRow55274.u + g_ShortyBalloonRects[0].u,
                        g_TimRow55274.v + g_ShortyBalloonRects[0].v, g_TimRow55274.clut,
                        g_ShortyBalloonRects[0].w, g_ShortyBalloonRects[0].h, g_TimRow55274.tpage, 0x40, 0,
                        g_OrderingTable + g_StageObject->ot_bias[0] - 6);
    Sprite3D_DrawFT4Cam(0x80, 0x80, 0x80, &basket, g_TimRow55274.u + g_ShortyBalloonRects[1].u,
                        g_TimRow55274.v + g_ShortyBalloonRects[1].v, g_TimRow55274.clut,
                        g_ShortyBalloonRects[1].w, g_ShortyBalloonRects[1].h, g_TimRow55274.tpage, 0x40, 0,
                        g_OrderingTable + g_StageObject->ot_bias[0]);
    if (arrived == 1) {
        ShortyFx_InitBalloon();
        g_ShortyBalloonOn = 0;
    }
}

/* 801DC638: two beacons at locator 20's vertices 1 and 2, and an 8-link chain behind the second */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 51 words, 32 bytes shorter. */
void ShortyFx_InitBeacons(void)
{
    SVECTOR *v = g_StageObject->node[20].mesh->v;
    SVECTOR *b = &g_ShortyBeacon[0][0];
    s32 i;

    for (i = 0; i < 2; i = (s16)(i + 1), b += 2) {
        s16 c = v[1 + i].vx >> 2;
        b[1].vx = c;
        b[0].vx = c;
        c = v[1 + i].vy >> 2;
        b[1].vy = c;
        b[0].vy = c;
        c = v[1 + i].vz >> 2;
        b[1].vz = c;
        b[0].vz = c;
    }
    ShortyChain_Link(g_ShortyBeaconChain, &g_ShortyBeaconChain[0].prev, 8);   /* start: b + 0x18 = 801E5ABC */
}

/* 801DC704: the two beacons, animated sprites (8 frames) with a swaying first beacon, colour pulsing */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 12 of 130 words, 20 bytes shorter. */
s32 ShortyFx_Beacons(void)
{
    u32 a = g_ShortyBeaconPhase;
    SVECTOR *b = &g_ShortyBeacon[0][0];
    s32 i;

    g_ShortyBeaconFrame = (g_ShortyBeaconFrame + 1) & 7;
    g_ShortyBeaconPhase = (g_ShortyBeaconPhase + 0x80) & 0xFFF;
    g_ShortyBeacon[0][1].vz = g_ShortyBeacon[0][0].vz;
    g_ShortyBeacon[0][1].vx = g_ShortyBeacon[0][0].vx + (s16)(g_SinTable[a & 0xFFF] * 0x7D >> 10);
    g_ShortyBeacon[0][1].vy = g_ShortyBeacon[0][0].vy + (s16)(g_SinTable[(a & 0xFFF) + 0x400] * 0x7D >> 10);
    for (i = 0; i < 2; i = (s16)(i + 1), b += 2) {
        ShortyRect *r = &g_ShortyRectsB[g_ShortyBeaconFrames[(s16)g_ShortyBeaconFrame]];

        Sprite3D_DrawFT4Base(0x80, 0x80, 0x80, b, g_TimRow552A4.u + r->u, g_TimRow552A4.v + r->v,
                             g_TimRow552A4.clut + 0x240, r->w, r->h, g_TimRow552A4.tpage,
                             (g_SinTable[g_ShortyBeaconPhase & 0xFFF] >> 8) + 0x90, 2, g_OrderingTable + 0x200);
    }
    return 0;
}

/* ============================================================================================================ */
/* 801DC90C: the flock of 32 sprites. State 0: the fan nodes sway (node 8: x/y tilt from a slow sine); 1: each
 * sprite is reset once, then flies toward a goal 6000 units left of and in front of root object 2; 3: all sprites
 * cleared and the flock idles. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 135 words, 52 bytes shorter. */
void ShortyFx_Flock(void)
{
    s32 i;

    if (g_ShortyFlockState == 1) {
        u8 *f = g_ShortyFlock[0];
        for (i = 0; i < 32; i++, f += 0x38) {
            s16 *st = (s16 *)(f + 0x36);
            if (*st == 0) {
                ShortyFx_ResetFlock(i);
                *st = 1;
            } else if (*st == 1) {
                MATRIX *o = g_StageObject->object;
                g_ShortyFlockGoal[0] = *(s16 *)((u8 *)o + 0x54) - 6000;
                g_ShortyFlockGoal[1] = *(s16 *)((u8 *)o + 0x58);
                g_ShortyFlockGoal[2] = *(s16 *)((u8 *)o + 0x5C) + 6000;
                ShortyFx_FlockMove((s16)i, g_ShortyFlockGoal);
                ShortySprite_Draw(i);
            }
        }
    } else if ((s8)g_ShortyFlockState < 2) {
        if (g_ShortyFlockState == 0) {
            StageNode *n = &g_StageObject->node[8];
            g_ShortyFanSwayX = SIN(g_ShortyFanPhase) * 0x19 >> 9;
            g_ShortyFanSwayY = COS(g_ShortyFanPhase) * 0x19 >> 9;
            g_ShortyFanPhase = (g_ShortyFanPhase + g_FrameStep * 8) & 0xFFF;
            Node_RotMatrix(&n->rot, n->local);
            RotMatrixX(g_ShortyFanSwayX, n->local);
            RotMatrixY(g_ShortyFanSwayY, n->local);
        }
    } else if (g_ShortyFlockState == 3) {
        s16 *st = (s16 *)(g_ShortyFlock[31] + 0x36);
        for (i = 31; i >= 0; i--, st -= 0x1C)
            *st = 0;
        g_ShortyFlockState = 0;
    }
}

/* 801DCB28: the two fans (nodes 9 and 7) turn back and forth, opposite ways: angle = 125/2048 cos(phase) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 53 of 58 words, same size. */
void ShortyFx_Fans(void)
{
    StageNode *n = &g_StageObject->node[9];

    g_ShortyFanTurn = COS(g_ShortyFanPhase2) * 0x7D >> 11;
    g_ShortyFanPhase2 = (g_ShortyFanPhase2 + g_FrameStep * 10) & 0xFFF;
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixY(g_ShortyFanTurn, n->local);
    n = &g_StageObject->node[7];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixY(-g_ShortyFanTurn, n->local);
}

/* 801DCC10: flock sprite i starts at node 8's point (0, -1400, 1600), small, with a delay of 8 i frames */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 29 of 76 words, same size. */
void ShortyFx_ResetFlock(s32 i)
{
    VECTOR p = g_ShortyFlockOrigin;         /* (0, -1400, 1600) in node 8's space */
    VECTOR w;
    u8 *f = g_ShortyFlock[i];
    StageNode *n = &g_StageObject->node[8];

    ApplyMatrixLV(&n->world, &p, &w);
    w.vx += (s16)n->world.t[0];
    w.vy += (s16)n->world.t[1];
    *(s16 *)(f + 0x14) = -0x46;
    *(s16 *)(f + 0x18) = 0x1E;
    *(s16 *)(f + 0x2E) = 0;
    *(s16 *)(f + 0x0C) = w.vx;
    *(s16 *)(f + 0x04) = w.vx;
    *(s16 *)(f + 0x16) = -0xBE;
    *(s16 *)(f + 0x2C) = 0x400;
    *(s32 *)(f + 0x1C) = 0x1000;
    *(s32 *)(f + 0x20) = 0x1000;
    *(s32 *)(f + 0x24) = 0x1000;
    w.vz += (s16)n->world.t[2];
    *(s16 *)(f + 0x34) = (s16)i * 8;
    *(s16 *)(f + 0x30) = 0x78;
    *(s16 *)(f + 0x32) = 0;
    f[0x36] = 0;
    *(s16 *)(f + 0x0E) = w.vy;
    *(s16 *)(f + 0x06) = w.vy;
    *(s16 *)(f + 0x10) = w.vz;
    *(s16 *)(f + 0x08) = w.vz;
}

/* 801DCD40: after its delay a flock sprite walks 60 steps a frame toward the goal (x/z), climbs by its rising speed
 * (+0x16 grows 4 g_FrameStep), spins (+0x2C) and grows (+0x1C..+0x24 by 125 g_FrameStep); once its height falls to
 * 0 or below it stops (the last one, 31, ends the flight: state 3) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 28 of 80 words, 8 bytes longer. */
void ShortyFx_FlockMove(s16 i, s16 *goal)
{
    u8 *f = g_ShortyFlock[i];
    s16 t = *(u16 *)(f + 0x34) - (g_FrameStep & 0xFFFF);

    *(s16 *)(f + 0x34) = t;
    if (t < 1) {
        u32 step;
        s32 y;
        s16 k;

        Stepper(*(s16 *)(f + 0x0C), *(s16 *)(f + 0x10), goal[0], goal[2], (s16 *)(f + 0x0C), 60);
        step = g_FrameStep;
        y = (u32) * (u16 *)(f + 0x0E) - (u32) * (u16 *)(f + 0x16);
        k = (s16)g_FrameStep;
        *(s16 *)(f + 0x0E) = (s16)y;
        *(u16 *)(f + 0x16) += k * 4;
        *(s16 *)(f + 0x2C) += k * 0x2D;
        *(s32 *)(f + 0x1C) += step * 0x7D;
        *(s32 *)(f + 0x24) += step * 0x7D;
        *(s32 *)(f + 0x20) += step * 0x7D;
        if ((s16)y < 1) {
            *(s16 *)(f + 0x14) = 0;
            *(s16 *)(f + 0x16) = 0;
            *(s16 *)(f + 0x18) = 0;
            *(s16 *)(f + 0x32) = 1;
            if (i == 31)
                g_ShortyFlockState = 3;
        }
    }
}

/* 801DCE78 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 16 words, 16 bytes longer. */
void ShortyFx_InitGateSwing(void)
{
    g_ShortyGatePhase = 0xC00;
    g_ShortyGateAngle = 0;
    g_ShortyGateState = 1;
    g_ShortyGateLift = 0;
    g_ShortyGateDone = 0;
    g_ShortyGateDelay = 0x60;
}

/* 801DCEA8: the gate's three leaves (nodes 11, 12, 13) swing open once: sound 0x5500 at the start of each swing */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 133 words, 40 bytes longer. */
void ShortyFx_GateSwing(void)
{
    StageNode *n;

    if (g_ShortyGateState == 0) {
        Sfx_Play(0x5500, -1, -1, -1);
        g_ShortyGateState = 1;
    } else if (g_ShortyGateState != 1) {
        goto draw;
    }
    {
        s16 d = g_ShortyGateDelay - (g_FrameStep & 0xFFFF);
        u32 a = g_ShortyGatePhase;
        s16 next;

        g_ShortyGateDelay = d;
        if (d < 1 && g_ShortyGateDone == 0) {
            g_ShortyGateDelay = 0;
            g_ShortyGateDone = 1;
            g_ShortyGateState = 0;
        }
        next = a + g_FrameStep * 10;
        g_ShortyGatePhase = next;
        g_ShortyGateLift = (s16)(g_SinTable[a & 0xFFF] * 0x19 >> 9) + 200;
        g_ShortyGateAngle = (s16)(g_SinTable[a & 0xFFF] * 0x7D >> 11);
        if (next - 0xC00 > 0xFFF) {
            g_ShortyGatePhase = 0xC00;
            g_ShortyGateState = 1;
            g_ShortyGateDone = 0;
            g_ShortyGateDelay = 0x60;
            g_ShortyGateSwingOn = 0;
        }
    }
draw:
    n = &g_StageObject->node[11];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixX(g_ShortyGateAngle + 0x180, n->local);
    n = &g_StageObject->node[12];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixX(-0x180 - g_ShortyGateAngle, n->local);
    n = &g_StageObject->node[13];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixX(g_ShortyGateLift, n->local);
}

/* 801DD400 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 9 words, 8 bytes longer. */
void ShortyFx_InitDoors(void)
{
    g_ShortyDoorAngle = 0;
    g_ShortyDoorPhase = 0;
    g_ShortyDoorHold = 0;
    g_ShortyDoorState = 0;
}

/* 801DD41C: the finale doors (nodes 29 and 24) open to sin(phase)/4 (phase 0 -> 0x400: a quarter turn), hold 500
 * vblanks, close (phase 0x400 -> 0x800), then the finale ends */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 121 words, 16 bytes longer. */
void ShortyFx_Doors(void)
{
    StageNode *n;

    if (g_ShortyDoorState == 1) {
        u32 a = g_ShortyDoorPhase;
        s16 next = a + g_FrameStep * 8;
        g_ShortyDoorPhase = next;
        g_ShortyDoorAngle = g_SinTable[a & 0xFFF] >> 2;
        if (next > 0x3FF) {
            g_ShortyDoorHold = 500;
            g_ShortyDoorState = 2;
        }
    } else if (g_ShortyDoorState < 2) {
        if (g_ShortyDoorState == 0) {
            Sfx_Play(0x5501, -1, -1, -1);
            g_ShortyDoorState = 1;
        }
    } else if (g_ShortyDoorState == 2) {
        s16 h = g_ShortyDoorHold - (g_FrameStep & 0xFFFF);
        g_ShortyDoorHold = h;
        if (h < 1)
            g_ShortyDoorState = 3;
    } else if (g_ShortyDoorState == 3) {
        u32 a = g_ShortyDoorPhase;
        s16 next = a + g_FrameStep * 8;
        g_ShortyDoorPhase = next;
        g_ShortyDoorAngle = g_SinTable[a & 0xFFF] >> 2;
        if (next > 0x7FF) {
            g_ShortyDoorPhase = 0;
            g_ShortyFinaleOn = 0;
            g_ShortyDoorState = 0;
        }
    }
    n = &g_StageObject->node[29];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixY(g_ShortyDoorAngle, n->local);
    n = &g_StageObject->node[24];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixY(-g_ShortyDoorAngle, n->local);
}

/* ============================================================================================================ */
/* 801E02E8: draw a strip under its own matrix: RotMatrixYXZ(rot), scale, position, composed onto the camera */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 76 of 268 words, 148 bytes shorter. */
void ShortyStrip_DrawRigged(ShortyStrip *s)
{
    s32 sxy[18], sz[18];
    MATRIX view, m;
    s32 i;

    m = g_IdentityMatrix;                   /* the copy covers the 3x3 part (+0x00..+0x13) */
    view = g_CameraView;
    m.t[0] = s->pos.vx;
    m.t[1] = s->pos.vy;
    m.t[2] = s->pos.vz;
    RotMatrixYXZ(&s->rot, &m);
    Matrix_ScaleL(&m, &s->scale);
    CompMatrix(&view, &m, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    PointList_Project(s->pt, sxy, sz, 18);
    for (i = 0; i < s->rows; i = (s16)(i + 1)) {
        POLY_FT4 *p = (POLY_FT4 *)g_PrimNext;
        ShortyRect *r;
        s32 dv = (s16)(i * s->vstep);
        u32 depth;

        if (i == s->rows - 1)
            dv = (s16)(i * s->vstep - 1);
        g_PrimNext += sizeof(POLY_FT4);
        SetPolyFT4(p);
        p->r0 = p->g0 = p->b0 = 0x80;
        p->clut = g_TimRow55274.clut + s->clut * 0x40;
        p->tpage = g_TimRow55274.tpage;
        r = &g_ShortyRects[s->rect];
        p->u0 = g_TimRow55274.u + (u8)r->u;
        p->v0 = g_TimRow55274.v + (u8)r->v + dv;
        p->u1 = (u8)r->w + g_TimRow55274.u + (u8)r->u - 1;
        p->v1 = g_TimRow55274.v + (u8)r->v + dv;
        p->u2 = g_TimRow55274.u + (u8)r->u;
        p->v2 = (u8)s->vstep + g_TimRow55274.v + (u8)r->v + dv;
        p->u3 = (u8)r->w + g_TimRow55274.u + (u8)r->u - 1;
        p->v3 = (u8)s->vstep + g_TimRow55274.v + (u8)r->v + dv;
        depth = ((sz[2 * i] + sz[2 * i + 3]) >> 3) - 0x60;
        if (depth < 0x1000) {
            *(s32 *)&p->x0 = sxy[2 * i];
            *(s32 *)&p->x1 = sxy[2 * i + 1];
            *(s32 *)&p->x2 = sxy[2 * i + 2];
            *(s32 *)&p->x3 = sxy[2 * i + 3];
            ot_link(g_OrderingTable + depth + g_StageObject->ot_bias[0], p);
        }
    }
}

/* 801E0718: draw a strip in world space (the camera matrix), semi-transparent, shaded by +0xCA */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 21 of 217 words, 132 bytes shorter. */
void ShortyStrip_DrawWorld(ShortyStrip *s)
{
    s32 sxy[18], sz[18];
    s32 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    PointList_Project(s->pt, sxy, sz, 18);
    for (i = 0; i < s->rows; i = (s16)(i + 1)) {
        POLY_FT4 *p = (POLY_FT4 *)g_PrimNext;
        ShortyRect *r;
        s32 dv = (s16)(i * s->vstep);
        u32 depth;
        u8 c = *(u8 *)&s->shade;

        if (i == s->rows - 1)
            dv = (s16)(i * s->vstep - 1);
        g_PrimNext += sizeof(POLY_FT4);
        SetPolyFT4(p);
        SetSemiTrans(p, 1);
        p->r0 = c;
        p->g0 = c;
        p->b0 = c;
        p->clut = g_TimRow55274.clut + s->clut * 0x40;
        p->tpage = g_TimRow55274.tpage | 0x20;
        r = &g_ShortyRects[s->rect];
        p->u0 = g_TimRow55274.u + (u8)r->u;
        p->v0 = g_TimRow55274.v + (u8)r->v + dv;
        p->u1 = (u8)r->w + g_TimRow55274.u + (u8)r->u - 1;
        p->v1 = g_TimRow55274.v + (u8)r->v + dv;
        p->u2 = g_TimRow55274.u + (u8)r->u;
        p->v2 = (u8)s->vstep + g_TimRow55274.v + (u8)r->v + dv;
        p->u3 = (u8)r->w + g_TimRow55274.u + (u8)r->u - 1;
        p->v3 = (u8)s->vstep + g_TimRow55274.v + (u8)r->v + dv;
        depth = ((sz[2 * i] + sz[2 * i + 3]) >> 3) - 0x60;
        if (depth < 0x1000) {
            *(s32 *)&p->x0 = sxy[2 * i];
            *(s32 *)&p->x1 = sxy[2 * i + 1];
            *(s32 *)&p->x2 = sxy[2 * i + 2];
            *(s32 *)&p->x3 = sxy[2 * i + 3];
            ot_link(g_OrderingTable + depth, p);
        }
    }
}

/* 801E0C50: link n chain records (front/back pointers) and place them all at `start` */
void ShortyChain_Link(ShortyLink *c, SVECTOR *start, s16 n)
{
    s32 i;

    for (i = 0; i < n; i = (s16)(i + 1), c++) {
        c->front = i == 0 ? 0 : c - 1;
        c->back = i == n - 1 ? 0 : c + 1;
        c->pos.vx = start->vx;
        c->pos.vy = start->vy;
        c->pos.vz = start->vz;
    }
}

/* 801E0CD8: the head takes the leader's position; every following link takes the previous frame's position of the
 * link in front of it (one frame of delay per link) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 40 words, 8 bytes longer. */
void ShortyChain_Follow(SVECTOR *lead, ShortyLink *c)
{
    ShortyLink *l;

    c->pos.vx = lead->vx;
    c->prev.vx = lead->vx;
    c->pos.vy = lead->vy;
    c->prev.vy = lead->vy;
    c->pos.vz = lead->vz;
    c->prev.vz = lead->vz;
    for (l = c->back; l; l = l->back) {
        ShortyLink *f = l->front;
        l->prev.vx = l->pos.vx;
        l->prev.vy = l->pos.vy;
        l->prev.vz = l->pos.vz;
        l->pos.vx = f->prev.vx;
        l->pos.vy = f->prev.vy;
        l->pos.vz = f->prev.vz;
    }
}
