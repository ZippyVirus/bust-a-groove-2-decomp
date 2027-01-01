/*
 * scenery.c -- the two large scenery routines of Robo-Z Gold's stage (stage kind 11; BUST2.BIN entry 241
 * item 0, DBI_ body at 801DB1B8, body sha1 9dbf7b82..79aa), both called once a frame by the pre-draw pass 801DB990.
 * RETAIL RECONSTRUCTION. Behaviour checked against the retail
 * bytes with BAG2CE's tools/test_giant_footsteps_decomp.py; the words do not match yet (see NONMATCHING below).
 *
 * Scenery_Draw only draws: 42 two-colour lines, 53 grey lines, 9 billboards, 6 sprites, 44 textured quads and the
 * pulsing lights. GroundGrids_Update draws six coloured grids and runs a ripple over the sixth: a 9 x 9 height field
 * whose 7 x 7 inner points are pulled towards the mean of their eight neighbours (sum / 4 - previous height, the usual
 * two-step wave equation), started by a bump of 2000 / 3000 / 2000 at one edge. The grids keep their packets in a buffer
 * of their own (pointer at 801E6818), one half per display buffer, so g_PrimNext does not move.
 */
typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;

typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;
typedef struct { unsigned addr : 24; unsigned len : 8; } P_TAG;

typedef struct { u32 tag; u8 r0, g0, b0, code; u32 xy0, xy1; } LINE_F2;
typedef struct { u32 tag; u8 r0, g0, b0, code; u32 xy0; u8 r1, g1, b1, pad; u32 xy1; } LINE_G2;
typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    u32 xy0; u8 u0, v0; u16 clut;
    u32 xy1; u8 u1, v1; u16 tpage;
    u32 xy2; u8 u2, v2; u16 pad1;
    u32 xy3; u8 u3, v3; u16 pad2;
} POLY_FT4;

typedef struct { u8 pad00[0xE]; u8 u, v; u8 pad10[4]; u16 clut, tpage; } StageTexture;
typedef struct { u16 u0, v0, u1, v1; } TextureRect;
typedef struct { SVECTOR a, b, spin; s16 pad18[2]; s16 hidden; s16 pad1e; } SceneryLine;          /* 0x20 */
typedef struct { SVECTOR at, scale; u8 pad10[0xA]; s16 image; s16 hidden; s16 pad1e; } SceneryBoard; /* 0x20 */
typedef struct { SVECTOR at; u8 pad08[0x10]; } SceneryItem;                                     /* 0x18 */
typedef struct { u8 pad00[4]; SVECTOR *vertex; } ModelPart;
typedef struct { u8 pad00[0x19FC]; ModelPart *part; } StageModel;
typedef struct { u8 pad00[0x20]; StageModel *model; } StageObject;

extern u8 *g_PrimNext;                  /* 80052E10 */
extern u32 *g_OrderingTable;            /* 8006EE88 */
extern MATRIX g_CameraView;             /* 8005E4D0 */
extern StageObject *g_StageObject;      /* 8008A2C8 */
extern StageTexture g_SceneryTexture;   /* 80055E14 */
extern const MATRIX g_IdentityMatrix;   /* 801DB1F8 */
extern TextureRect g_BoardRects[];      /* 801E6414 u1, v1 are the far corner */
extern TextureRect g_QuadRect;          /* 801E6444 u1, v1 are width and height */
extern TextureRect g_SpriteRect;        /* 801E649C */
extern SceneryLine g_SceneryLines[42];  /* 801E809C */
extern SceneryBoard g_SceneryBoards[9]; /* 801E85DC */
extern SceneryItem g_SceneryQuads[44];  /* 801E86FC */
extern SceneryItem g_ScenerySprites[6]; /* 801E8B1C */
extern u8 g_LinesTumble;                /* 801EA054 */

extern s16 g_Ripple[3][9][9];           /* 801E660C [0] height, [1] velocity, [2] previous height */
extern s16 g_RippleHeightPage;          /* 801E67F2 */
extern s16 g_RippleVelocityPage;        /* 801E67F4 */
extern s16 g_RippleTick;                /* 801E67F8 */
extern s16 g_RippleStarted;             /* 801E67FC */
extern u8 g_RippleOn;                   /* 801EA051 */
extern SVECTOR g_PoolPoints[9][9];      /* 801E6BEC */
extern s16 g_PoolShade[9][9];           /* 801E6E74 */
extern s16 g_PoolHoles[9][9];           /* 801E705C 1 = this point is black */
typedef struct { SVECTOR point[5][5]; s16 shade[5][5]; u8 pad[0x66]; s16 holes[5][5]; s16 pad2; } GroundGrid; /* 0x194 */
extern GroundGrid g_GroundGrids[5];     /* 801E710C */

void SetRotMatrix(MATRIX *m);                                           /* 80045F4C */
void SetTransMatrix(MATRIX *m);                                         /* 80045FDC */
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m);                               /* 8004685C */
MATRIX *CompMatrix(MATRIX *a, MATRIX *b, MATRIX *out);                  /* 8004572C */
int RotTransPers(SVECTOR *v, u32 *xy, s32 *p, s32 *flag);               /* 800460AC */
int RotTransPers3(SVECTOR *a, SVECTOR *b, SVECTOR *c, u32 *xa, u32 *xb, u32 *xc, s32 *p, s32 *flag); /* 800460DC */
void PointList_Project(SVECTOR *v, u32 *xy, s32 *z, int count);         /* 8001F278 */
void SetLineF2(LINE_F2 *p);                                             /* 8004AF0C */
void SetLineG2(LINE_G2 *p);                                             /* 8004AF2C */
void SetPolyFT4(POLY_FT4 *p);                                           /* 8004AE6C */
/* colour, place, first texel, palette, last texel, page, scale or size, flags, ordering table */
void Scenery_DrawBoard(int, int, int, SVECTOR *, int, int, int, int, int, int, SVECTOR *, int, int, u32 *); /* 801E0C24 */
void Scenery_DrawSprite(int, int, int, SVECTOR *, int, int, int, int, int, int, int, int, int, u32 *); /* 801DFE54 */
void SceneryLights_Draw(void);                                          /* 801E229C */
void ColourGrid_Draw(SVECTOR *points, s16 *shade, int log2_columns, int log2_rows, int slot, s16 *holes); /* 801DF9E4 */

#define LINK(p, slot) do { u32 *o_ = &g_OrderingTable[slot]; \
    ((P_TAG *)(p))->addr = ((P_TAG *)o_)->addr; ((P_TAG *)o_)->addr = (u32)(p); } while (0)

static LINE_G2 *NewSceneryLine(void)
{
    LINE_G2 *p = (LINE_G2 *)g_PrimNext;

    g_PrimNext = (u8 *)(p + 1);
    SetLineG2(p);
    p->r0 = p->g0 = p->b0 = 0x46;
    p->r1 = 0x6C;
    p->g1 = 0xEB;
    p->b1 = 0x6C;
    return p;
}

/* NONMATCHING: written for behaviour; the retail routine keeps its stack addresses in spilled pointers. */
void Scenery_Draw(void)                                                 /* 801DE26C */
{
    SVECTOR rail[54], corner[176];
    u32 xy[176];
    s32 z[176];
    s32 p_, flag, i, depth;
    SVECTOR *vertex;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 42; i++) {
        SceneryLine *line = &g_SceneryLines[i];
        LINE_G2 *p;

        if (g_LinesTumble == 0) {
            p = NewSceneryLine();
            depth = RotTransPers3(&line->a, &line->b, &line->b, &p->xy0, &p->xy1, &p->xy1, &p_, &flag) - 0x60;
        } else {
            MATRIX turn, view;
            SVECTOR a, b;

            if (line->hidden == 1)
                continue;
            turn = g_IdentityMatrix;
            view = g_CameraView;
            RotMatrixZYX(&line->spin, &turn);
            turn.t[0] = (line->a.vx + line->b.vx) >> 1;                 /* turn about the middle of the line */
            turn.t[1] = (line->a.vy + line->b.vy) >> 1;
            turn.t[2] = (line->a.vz + line->b.vz) >> 1;
            CompMatrix(&view, &turn, &view);
            SetRotMatrix(&view);
            SetTransMatrix(&view);
            a.vx = line->a.vx - turn.t[0];
            a.vy = line->a.vy - turn.t[1];
            a.vz = line->a.vz - turn.t[2];
            b.vx = line->b.vx - turn.t[0];
            b.vy = line->b.vy - turn.t[1];
            b.vz = line->b.vz - turn.t[2];
            p = NewSceneryLine();
            RotTransPers(&a, &p->xy0, &p_, &flag);
            depth = RotTransPers(&b, &p->xy1, &p_, &flag) - 0x60;
        }
        if ((u32)depth < 0x1000)
            LINK(p, depth);
    }

    /* A rail of 27 model points and the same outline 150 behind point 36. */
    vertex = g_StageObject->model->part->vertex;
    for (i = 0; i < 27; i++) {
        rail[i].vx = rail[i + 27].vx = vertex[i].vx;
        rail[i].vy = rail[i + 27].vy = vertex[i].vy;
        rail[i].vz = vertex[i].vz;
        rail[i + 27].vz = vertex[36].vz - 150;
    }
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    PointList_Project(rail, xy, z, 54);
    for (i = 0; i < 53; i++) {
        LINE_F2 *p = (LINE_F2 *)g_PrimNext;

        g_PrimNext = (u8 *)(p + 1);
        SetLineF2(p);
        p->r0 = p->g0 = p->b0 = 0x46;
        depth = ((z[i] + z[i + 1]) >> 3) - 0x60;
        if (i != 26 && (u32)depth < 0x1000) {                           /* 26 would join the two outlines */
            p->xy0 = xy[i];
            p->xy1 = xy[i + 1];
            LINK(p, depth);
        }
    }

    for (i = 0; i < 9; i++) {
        SceneryBoard *board = &g_SceneryBoards[i];
        TextureRect *rect = &g_BoardRects[board->image];

        if (board->hidden != 1)
            Scenery_DrawBoard(0x80, 0x80, 0x80, &board->at, g_SceneryTexture.u + (u8)rect->u0,
                              g_SceneryTexture.v + (u8)rect->v0, g_SceneryTexture.clut + 0x100,
                              (s16)(g_SceneryTexture.u + rect->u1), (s16)(g_SceneryTexture.v + rect->v1),
                              g_SceneryTexture.tpage, &board->scale, 0x400, 0, g_OrderingTable);
    }
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 6; i++)
        Scenery_DrawSprite(0x80, 0x80, 0x80, &g_ScenerySprites[i].at, g_SceneryTexture.u + (u8)g_SpriteRect.u0,
                           g_SceneryTexture.v + (u8)g_SpriteRect.v0, g_SceneryTexture.clut + 0xC0,
                           (s16)(g_SceneryTexture.u + g_SpriteRect.u1), (s16)(g_SceneryTexture.v + g_SpriteRect.v1),
                           g_SceneryTexture.tpage, 0x40, 0x5A, 0, g_OrderingTable);

    for (i = 0; i < 44; i++) {
        SVECTOR *at = &g_SceneryQuads[i].at, *v = &corner[i * 4];

        v[0].vx = v[2].vx = at->vx - 0x20;
        v[1].vx = v[3].vx = at->vx + 0x20;
        v[0].vy = v[1].vy = at->vy + 0x20;
        v[2].vy = v[3].vy = at->vy - 0x20;
        v[0].vz = v[1].vz = v[2].vz = v[3].vz = at->vz;
    }
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    PointList_Project(corner, xy, z, 176);
    for (i = 0; i < 44; i++) {
        POLY_FT4 *p = (POLY_FT4 *)g_PrimNext;

        g_PrimNext = (u8 *)(p + 1);
        SetPolyFT4(p);
        depth = ((z[i] + z[i * 4 + 3]) >> 3) - 0x60;                    /* retail quirk: z[i], not z[i * 4] */
        if ((u32)depth < 0x1000) {
            p->r0 = p->g0 = p->b0 = 0x80;
            p->u0 = p->u2 = g_SceneryTexture.u + g_QuadRect.u0;
            p->v0 = p->v1 = g_SceneryTexture.v + g_QuadRect.v0;
            p->clut = g_SceneryTexture.clut + 0x40;
            p->u1 = p->u3 = g_SceneryTexture.u + g_QuadRect.u0 + g_QuadRect.u1 - 1;
            p->tpage = g_SceneryTexture.tpage;
            p->v2 = p->v3 = g_SceneryTexture.v + g_QuadRect.v0 + g_QuadRect.v1 - 1;
            p->xy0 = xy[i * 4];
            p->xy1 = xy[i * 4 + 1];
            p->xy2 = xy[i * 4 + 2];
            p->xy3 = xy[i * 4 + 3];
            LINK(p, depth - 0x60);
        }
    }
    SceneryLights_Draw();
}

/* NONMATCHING: written for behaviour. */
void GroundGrids_Update(void)                                           /* 801DF2E4 */
{
    int i, j;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 5; i++)
        ColourGrid_Draw(g_GroundGrids[i].point[0], g_GroundGrids[i].shade[0], 2, 2, i,
                        g_GroundGrids[i].holes[0]);
    ColourGrid_Draw(g_PoolPoints[0], g_PoolShade[0], 3, 3, 5, g_PoolHoles[0]);

    if (g_RippleOn == 0)
        g_RippleStarted = 0;
    if (g_RippleOn == 1 && g_RippleStarted == 0) {
        g_Ripple[0][1][3] = 2000;
        g_Ripple[0][1][4] = 3000;
        g_Ripple[0][1][5] = 2000;
        g_RippleStarted = 1;
        g_RippleTick = 0;
    }
    if (g_RippleTick == 0) {                                            /* new velocities every 4th frame */
        g_RippleHeightPage = 0;
        g_RippleVelocityPage = 1;
        for (i = 1; i < 8; i++) {
            for (j = 1; j < 8; j++) {
                s16 (*h)[9] = g_Ripple[0];
                s16 mean = (h[i - 1][j - 1] + h[i - 1][j] + h[i - 1][j + 1] + h[i][j - 1] + h[i][j + 1]
                            + h[i + 1][j - 1] + h[i + 1][j] + h[i + 1][j + 1]) >> 2;
                s16 next = mean - g_Ripple[2][i][j];

                g_Ripple[2][i][j] = h[i][j];
                g_Ripple[1][i][j] = (next - h[i][j]) >> 2;
            }
        }
    }
    for (i = 1; i < 8; i++) {
        for (j = 1; j < 8; j++) {
            SVECTOR *point = &g_PoolPoints[i][j];

            point->vy += g_Ripple[g_RippleVelocityPage][i][j];
            if (point->vy < 0)
                point->vy = 0;
            g_Ripple[g_RippleHeightPage][i][j] = point->vy;
            g_PoolShade[i][j] = point->vy >> 4;
        }
    }
    g_RippleTick = (g_RippleTick + 1) & 3;
}
