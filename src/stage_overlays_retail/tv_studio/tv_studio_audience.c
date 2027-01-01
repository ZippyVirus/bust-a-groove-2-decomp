/*
 * tv_studio_audience.c -- the 50 people around the floor of the ending TV studio (stage 12, BUST2.BIN entry 245 item 0,
 * 801DB1B8): their three ways to move and the drawing of one person. Retail reconstruction.
 *
 *   801DE970  Studio_AudiencePose1     everybody sways; also gives each person a picture, a ring and a bob
 *   801DEB24  Studio_AudiencePose2     the same, faster
 *   801DEBE8  Studio_AudiencePose3     the people with pictures 4 and 5 stand still, all others move
 *   801DECD8  Studio_DrawPerson
 *
 * A person is three flat pictures: the trunk and two parts that turn on it. Each part has its own corners (in the part's
 * own space), a joint on the trunk and a cell of the picture sheet. Studio_DrawAudienceFront (tv_studio_stage.c) steps the
 * angles set up here and draws the 50 people.
 */
#include "tv_studio_stage.h"

typedef struct { u8 u, v; u16 w, h; } PersonCell;

extern s8 g_StudioPersonPalette[];              /* 801E7D74: per picture, palette rows below the sheet's own */
extern u8 g_StudioBobStart[];                   /* 801E7D80: 10 */
extern u8 g_StudioPerson[];                     /* 801E7D8C: 50 */
extern s8 g_StudioPersonRing[];                 /* 801E7DC0: 50 */
extern PersonCell g_StudioPersonCell[][3];      /* 801E7DF4: per picture: trunk, body, head */
extern s16 g_StudioSlowStep[];                  /* 801E7EA8: per picture */
extern SVECTOR g_StudioTrunkQuad[][4];          /* 801E7EBC */
extern SVECTOR g_StudioBodyQuad[][4];           /* 801E7FFC */
extern SVECTOR g_StudioHeadQuad[][4];           /* 801E813C */
extern SVECTOR g_StudioBodyJoint[];             /* 801E827C */
extern SVECTOR g_StudioHeadJoint[];             /* 801E82CC */

#define RAISES_ARMS(p) ((p) != 4 && (p) != 5)

void Studio_AudiencePose1(void)                                         /* 801DE970 */
{
    StudioState *st = &g_Studio;
    s16 i;

    for (i = 0; i < 50; i++) {
        st->person[i] = g_StudioPerson[i];
        st->bobWait[i] = g_StudioBobStart[i % 10];
        st->bobRest[i] = 1;
        st->bobDown[i] = 0;
        st->bob[i] = 0;
        st->ring[i] = g_StudioPersonRing[i];
        if (RAISES_ARMS(st->person[i])) {
            st->body[i].swing.mode = 1;
            st->body[i].swing.back = 0;
            st->body[i].swing.angle = -0x500;
            st->body[i].swing.step = -0x60;
            st->body[i].swing.end = -0x780;
            st->body[i].swing.start = -0x500;
            st->head[i].swing.mode = 1;
            st->head[i].swing.back = 0;
            st->head[i].swing.angle = 0x500;
            st->head[i].swing.step = 0x60;
            st->head[i].swing.end = 0x780;
            st->head[i].swing.start = 0x500;
        } else {
            st->body[i].swing.mode = 1;
            st->body[i].swing.back = 0;
            st->body[i].swing.angle = -0x200;
            st->body[i].swing.step = -0x40;
            st->body[i].swing.end = -0x200;
            st->body[i].swing.start = 0;
            st->head[i].swing.mode = 1;
            st->head[i].swing.back = 0;
            st->head[i].swing.angle = 0x200;
            st->head[i].swing.step = 0x40;
            st->head[i].swing.end = 0x200;
            st->head[i].swing.start = 0;
        }
    }
}

void Studio_AudiencePose2(void)                                         /* 801DEB24 */
{
    StudioState *st = &g_Studio;
    s16 i;

    for (i = 0; i < 50; i++) {
        if (RAISES_ARMS(st->person[i])) {
            st->body[i].swing.mode = 1;
            st->body[i].swing.back = 0;
            st->body[i].swing.angle = -0x500;
            st->body[i].swing.step = -0x80;
            st->body[i].swing.end = -0x780;
            st->body[i].swing.start = -0x500;
            st->head[i].swing.mode = 1;
            st->head[i].swing.back = 0;
            st->head[i].swing.angle = 0x500;
            st->head[i].swing.step = 0x80;
            st->head[i].swing.end = 0x780;
            st->head[i].swing.start = 0x500;
        } else {
            st->body[i].swing.step = -0x80;
            st->head[i].swing.step = 0x80;
        }
    }
}

void Studio_AudiencePose3(void)                                         /* 801DEBE8 */
{
    StudioState *st = &g_Studio;
    s16 i;

    for (i = 0; i < 50; i++) {
        if (RAISES_ARMS(st->person[i])) {
            st->body[i].swing.mode = 1;
            st->body[i].swing.back = 0;
            st->body[i].swing.angle = -0x500;
            st->body[i].swing.step = g_StudioSlowStep[st->person[i]];
            st->body[i].swing.end = -0x780;
            st->body[i].swing.start = -0x500;
            st->head[i].swing.mode = 1;
            st->head[i].swing.back = 0;
            st->head[i].swing.angle = 0x100;
            st->head[i].swing.step = 8;
            st->head[i].swing.end = 0x140;
            st->head[i].swing.start = 0xC0;
        } else {
            st->body[i].swing.mode = 0;
            st->body[i].swing.angle = 0;
            st->body[i].swing.step = 0;
            st->head[i].swing.mode = 0;
            st->head[i].swing.angle = 0;
            st->head[i].swing.step = 0;
        }
    }
}

#define setTrans(m, a) ((m)->t[0] = (a).vx, (m)->t[1] = (a).vy, (m)->t[2] = (a).vz)

/* Project the four corners of one part and, unless it is too near, too far or behind the camera, make its packet. */
#define DRAW_PART(quad, part, nearer)                                                                               \
    p = (POLY_FT4 *)g_PrimNext;                                                                                     \
    q = quad[person];                                                                                               \
    z = RotTransPers4(q, q + 1, q + 2, q + 3,                                                                       \
                      (s32 *)&p->x0, (s32 *)&p->x1, (s32 *)&p->x2, (s32 *)&p->x3, &depth, &flag) - 0x60;            \
    if ((u32)z < 0x1000 && flag >= 0) {                                                                             \
        cell = &g_StudioPersonCell[person][part];                                                                   \
        g_PrimNext += sizeof(POLY_FT4);                                                                             \
        SetPolyFT4(p);                                                                                              \
        SetSemiTrans(p, 1);                                                                                         \
        p->r0 = r; p->g0 = g; p->b0 = b;                                                                            \
        p->clut = spr->clut + g_StudioPersonPalette[person] * 0x40;                                                 \
        p->tpage = spr->tpage;                                                                                      \
        p->u2 = p->u0 = spr->u + cell->u;                                                                           \
        p->u3 = p->u1 = spr->u + cell->u + cell->w - 1;                                                             \
        p->v1 = p->v0 = spr->v + cell->v;                                                                           \
        p->v3 = p->v2 = spr->v + cell->v + cell->h - 1;                                                             \
        addPrim(&g_OrderingTable[z - nearer], p);                                                                   \
    }

/*
 * The person's own matrix (turn and height) carries the two joints. A person whose feet are off the screen is left out:
 * the margin around the 512 x 240 screen is 0x24000 / depth, so it is wider for near people, who are larger.
 */
void Studio_DrawPerson(s32 person, SVECTOR *at, VECTOR *scale, s32 turn, SVECTOR *body, SVECTOR *head)  /* 801DECD8 */
{
    MATRIX stand, bodyTurn, headTurn, place, view;
    DVECTOR sxy;
    s32 depth, flag;
    s32 r, g, b, z, near0, edge;
    SpriteRecord *spr;
    POLY_FT4 *p;
    SVECTOR *q;
    PersonCell *cell;

    r = g_Studio.tint->r;
    g = g_Studio.tint->g;
    b = g_Studio.tint->b;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    near0 = RotTransPers(at, (s32 *)&sxy, &depth, &flag);
    if ((u32)(near0 - 0x60) < 0x1000 && flag >= 0) {
        edge = 0x24000 / near0;
        if (sxy.vx > -edge && sxy.vx < edge + 0x200 && sxy.vy > -edge && sxy.vy < edge + 0xF0) {
            spr = &g_StageSprites[1];
            CopyMatrix(&stand, &g_IdentityMatrix);
            RotMatrixY(turn, &stand);
            setTrans(&stand, *at);
            Matrix_ScaleRows(&stand, scale);
            RotMatrixZYX(body, &bodyTurn);
            setTrans(&bodyTurn, g_StudioBodyJoint[person]);
            RotMatrixZYX(head, &headTurn);
            setTrans(&headTurn, g_StudioHeadJoint[person]);

            CompMatrix(&g_CameraView, &stand, &place);
            SetRotMatrix(&place);
            SetTransMatrix(&place);
            DRAW_PART(g_StudioTrunkQuad, 0, 0x44)

            CompMatrix(&stand, &bodyTurn, &place);
            CompMatrix(&g_CameraView, &place, &view);
            SetRotMatrix(&view);
            SetTransMatrix(&view);
            DRAW_PART(g_StudioBodyQuad, 1, 0x22)

            CompMatrix(&stand, &headTurn, &place);
            CompMatrix(&g_CameraView, &place, &view);
            SetRotMatrix(&view);
            SetTransMatrix(&view);
            DRAW_PART(g_StudioHeadQuad, 2, 0x22)
        }
    }
}
