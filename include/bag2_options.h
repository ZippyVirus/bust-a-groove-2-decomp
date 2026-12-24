/* Retail USA Title and Options: the options globals (title overlay BSS) and routines. */
#ifndef BAG2_OPTIONS_H
#define BAG2_OPTIONS_H

#include "bag2_select_externals.h"

#define OPT_U8(a) (*(u8 *)(a))
#define OPT_S8(a) (*(s8 *)(a))
#define OPT_U16(a) (*(u16 *)(a))
#define OPT_S16(a) (*(s16 *)(a))
#define OPT_S32(a) (*(s32 *)(a))
#define OPT_U32(a) (*(u32 *)(a))
#define g_OptionsSubmenu       OPT_U8(0x80191AB8)
#define g_OptionsPopupState    OPT_U8(0x80191AB9)
#define g_OptionsPopupX        OPT_S32(0x80191ABC)
#define g_OptionsPopupY        OPT_S32(0x80191AC0)
#define g_OptionsPopupWidth    OPT_S32(0x80191AC4)
#define g_OptionsPopupHeight   OPT_S32(0x80191AC8)
#define g_OptionsPopupTargetW  OPT_S32(0x80191ACC)
#define g_OptionsPopupTargetH  OPT_S32(0x80191AD0)
#define g_OptionsPopupNext     OPT_U8(0x80191AD4)
#define g_OptionsRow           OPT_U8(0x80191AD5)
#define g_OptionsPopupArmed    OPT_S32(0x80191AF0)
#define g_OptionsPopupDelay    OPT_S32(0x80191AF4)
#define g_OptionsPopupStepW    OPT_S32(0x80191AF8)
#define g_OptionsPopupStepH    OPT_S32(0x80191AFC)
#define g_OptionsCursorMode    OPT_S32(0x80191B50)
#define g_OptionsCursorTick    OPT_S32(0x80191B54)
#define g_OptionsTransitionOn OPT_S32(0x80191BE4)
#define g_OptionsBrightening  OPT_S32(0x80191BE8)
#define g_OptionsBrightness   OPT_S32(0x80191BEC)

void Options_DrawPopupFrame(int x, int y, s16 inner_w, int inner_h, u8 r, u8 g, u8 b, u8 palette);   /* 80096990 */
void Options_DrawBlendRect(int r, int g, int b, int x, int y, int w, int h, int blend_mode, int enabled);   /* 80097CEC */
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

#endif
