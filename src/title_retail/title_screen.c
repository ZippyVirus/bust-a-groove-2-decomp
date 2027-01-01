/* Retail USA Title and Options: the title screen's frame routine and the logo's arrival. */
#include "bag2_options.h"

typedef struct POLY_F4 {        /* PsyQ LIBGPU.H: a flat quad */
    u32 tag;
    u8  r0, g0, b0, code;
    s16 x0, y0, x1, y1, x2, y2, x3, y3;
} POLY_F4;

extern s32 g_FlowPhase;         /* 8005E7B8 */
extern s32 g_FlowStep;          /* 8005E7BC */
extern u16 g_PadStatus[2];      /* 800606FC low byte 0 = answered, bits 12..15 = pad type */
extern s32 g_TitleSubstate;     /* 80191C3C 0 fade in, 1 logo drop, 2 menu */
extern s32 g_TitleTwoPads;      /* 80191CC0 both ports hold a pad */
extern void (*g_TitleSteps[])(void);    /* 8009C810 by substate */

typedef struct TitleHeights { s32 logo, rows; } TitleHeights;
extern s32 g_TitleDanceViewSum; /* 80191C30 0 = Dance View is still locked */
extern s32 g_TitleFade;         /* 80191C44 brightness taken off the screen, 255..0 on the way in */
extern s32 g_TitleLeaving;      /* 80191C48 a choice was made, or the title waited too long */
extern s32 g_TitleDropSpeed;    /* 80191C50 pixels per frame, +1 every frame */
extern TitleHeights g_TitleY;   /* 80191C90 the logo falls to 25, the rows rise to 104 */
extern s32 g_TitleShakeAngle;   /* 80191CB8 a quarter turn per frame */
extern s32 g_TitleShakeSize;    /* 80191CBC -2 every frame */
extern s32 g_TitleLogoSettle;   /* 80191CD4 shift that divides the logo's squash, up to 10 */
extern s16 g_TitleRowX[5];      /* 80191CE0 */
extern TimSprite g_TitleSprites[];      /* 8009C638 0 rows, 1 and 2 logo halves, 5 side art */
extern u16 g_TitleRowStretch[]; /* 8009C78C by frame: added to a row's height */
extern u16 g_TitleRowDrop[];    /* 8009C7E4 by frame: added to a row's y */

void SetPolyF4(POLY_F4 *p);     /* 8004AE4C */

/* A textured quad with its texture flipped left to right. */
void Title_DrawMirroredQuad(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, int semi, u32 *ot);   /* 8009ACB4 */
/* A source_w x source_h picture drawn w x h; anchor names the side that stays in place. */
void Title_DrawLogoWobble(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, int source_w, int source_h, s16 w, s16 h, u16 tpage, int semi, int anchor, u32 *ot);   /* 8009AE4C */

#define SIN(angle) g_SinTable[(angle) & 0xFFF]
#define COS(angle) g_SinTable[((angle) & 0xFFF) + 0x400]
#define PAD_TYPE(status) ((status) >> 12)

/* 80098A5C: one frame of the title. The blue background is linked last, so it is drawn first, behind everything. */
void Title_Update(void)
{
    POLY_F4 *back;
    u32 *next;

    g_FlowPhase++;
    g_FlowStep += g_FrameStep;
    Frame_Begin();
    Sound_UpdateVoiceSlots();
    Xa_Update(0);
    g_TitleSteps[g_TitleSubstate]();

    next = g_PrimNext;
    back = (POLY_F4 *)next;
    next += sizeof(POLY_F4) / 4;
    g_PrimNext = next;
    SetPolyF4(back);
    back->r0 = 0x88;
    back->g0 = 0xC0;
    back->b0 = 0xE0;
    back->x0 = back->x2 = 0;
    back->x1 = back->x3 = 0x200;
    back->y0 = back->y1 = 0;
    back->y2 = back->y3 = 0xF0;
    SetSemiTrans(back, 0);
    OT_LINK(g_OrderingTable, back);

    if ((g_PadStatus[0] & 0xFF) == 0 && (g_PadStatus[1] & 0xFF) == 0
        && (PAD_TYPE(g_PadStatus[0]) == 4 || PAD_TYPE(g_PadStatus[0]) == 7)
        && (PAD_TYPE(g_PadStatus[1]) == 4 || PAD_TYPE(g_PadStatus[1]) == 7))
        g_TitleTwoPads = 1;
    else
        g_TitleTwoPads = 0;
}

#define SIDE_ART g_TitleSprites[5]
#define ROWS     g_TitleSprites[0]

/* 80098BF8: the fade in. The side borders appear out of black; the blue comes from Title_Update. When the fade is over,
 * the logo waits above the screen and the rows below it. */
void Title_FadeInUpdate(void)
{
    u32 *next = g_PrimNext;
    POLY_F4 *fade = (POLY_F4 *)next;

    next += sizeof(POLY_F4) / 4;
    g_PrimNext = next + 2;
    SetPolyF4(fade);
    fade->r0 = g_TitleFade;
    fade->g0 = g_TitleFade;
    fade->b0 = g_TitleFade;
    fade->x0 = fade->x2 = 0;
    fade->x1 = fade->x3 = 0x200;
    fade->y0 = fade->y1 = 0;
    fade->y2 = fade->y3 = 0xF0;
    SetSemiTrans(fade, 1);
    SetDrawTPage(next, 1, 1, 0x40);     /* blend mode 2: subtract */
    OT_LINK(g_OrderingTable, fade);
    OT_LINK(g_OrderingTable, next);

    SPRITE_ADD(SIDE_ART, 0x80, 0x80, 0x80, 0, 0, SIDE_ART.u, SIDE_ART.v, SIDE_ART.clut, 0x6C, 0xF0);
    Title_DrawMirroredQuad(0x80, 0x80, 0x80, 0x194, 0, SIDE_ART.u, SIDE_ART.v, SIDE_ART.clut, 0x6C, 0xF0,
                           SIDE_ART.tpage, 0, g_OrderingTable);
    g_TitleFade -= 0x19;
    if (g_TitleFade < 0) {
        g_TitleY.logo = -100;
        g_TitleY.rows = 0xE5;
        g_TitleSubstate++;
        g_TitleDropSpeed = 1;
    }
}

#define DRAW_LOGO_HALF(sprite, x, width, anchor)                                                                    \
    Title_DrawLogoWobble(0x80, 0x80, 0x80, dx + (x), g_TitleY.logo + dy, (sprite).u, (sprite).v, (sprite).clut,       \
                        width, 0x32, (width) - (COS(g_FlowPhase * 0x400) >> 10),                                    \
                        0x32 - (SIN(g_FlowPhase * 0x400) >> g_TitleLogoSettle), (sprite).tpage, 0, anchor,          \
                        g_OrderingTable)

#define DRAW_ROW(light, row, drop, palette, width)                                                                  \
    Title_DrawLogoWobble(light, light, light, g_TitleRowX[row] + dx, g_TitleY.rows + dy + (drop), ROWS.u,             \
                        ROWS.v + (row) * 0x18, ROWS.clut + (palette), width, 0x18, width,                           \
                        g_TitleRowStretch[g_FlowPhase] + 0x18, ROWS.tpage, 0, 0, g_OrderingTable)

/* 80098EA8: the logo falls and the rows rise, faster every frame; when the logo lands, the whole picture shakes in a
 * random diagonal direction until the shake has died down, and the menu takes over. */
void Title_LogoDropUpdate(void)
{
    int dx = 0, dy = 0;
    int direction = (rand() >> 13) * 0x400 + 0x200;

    if (g_TitleY.logo != 25) {
        g_FlowPhase = 0;
        g_TitleY.logo += g_TitleDropSpeed;
        g_TitleY.rows -= g_TitleDropSpeed;
        g_TitleDropSpeed++;
        if (g_TitleY.logo >= 25) {
            g_TitleY.logo = 25;
            Sfx_Play(0x203, -1, -1, -1);
        }
        if (g_TitleY.rows < 104)
            g_TitleY.rows = 104;
    } else {
        int power;

        g_TitleShakeSize -= 2;
        g_TitleShakeAngle += 0x400;
        if (g_TitleShakeSize < 0) {
            g_TitleShakeSize = 0;
            if (g_FlowPhase >= 20) {
                g_TitleLeaving = 0;
                g_TitleFade = 0;
                g_TitleSubstate++;
            }
        }
        power = SIN(g_TitleShakeAngle) * g_TitleShakeSize;
        dx = (SIN(direction) * power) >> 24;
        dy = (COS(direction) * power) >> 24;
        if ((g_FlowPhase & 7) == 0) {
            g_TitleLogoSettle++;
            if (g_TitleLogoSettle > 10)
                g_TitleLogoSettle = 10;
        }
    }

    SPRITE_ADD(SIDE_ART, 0x80, 0x80, 0x80, dx, dy, SIDE_ART.u, SIDE_ART.v, SIDE_ART.clut, 0x6C, 0xF0);
    Title_DrawMirroredQuad(0x80, 0x80, 0x80, dx + 0x194, dy, SIDE_ART.u, SIDE_ART.v, SIDE_ART.clut, 0x6C, 0xF0,
                           SIDE_ART.tpage, 0, g_OrderingTable);
    DRAW_LOGO_HALF(g_TitleSprites[1], 0x69, 0xB0, 2);
    DRAW_LOGO_HALF(g_TitleSprites[2], 0x119, 0x87, 3);

    DRAW_ROW(0x80, 0, 0, 0, 0xBA);
    if (g_TitleTwoPads == 0)
        DRAW_ROW(0x40, 1, g_TitleRowDrop[g_FlowPhase] + 0x16, 0x40, 0xBA);
    else
        DRAW_ROW(0x80, 1, g_TitleRowDrop[g_FlowPhase] + 0x16, 0x40, 0xBA);
    DRAW_ROW(0x80, 2, g_TitleRowDrop[g_FlowPhase] + 0x2C, 0x40, 0x79);
    if (g_TitleDanceViewSum == 0)
        DRAW_ROW(0x40, 3, g_TitleRowDrop[g_FlowPhase] * 2u + 0x3F, 0x40, 0x94);
    else
        DRAW_ROW(0x80, 3, g_TitleRowDrop[g_FlowPhase] * 2u + 0x3F, 0x40, 0x94);
    DRAW_ROW(0x80, 4, g_TitleRowDrop[g_FlowPhase] * 2u + 0x53, 0x40, 0x65);
}
