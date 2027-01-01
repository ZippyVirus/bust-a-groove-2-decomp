/* Retail USA Title and Options: the options globals (title overlay data and BSS) and routines. */
#ifndef BAG2_OPTIONS_H
#define BAG2_OPTIONS_H

#include "bag2_select_externals.h"

typedef struct OptionsState {   /* one variable: retail reaches every field from its base */
    u8  submenu;                /* +00 */
    s8  popup;                  /* +01 0 = closed */
    s32 popup_x, popup_y;       /* +04 */
    s32 popup_w, popup_h;       /* +0C grows to the target size while the popup opens */
    s32 popup_target_w, popup_target_h;     /* +14 */
    u8  popup_next;             /* +1C popup state once it is open */
    s8  row[5];                 /* +1D cursor row of each menu; 1 = the sound page */
    u8  popup_choice;           /* +22 */
    s32 unk_24[4];
    s32 busy;                   /* +34 */
    s32 popup_armed;            /* +38 */
    s32 popup_delay;            /* +3C */
    s32 popup_step_w, popup_step_h;         /* +40 */
} OptionsState;
extern OptionsState g_Options;              /* 80191AB8 */
extern u16 g_OptionsFrame;                  /* 80191B18 */
extern u8  g_BgmMenuNext;                   /* 80191B1A */
extern u8  g_BgmTestActive;                 /* 80191B1B */
extern s16 g_BgmTestIndex;                  /* 80191B1C */
extern s16 g_VoiceIndex;                    /* 80191B1E */
extern s16 g_VoiceHandle;                   /* 80191B20 */
extern s32 g_OptionsRepeating;              /* 80191B28 1 = the held direction has moved the cursor once */
extern s32 g_OptionsHoldTimer[2];           /* 80191B30 */
extern s32 g_SoundRepeat[4];                /* 80191B38 */
extern s32 g_OptionsCursorMode;             /* 80191B50 0 = still, 1 = moving, 2 = chosen */
extern s32 g_OptionsCursorTick;             /* 80191B54 */
extern u8  g_BgmFading;                     /* 80191B58 */
extern s32 g_OptionsUnknownB5C;             /* 80191B5C */
extern s32 g_OptionsTransitionOn;           /* 80191BE4 */
extern s32 g_OptionsBrightening;            /* 80191BE8 */
extern s32 g_OptionsBrightness;             /* 80191BEC */

typedef struct OptionsPoint { s32 x, y; } OptionsPoint;
extern TimSprite g_OptionsSprites[];        /* 8009BEF8 */
extern u8  g_OptionsLastRow[];              /* 8009C3AC by menu */
extern OptionsPoint g_OptionsLabelPos[][6]; /* 8009C3C4 by menu and row */
extern OptionsPoint g_OptionsCursorPos[][6];/* 8009C454 by menu and row */
extern const char *g_VoiceNames[3];         /* 8009C4E4 */
extern s8  g_BgmTestOrder[12];              /* 8009C4F0 XA track by list position */
extern s16 g_OptionsCursorWidth[18];        /* 8009C51C */
extern s16 g_OptionsCursorHeight[18];       /* 8009C540 */
extern u16 g_VoiceSfx[3];                   /* 8009C570 */

extern u8  g_SoundMode;                     /* 8005E6B8 */
extern u16 g_SeVolume;                      /* 8006EFA8 */
extern u8  g_BgmVolume;                     /* 8008A332 */

void Options_DrawPopupFrame(int x, int y, int w, int h, u8 r, u8 g, u8 b, u8 palette);   /* 80096990 */
void Options_DrawSolidRect(u8 r, u8 g, u8 b, s16 x, s16 y, s16 w, s16 h, int semi);   /* 80097BBC */
void Options_DrawBlendRect(u8 r, u8 g, u8 b, int x, int y, int w, int h, int blend_mode, int enabled);   /* 80097CEC */
void Options_DrawScaled(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, int source_w, int source_h, s16 w, s16 h, u16 tpage, int semi, int centered, u32 *ot);   /* 800979C8 */
void Options_PopupAnimateOpen(void);   /* 800951E8 */
int Options_TransitionUpdate(void);   /* 80096254 */
void Options_TransitionStart(void);   /* 8009636C */
int Options_TransitionAtPeak(void);   /* 8009638C */
void Options_DrawHeading(int menu);   /* 80095C6C */
void Options_DrawCursor(int menu);   /* 80095E90 */
void Options_DrawPanel(void);   /* 800963D0 */
void Options_InputUp(int menu);   /* 80097538 */
void Options_InputDown(int menu);   /* 800976E0 */
void Options_PopupInputUp(int menu);   /* 80097888 */
void Options_PopupInputDown(int menu);   /* 80097920 */
void Options_DrawSlider(int x, int y, int value, int which);   /* 800972B4 */
void Options_SliderInput(int which);   /* 80097054 */
void Sound_OptionsPage(void);   /* 8009387C */
void Sfx_Stop(int handle);   /* 8002D2DC */
void Sfx_StopAll(void);   /* 8002CF88 */

/* One sprite and its draw-mode packet, linked so that the mode runs first. A macro: retail repeats it. */
#define SPRITE_ADD(image, r, g, b, px, py, pu, pv, pc, pw, ph) \
    {                                                        \
        SPRT *s = (SPRT *)g_PrimNext;                        \
        DR_TPAGE *mode = (DR_TPAGE *)s;                      \
        u16 tpage;                                           \
        s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));            \
        g_PrimNext = (u32 *)(s + 1);                         \
        SetSprt(s);                                          \
        tpage = (image).tpage;                               \
        s->r0 = (r);                                         \
        s->g0 = (g);                                         \
        s->b0 = (b);                                         \
        s->x0 = (px);                                        \
        s->y0 = (py);                                        \
        s->u0 = (pu);                                        \
        s->v0 = (pv);                                        \
        s->clut = (pc);                                      \
        s->w = (pw);                                         \
        s->h = (ph);                                         \
        SetDrawTPage(mode, 1, 1, tpage);                     \
        OT_LINK(g_OrderingTable, s);                         \
        OT_LINK(g_OrderingTable, mode);                      \
    }

#endif
