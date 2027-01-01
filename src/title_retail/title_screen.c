/* Retail USA Title and Options: the title screen's frame routine. */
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

void SetPolyF4(POLY_F4 *p);     /* 8004AE4C */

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
