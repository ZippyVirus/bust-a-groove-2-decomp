/* Retail USA Title and Options: popups, cursor, input and the sound page. */
#include "bag2_options.h"
void Options_DrawSolidRect(int r, int g, int b, int x, int y, int w, int h, int semi);   /* 80097BBC */
void Options_DrawScaled(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, int source_w, s16 source_h, u16 w, s16 h, u16 tpage, int semi, int centered, u32 *ot);   /* 800979C8 */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 75 words, 56 bytes longer. */
void Options_PopupAnimateOpen(void)
{
    int width, height;

    if (g_OptionsPopupArmed == 0) {
        Options_DrawPopupFrame(g_OptionsPopupX, g_OptionsPopupY,
            (s16)g_OptionsPopupWidth, g_OptionsPopupHeight, 128, 128, 128, 0);
        width = g_OptionsPopupWidth + g_OptionsPopupStepW;
        height = g_OptionsPopupHeight + g_OptionsPopupStepH;
        if (width >= g_OptionsPopupTargetW) width = g_OptionsPopupTargetW;
        if (height >= g_OptionsPopupTargetH) height = g_OptionsPopupTargetH;
        g_OptionsPopupWidth = width;
        g_OptionsPopupHeight = height;
        if (width == g_OptionsPopupTargetW && height == g_OptionsPopupTargetH)
            g_OptionsPopupState = g_OptionsPopupNext;
    } else if (g_OptionsPopupDelay >= 0) {
        g_OptionsPopupArmed = 0;
        g_OptionsPopupWidth = 0;
        g_OptionsPopupHeight = 0;
    }
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 17 of 78 words, 32 bytes longer. */
int Options_TransitionUpdate(void)
{
    if (g_OptionsTransitionOn) {
        int grey;
        Options_DrawBlendRect(120, 176, 208, 42, 49, 393, 154, 2, 1);
        grey = (u8)g_OptionsBrightness;
        Options_DrawBlendRect(grey, grey, grey, 42, 49, 393, 154, 3, 1);
        if (!g_OptionsBrightening) {
            g_OptionsBrightness -= 5;
            if (g_OptionsBrightness < 180) {
                g_OptionsBrightness = 180;
                g_OptionsTransitionOn = 0;
            }
        } else {
            g_OptionsBrightness += 5;
            if (g_OptionsBrightness > 255) {
                g_OptionsBrightness = 255;
                g_OptionsBrightening = 0;
            }
        }
    }
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 9 words, 4 bytes longer. */
void Options_TransitionStart(void)
{
    g_OptionsTransitionOn = 1;
    g_OptionsBrightening = 1;
    OPT_S32(0x80191B5C) = 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 17 words, same size. */
int Options_TransitionAtPeak(void)
{
    return g_OptionsTransitionOn != 0 && g_OptionsBrightening != 0 &&
           OPT_U32(0x80191BEC) >= 252u;
}

static __inline__ __attribute__((always_inline)) void cursor_move(int menu, int down, int repeated)
{
    volatile s8 *row = (volatile s8 *)(0x80191AD5 + menu);
    u8 last = OPT_U8(0x8009C3AC + menu);
    if (down)
        *row = *row == last ? 0 : *row + 1;
    else
        *row = *row == 0 ? last : *row - 1;
    OPT_S32(0x80191B28) = repeated;
    OPT_S32(0x80191B30) = 0;
    OPT_S32(0x80191B34) = 0;
    if (!g_OptionsPopupState) {
        g_OptionsCursorMode = 1;
        g_OptionsCursorTick = 0;
    }
    Sfx_Play(0x200, -1, -1, -1);
}

static __inline__ __attribute__((always_inline)) void wrapped_input(int menu, int down)
{
    unsigned bit = down ? 0x4000 : 0x1000;
    u16 pressed = (u16)((OPT_U16(0x8005FD62) & bit) + (OPT_U16(0x8005FD6A) & bit));
    u16 held = (u16)((OPT_U16(0x8005FD60) & bit) + (OPT_U16(0x8005FD68) & bit));
    if (pressed) {
        cursor_move(menu, down, 0);
    } else if (held) {
        int old_tick = OPT_S32(0x80191B30);
        OPT_S32(0x80191B30) = old_tick + 1;
        if (old_tick >= 20 - OPT_S32(0x80191B28) * 10)
            cursor_move(menu, down, 1);
    }
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 108 words, 8 bytes longer. */
void Options_InputUp(int menu) { wrapped_input(menu, 0); }
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 112 words, 24 bytes longer. */
void Options_InputDown(int menu) { wrapped_input(menu, 1); }

/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 38 words, 20 bytes shorter. */
void Options_PopupInputUp(int menu)
{
    if ((OPT_U16(0x8005FD62) | OPT_U16(0x8005FD6A) |
         OPT_U16(0x8005FD60) | OPT_U16(0x8005FD68)) & 0x1000) {
        volatile s8 *row = (volatile s8 *)(0x80191AD5 + menu);
        if (*row) { --*row; Sfx_Play(0x200, -1, -1, -1); }
    }
}
/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 42 words, 12 bytes shorter. */
void Options_PopupInputDown(int menu)
{
    if ((OPT_U16(0x8005FD62) | OPT_U16(0x8005FD6A) |
         OPT_U16(0x8005FD60) | OPT_U16(0x8005FD68)) & 0x4000) {
        volatile s8 *row = (volatile s8 *)(0x80191AD5 + menu);
        if (*row != OPT_U8(0x8009C3AC + menu)) {
            ++*row; Sfx_Play(0x200, -1, -1, -1);
        }
    }
}

static void sprite(TimSprite *image, int x, int y, int du, int dv,
                   int w, int h, int palette, int r, int g, int b)
{
    DR_TPAGE *mode = (DR_TPAGE *)RAM(u8 *, 0x80052E10);
    SPRT *packet = (SPRT *)(mode + 1);
    u32 *ot = RAM(u32 *, 0x8006EE88);
    RAM(u8 *, 0x80052E10) += 28;
    SetSprt(packet);
    packet->r0 = r; packet->g0 = g; packet->b0 = b;
    packet->x0 = x; packet->y0 = y;
    packet->u0 = image->u + du; packet->v0 = image->v + dv;
    packet->clut = image->clut + palette * 64;
    packet->w = w; packet->h = h;
    SetDrawTPage(mode, 1, 1, image->tpage);
    packet->tag = (packet->tag & 0xFF000000) | (*ot & 0xFFFFFF);
    *ot = (*ot & 0xFF000000) | ((u32)packet & 0xFFFFFF);
    mode->tag = (mode->tag & 0xFF000000) | ((u32)packet & 0xFFFFFF);
    *ot = (*ot & 0xFF000000) | ((u32)mode & 0xFFFFFF);
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 241 words, 500 bytes shorter. */
void Options_DrawCursor(int menu)
{
    TimSprite *image = (TimSprite *)0x8009BFE8;
    int row = OPT_S8(0x80191AD5 + menu);
    int offset = row * 8 + menu * 48;
    int x = OPT_S16(0x8009C454 + offset), y = OPT_S16(0x8009C458 + offset);
    int tick = g_OptionsCursorTick, index = tick >> 1;
    int w, h;
    if (!g_OptionsCursorMode) {
        sprite(image, x, y, 0, 0, 16, 16, 0, 128, 128, 128);
        return;
    }
    if (g_OptionsCursorMode != 1 && g_OptionsCursorMode != 2) return;
    w = OPT_S16(0x8009C51C + index * 2);
    h = OPT_S16(0x8009C540 + index * 2);
    if (g_OptionsCursorMode == 2) {
        w = (s16)(tick + w - 32); if (w < 0) w = 0;
        h = (s16)(tick + h - 32); if (h < 0) h = 0;
        y = (s16)(y - 16 + index);
    }
    Options_DrawScaled(128, 128, 128, x, y, image->u, image->v,
        image->clut, 16, 16, w, h, image->tpage, 0, 1, RAM(u32 *, 0x8006EE88));
    g_OptionsCursorTick = tick + (g_OptionsCursorMode == 1 ? 2 : 1);
    if (tick > 32) g_OptionsCursorMode = 0;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 433 words, 740 bytes shorter. */
void Options_DrawPopupFrame(int x, int y, s16 inner_w, int inner_h,
                            u8 r, u8 g, u8 b, u8 palette)
{
    TimSprite *image = (TimSprite *)0x8009C0A8;
    int ix = (s16)(x + 8), iy = (s16)(y + 8);
    int right = (s16)(x + inner_w + 8), bottom = (s16)(y + inner_h + 8);
    u16 clut = image->clut + palette * 64;
    Options_DrawSolidRect(216, 216, 216, ix, iy, inner_w, (s16)inner_h, 0);
    sprite(image, x, y, 0, 0, 8, 8, palette, r, g, b);
    sprite(image, right, y, 24, 0, 8, 8, palette, r, g, b);
    sprite(image, x, bottom, 0, 24, 8, 8, palette, r, g, b);
    sprite(image, right, bottom, 24, 24, 8, 8, palette, r, g, b);
    Options_DrawScaled(r,g,b,ix,y,image->u+8,image->v,clut,8,8,inner_w,8,
        image->tpage,0,0,RAM(u32 *,0x8006EE88));
    Options_DrawScaled(r,g,b,ix,bottom,image->u+8,image->v+24,clut,8,8,inner_w,8,
        image->tpage,0,0,RAM(u32 *,0x8006EE88));
    Options_DrawScaled(r,g,b,x,iy,image->u,image->v+8,clut,8,8,8,inner_h,
        image->tpage,0,0,RAM(u32 *,0x8006EE88));
    Options_DrawScaled(r,g,b,right,iy,image->u+24,image->v+8,clut,8,8,8,inner_h,
        image->tpage,0,0,RAM(u32 *,0x8006EE88));
}

#define OPT_SUBMENU      OPT_U8(0x80191AB8)
#define OPT_POPUP        OPT_S8(0x80191AB9)
#define OPT_MAIN_ROW     OPT_S8(0x80191AD5)
#define OPT_SOUND_ROW    OPT_S8(0x80191AD6)
#define OPT_POPUP_CHOICE OPT_U8(0x80191ADA)
#define OPT_FRAME        OPT_U16(0x80191B18)
#define BGM_MENU_NEXT    OPT_U8(0x80191B1A)
#define BGM_TEST_ACTIVE  OPT_U8(0x80191B1B)
#define BGM_TEST_INDEX   OPT_S16(0x80191B1C)
#define VOICE_INDEX      OPT_S16(0x80191B1E)
#define VOICE_HANDLE     OPT_S16(0x80191B20)
#define REPEAT(i)        OPT_S32(0x80191B38 + 4 * (i))
#define BGM_FADING       OPT_U8(0x80191B58)
#define TRANSITION_BUSY  OPT_S32(0x80191BE4)

#define BGM_TEST_ORDER   ((const s8 *)0x8009C4F0)
#define VOICE_NAMES      ((const char *const *)0x8009C4E4)
#define VOICE_SFX        ((const u16 *)0x8009C570)
#define ROW_POS          ((const s32 *)0x8009C3F4)
#define SPRITES          ((const u8 *)0x8009BEF8)
#define BGM_VOLUME       OPT_U8(0x8008A332)
#define SE_VOLUME        OPT_U16(0x8006EFA8)
#define SOUND_MODE       OPT_U8(0x8005E6B8)

#define UNLOCK_17        OPT_U8(0x8004F667)
#define UNLOCK_18        OPT_U8(0x8004F668)

#define PRESSED(bit) ((OPT_U16(0x8005FD62) & (bit)) || (OPT_U16(0x8005FD6A) & (bit)))
#define HELD(bit)    ((OPT_U16(0x8005FD60) & (bit)) || (OPT_U16(0x8005FD68) & (bit)))

static const char *const LABELS[5] = {
    (const char *)0x8008F794, (const char *)0x8008F79C, (const char *)0x8008F7A8,
    (const char *)0x8008F7B4, (const char *)0x8008F7C0 };

int Sfx_PlayHandle(int id, int a, int b, int c) __asm__("Sfx_Play");
static void effect(int id) { Sfx_Play(id, -1, -1, -1); }

static void add_prim(void *prim)
{
    u32 *ot = g_OrderingTable, *p = prim;
    *p = (*p & 0xFF000000) | (*ot & 0x00FFFFFF);
    *ot = (*ot & 0xFF000000) | ((u32)p & 0x00FFFFFF);
}

void Options_DrawSpriteRecord(int record, int x, int y, int w, int h, int dv, int dclut)
{
    const u8 *r = SPRITES + 0x30 * record;
    u8 *tpage = (u8 *)g_PrimNext, *s = tpage + 8;
    g_PrimNext = (u32 *)(s + 20);
    SetSprt(s);
    s[4] = s[5] = s[6] = 128;
    *(s16 *)(s + 8) = x;  *(s16 *)(s + 10) = y;
    s[12] = r[14];        s[13] = r[15] + dv;
    *(u16 *)(s + 14) = *(const u16 *)(r + 20) + dclut;
    *(s16 *)(s + 16) = w; *(s16 *)(s + 18) = h;
    SetDrawTPage(tpage, 1, 1, *(const u16 *)(r + 22));
    add_prim(s);
    add_prim(tpage);
}

static void bgm_step(int dir)
{
    BGM_TEST_INDEX += dir;
    if (dir > 0) {
        if (BGM_TEST_ORDER[BGM_TEST_INDEX] == 11 && !UNLOCK_18) BGM_TEST_INDEX++;
        if (BGM_TEST_ORDER[BGM_TEST_INDEX] == 6 && !UNLOCK_17)  BGM_TEST_INDEX++;
        BGM_TEST_INDEX %= 12;
    } else {
        if (BGM_TEST_INDEX < 0) BGM_TEST_INDEX = 11;
        BGM_TEST_INDEX %= 12;
        if (BGM_TEST_ORDER[BGM_TEST_INDEX] == 6 && !UNLOCK_17)  BGM_TEST_INDEX--;
        if (BGM_TEST_ORDER[BGM_TEST_INDEX] == 11 && !UNLOCK_18) BGM_TEST_INDEX--;
    }
    effect(0x200);
}

static int stepped(int bit, int counter)
{
    if (PRESSED(bit)) {
        REPEAT(counter) = 0;
        return 1;
    }
    if (HELD(bit) && ++REPEAT(counter) >= 21 && !(OPT_FRAME & 7))
        return 1;
    if (!HELD(bit))
        REPEAT(counter) = 0;
    return 0;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 18 of 1150 words, 2804 bytes shorter. */
void Sound_OptionsPage(void)
{
    int k;

    Options_DrawHeading(1);

    if (PRESSED(PAD_TRIANGLE) && !OPT_POPUP && !TRANSITION_BUSY) {
        Options_TransitionStart();
        Sfx_StopAll();
        effect(0x201);
        if (BGM_TEST_ACTIVE) {
            Xa_RequestFade(30);
            Xa_SeekFile(15);
            BGM_MENU_NEXT = 1;
        }
    }
    if (Options_TransitionAtPeak()) {
        OPT_SUBMENU = 0;
        OPT_MAIN_ROW = 0;
    }

    Options_DrawSlider(240, 99, BGM_VOLUME >> 2, 0);                      /* 800972B4 */
    if (OPT_SOUND_ROW == 1 && !OPT_POPUP)
        Options_SliderInput(0);                                          /* 80097054 */
    if (!BGM_FADING)
        Xa_ApplyTrackVolume(OPT_U8(0x8008A350));

    if (PRESSED(PAD_CROSS) && OPT_SOUND_ROW == 0 && !OPT_POPUP && !OPT_S32(0x80191AEC) && !TRANSITION_BUSY) {
        OPT_POPUP = 1;
        OPT_S32(0x80191ABC) = 174; OPT_S32(0x80191AC0) = 63;
        OPT_S32(0x80191ACC) = 86;  OPT_S32(0x80191AD0) = 10;
        OPT_U8(0x80191AD4) = 4;
        OPT_S32(0x80191AF0) = 1; OPT_S32(0x80191AF4) = 0;
        OPT_S32(0x80191AF8) = 17; OPT_S32(0x80191AFC) = 2;
        OPT_POPUP_CHOICE = SOUND_MODE == 1 ? 0 : 1;
        effect(0x201);
    }
    if (!OPT_POPUP && !TRANSITION_BUSY) {
        Options_InputUp(1);
        Options_InputDown(1);
    }
    Options_DrawCursor(1);

    for (k = 0; k < 5; k++)
        Font_DrawText(128, 128, 128, (s16)ROW_POS[2 * k], (s16)ROW_POS[2 * k + 1], OPT_SOUND_ROW == k ? 6 : 5, 0, 1,
                      LABELS[k]);

    Options_DrawSpriteRecord(BGM_TEST_ORDER[BGM_TEST_INDEX] + 12, 228, 119, 192, 20, 0, 0);

    if (OPT_SOUND_ROW == 2 && !OPT_POPUP) {
        if (PRESSED(PAD_CROSS) && !TRANSITION_BUSY) {

            if (!BGM_FADING) {
                Xa_RequestFade(30);
                BGM_FADING = 1;
            }
            BGM_MENU_NEXT = 0;
            BGM_TEST_ACTIVE = 1;
            Xa_SeekFile(BGM_TEST_ORDER[BGM_TEST_INDEX]);
        }
        if (stepped(PAD_RIGHT, 0))
            bgm_step(+1);
        if (stepped(PAD_LEFT, 1))
            bgm_step(-1);
    }

    Options_DrawSlider(240, 143, (SE_VOLUME >> 7) & 0xFF, 1);
    if (OPT_SOUND_ROW == 3 && !OPT_POPUP)
        Options_SliderInput(1);

    Font_DrawText(128, 128, 128, 228, 168, 10, 0, 1, VOICE_NAMES[VOICE_INDEX]);
    if (OPT_SOUND_ROW == 4 && !OPT_POPUP) {
        if (PRESSED(PAD_CROSS) && !TRANSITION_BUSY) {
            Sfx_Stop(VOICE_HANDLE);                                       /* 8002D2DC */
            VOICE_HANDLE = Sfx_PlayHandle(VOICE_SFX[VOICE_INDEX], -1, -1, -1);
        }
        if (stepped(PAD_RIGHT, 2)) {
            if (++VOICE_INDEX >= 3) VOICE_INDEX = 0;
            effect(0x200);
        }
        if (stepped(PAD_LEFT, 3)) {
            if (--VOICE_INDEX < 0) VOICE_INDEX = 2;
            effect(0x200);
        }
    }

    Options_DrawPanel();

    Options_DrawSpriteRecord(1, 358, 205, 20, 14, 28, 128);
    Options_DrawSpriteRecord(10, 382, 209, 92, 8, 0, 0);
    if (OPT_SOUND_ROW == 0 || OPT_SOUND_ROW == 2 || OPT_SOUND_ROW == 4) {
        Options_DrawSpriteRecord(1, 282, 205, 20, 14, 0, 0);
        Options_DrawSpriteRecord(2, 306, 209, 44, 8, 0, 0);
    }
}
