/* Retail USA Title and Options: the options globals (title overlay data and BSS) and routines. */
#ifndef BAG2_OPTIONS_H
#define BAG2_OPTIONS_H

#include "bag2_select_externals.h"

typedef struct POLY_F4 {        /* PsyQ LIBGPU.H: a flat quad */
    u32 tag;
    u8  r0, g0, b0, code;
    s16 x0, y0, x1, y1, x2, y2, x3, y3;
} POLY_F4;
void SetPolyF4(POLY_F4 *p);     /* 8004AE4C */
extern s32 g_FlowPhase;         /* 8005E7B8 */
extern s32 g_FlowStep;          /* 8005E7BC */
typedef struct SfxSlot { u16 sound, unk_02[3]; } SfxSlot;
extern SfxSlot g_SfxSlots[14];  /* 8006EEE8 sound 0xFFFF = the slot is free */
extern u8 g_RankingArchive[];   /* 8009D7B0 load buffer behind the overlay */
int  Archive_Valid(void *archive);              /* 8001F86C */

typedef struct OptionsState {   /* one variable: retail reaches every field from its base */
    s8  submenu;                /* +00 0 main list, 1 sound page, 2 memory card */
    s8  popup;                  /* +01 0 = closed */
    s32 popup_x, popup_y;       /* +04 */
    s32 popup_w, popup_h;       /* +0C grows to the target size while the popup opens */
    s32 popup_target_w, popup_target_h;     /* +14 */
    u8  popup_next;             /* +1C popup state once it is open */
    s8  row[20];                /* +1D cursor row of each menu: the three submenus, then the popups (popup + 1) */
    s32 busy;                   /* +34 */
    s32 popup_armed;            /* +38 */
    s32 popup_delay;            /* +3C */
    s32 popup_step_w, popup_step_h;         /* +40 */
} OptionsState;
extern OptionsState g_Options;              /* 80191AB8 */
extern u8  g_OptionsLeaving;                /* 80191AA8 1 = the song fades out, 2 = the transition runs */
extern u16 g_OptionsFrame;                  /* 80191B18 */
extern u8  g_BgmMenuNext;                   /* 80191B1A */
extern u8  g_BgmTestActive;                 /* 80191B1B */
extern s16 g_BgmTestIndex;                  /* 80191B1C */
extern s16 g_VoiceIndex;                    /* 80191B1E */
extern s16 g_VoiceHandle;                   /* 80191B20 */
extern u8  g_OptionsSoundBank;              /* 80191B22 */
extern s32 g_OptionsRepeating[2];           /* 80191B28 0: 1 = the held direction has moved the cursor once */
extern s32 g_OptionsHoldTimer[2];           /* 80191B30 */
extern s32 g_SoundRepeat[6];                /* 80191B38 4 and 5 = the slider, left and right */
extern s32 g_OptionsCursorMode;             /* 80191B50 0 = still, 1 = moving, 2 = chosen */
extern s32 g_OptionsCursorTick;             /* 80191B54 */
extern u8  g_BgmFading;                     /* 80191B58 */
extern s32 g_OptionsUnknownB5C;             /* 80191B5C */
extern s32 g_OptionsTransitionOn;           /* 80191BE4 */
extern s32 g_OptionsBrightening;            /* 80191BE8 */
extern s32 g_OptionsBrightness;             /* 80191BEC */

typedef struct OptionsSaveBlock {           /* the save block, as the options see it */
    u8  unk_00[0x10];
    u8  sound_mode;             /* +10 */
    u16 bgm_volume, se_volume;  /* +12 */
    u8  vibration;              /* +16 */
    u8  unk_17[0x21];
    s32 ranking[18];            /* +38 RankEntry[6] of title.h */
    u8  auto_save;              /* +80 */
    u8  unk_81[3];
} OptionsSaveBlock;
extern OptionsSaveBlock g_Save;             /* 8004F650 */
extern OptionsSaveBlock g_OptionsSaveBefore;/* 80191B60 as it was when the options opened */

typedef struct OptionsPoint { s32 x, y; } OptionsPoint;
extern TimSprite g_OptionsSprites[];        /* 8009BEF8 */
extern u8  g_OptionsLastRow[];              /* 8009C3AC by menu */
extern u16 g_OptionsArchiveEntry;           /* 8009C3A8 */
extern void (*g_OptionsPages[])(void);      /* 8009C564 by submenu */
extern void (*g_MemoryCardSteps[])(void);   /* 8009C578 by g_FlowStep: menu, save, load, auto save */
extern void (*g_OptionsPopupSteps[])(void); /* 8009C588 by popup: closed, opening, vibration, auto save, sound, unused */
extern OptionsPoint g_OptionsHeadingPos[6];     /* 8009C5A0 by menu */
extern OptionsPoint g_OptionsHeadingTexture[6]; /* 8009C5D0 offset in the heading sheet */
extern OptionsPoint g_OptionsHeadingSize[6];    /* 8009C600 */
extern OptionsPoint g_OptionsLabelPos[][6]; /* 8009C3C4 by menu and row */
extern OptionsPoint g_OptionsCursorPos[][6];/* 8009C454 by menu and row */
extern const char *g_VoiceNames[3];         /* 8009C4E4 */
extern s8  g_BgmTestOrder[12];              /* 8009C4F0 XA track by list position */
extern u16 g_OptionsLampPalette[16];        /* 8009C4FC the three lamps at the right run through it */
extern s16 g_OptionsCursorWidth[18];        /* 8009C51C */
extern s16 g_OptionsCursorHeight[18];       /* 8009C540 */
extern u16 g_VoiceSfx[3];                   /* 8009C570 */

extern u8  g_SoundMode;                     /* 8005E6B8 */
extern u16 g_SeVolume;                      /* 8006EFA8 */
extern u8  g_BgmVolume;                     /* 8008A332 */

void Options_DrawPopupFrame(int x, int y, int w, int h, u8 r, u8 g, u8 b, u8 palette);   /* 80096990 */
void Options_DrawSolidRect(u8 r, u8 g, u8 b, s16 x, s16 y, s16 w, s16 h, u8 on_top);   /* 80097BBC */
void Options_DrawBlendRect(u8 r, u8 g, u8 b, s16 x, s16 y, s16 w, s16 h, u8 blend_mode, u8 on_top);   /* 80097CEC */
void Options_DrawScaled(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 source_w, s16 source_h, s16 w, s16 h, u16 tpage, int semi, int centered, u32 *ot);   /* 800979C8 */
void Options_PopupAnimateOpen(void);   /* 800951E8 */
int Options_TransitionUpdate(void);   /* 80096254 */
void Options_TransitionStart(void);   /* 8009636C */
int Options_TransitionAtPeak(void);   /* 8009638C */
void Options_DrawHeading(int menu);   /* 80095C6C */
void Options_DrawCursor(int menu);   /* 80095E90 */
void Options_DrawPanel(void);   /* 800963D0 */
void Options_DrawPanelLayer(int x, int y, int shadow);   /* 80096408 */
void Options_Init(void);   /* 80092564 */
void Options_CloseAudio(void);   /* 800927F4 */
void Options_Update(void);   /* 80092828 */
void Options_MainList(void);   /* 8009311C */
void Options_MemoryCardPage(void);   /* 80094A74 */
void Options_MemoryCardMenu(void);   /* 80094AB4 */
void Options_PopupClosed(void);   /* 800951E0 */
void Options_PopupOnOff(void);   /* 800952DC */
void Options_PopupSound(void);   /* 800956A0 */
void Options_PopupUnused(void);   /* 800959CC */
void Options_PopupUpdate(void);   /* 800951A0 */
void Options_InputUp(int menu);   /* 80097538 */
void Options_InputDown(int menu);   /* 800976E0 */
void Options_PopupInputUp(int menu);   /* 80097888 */
void Options_PopupInputDown(int menu);   /* 80097920 */
void Options_DrawSlider(int x, int y, u8 value, u8 palette);   /* 800972B4 */
void Options_SliderInput(int which);   /* 80097054 */
void Sound_OptionsPage(void);   /* 8009387C */
void Sfx_Stop(int handle);   /* 8002D2DC */
void Sfx_StopAll(void);   /* 8002CF88 */

#define PRESSED(bit) ((g_PadWords[0].pressed & (bit)) || (g_PadWords[1].pressed & (bit)))
#define HELD(bit)    ((g_PadWords[0].held & (bit)) || (g_PadWords[1].held & (bit)))

/* One menu line, blue when the cursor is on it. `palette` is one variable of the whole function: a new one in each
 * block gives other registers. */
#define MENU_LABEL(menu, k, text)                                                                       \
    palette = g_Options.row[menu] == (k) ? 6 : 5;                                                       \
    Font_DrawText(0x80, 0x80, 0x80, g_OptionsLabelPos[menu][k].x, g_OptionsLabelPos[menu][k].y, palette, 0, 1, text)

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

/* The same, blended: `blend_mode` - 1 is the GPU's mode. */
#define SPRITE_ADD_BLEND(image, r, g, b, px, py, pu, pv, pc, pw, ph, blend_mode) \
    {                                                        \
        SPRT *s = (SPRT *)g_PrimNext;                        \
        DR_TPAGE *mode = (DR_TPAGE *)s;                      \
        u16 tpage;                                           \
        s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));            \
        g_PrimNext = (u32 *)(s + 1);                         \
        SetSprt(s);                                          \
        tpage = (image).tpage;                               \
        SetSemiTrans(s, 1);                                  \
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
        SetDrawTPage(mode, 1, 1, tpage | ((blend_mode) - 1) * 0x20); \
        OT_LINK(g_OrderingTable, s);                         \
        OT_LINK(g_OrderingTable, mode);                      \
    }

#endif
