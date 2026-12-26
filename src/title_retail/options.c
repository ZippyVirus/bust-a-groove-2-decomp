/* Retail USA Title and Options: popups, cursor, input and the sound page. */
#include "bag2_options.h"

extern const char Sound_LabelSound[];      /* 8008F794 */
extern const char Sound_LabelBgmVolume[];   /* 8008F79C */
extern const char Sound_LabelBgmTest[];     /* 8008F7A8 */
extern const char Sound_LabelSeVolume[];    /* 8008F7B4 */
extern const char Sound_LabelSeTest[];   /* 8008F7C0 */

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

#define PRESSED(bit) ((g_PadWords[0].pressed & (bit)) || (g_PadWords[1].pressed & (bit)))
#define HELD(bit)    ((g_PadWords[0].held & (bit)) || (g_PadWords[1].held & (bit)))

void Options_PopupAnimateOpen(void)
{
    if (g_Options.popup_armed != 0) {
        if (g_Options.popup_delay >= 0) {
            g_Options.popup_armed = 0;
            g_Options.popup_w = 0;
            g_Options.popup_h = 0;
        }
    } else {
        Options_DrawPopupFrame(g_Options.popup_x, g_Options.popup_y, g_Options.popup_w, g_Options.popup_h,
                               0x80, 0x80, 0x80, 0);
        g_Options.popup_w += g_Options.popup_step_w;
        if (g_Options.popup_w >= g_Options.popup_target_w)
            g_Options.popup_w = g_Options.popup_target_w;
        g_Options.popup_h += g_Options.popup_step_h;
        if (g_Options.popup_h >= g_Options.popup_target_h)
            g_Options.popup_h = g_Options.popup_target_h;
        if (g_Options.popup_w == g_Options.popup_target_w && g_Options.popup_h == g_Options.popup_target_h)
            g_Options.popup = g_Options.popup_next;
    }
}

int Options_TransitionUpdate(void)
{
    if (g_OptionsTransitionOn) {
        Options_DrawBlendRect(120, 176, 208, 42, 49, 393, 154, 2, 1);
        Options_DrawBlendRect(g_OptionsBrightness, g_OptionsBrightness, g_OptionsBrightness, 42, 49, 393, 154, 3, 1);
        if (g_OptionsBrightening) {
            g_OptionsBrightness += 5;
            if (g_OptionsBrightness > 255) {
                g_OptionsBrightness = 255;
                g_OptionsBrightening = 0;
            }
        } else {
            g_OptionsBrightness -= 5;
            if (g_OptionsBrightness < 180) {
                g_OptionsBrightness = 180;
                g_OptionsTransitionOn = 0;
            }
        }
    }
    return 1;
}

void Options_TransitionStart(void)
{
    g_OptionsTransitionOn = 1;
    g_OptionsBrightening = 1;
    g_OptionsUnknownB5C = 1;
}

int Options_TransitionAtPeak(void)
{
    if (g_OptionsTransitionOn && g_OptionsBrightening && g_OptionsBrightness >= 252)
        return 1;
    return 0;
}

/* Move the cursor one row, restart the hold timer, and start the cursor animation unless a popup is open. */
#define MENU_MOVE(at_end, wrapped, step, repeating)                                 \
    if (g_Options.row[menu] == (at_end))                                            \
        g_Options.row[menu] = (wrapped);                                            \
    else                                                                            \
        g_Options.row[menu] step;                                                   \
    g_OptionsRepeating = (repeating);                                               \
    g_OptionsHoldTimer[0] = 0;                                                      \
    g_OptionsHoldTimer[1] = 0;                                                      \
    mode = 1;                                                                       \
    if (g_Options.popup == 0) {                                                     \
        g_OptionsCursorMode = mode;                                                 \
        g_OptionsCursorTick = 0;                                                    \
    }                                                                               \
    Sfx_Play(0x200, -1, -1, -1);

/* A held direction repeats after 20 frames, then every 10. */
#define MENU_INPUT(bit, at_end, wrapped, step)                                      \
    int mode;                                                                       \
    int pressed = (g_PadWords[0].pressed & (bit)) + (g_PadWords[1].pressed & (bit));\
    int held = (g_PadWords[0].held & (bit)) + (g_PadWords[1].held & (bit));         \
    if (pressed) {                                                                  \
        MENU_MOVE(at_end, wrapped, step, 0)                                         \
    } else if (held) {                                                              \
        if (g_OptionsHoldTimer[0]++ >= 20 - g_OptionsRepeating * 10) {              \
            MENU_MOVE(at_end, wrapped, step, 1)                                     \
        }                                                                           \
    }

void Options_InputUp(int menu)
{
    MENU_INPUT(0x1000, 0, g_OptionsLastRow[menu], --)
}

void Options_InputDown(int menu)
{
    MENU_INPUT(0x4000, g_OptionsLastRow[menu], 0, ++)
}

void Options_PopupInputUp(int menu)
{
    int pressed = (g_PadWords[0].pressed & 0x1000) + (g_PadWords[1].pressed & 0x1000);
    int held = (g_PadWords[0].held & 0x1000) + (g_PadWords[1].held & 0x1000);
    if (pressed || held) {
        if (g_Options.row[menu] == 0) {
            g_Options.row[menu] = 0;
        } else {
            g_Options.row[menu]--;
            Sfx_Play(0x200, -1, -1, -1);
        }
    }
}

void Options_PopupInputDown(int menu)
{
    int pressed = (g_PadWords[0].pressed & 0x4000) + (g_PadWords[1].pressed & 0x4000);
    int held = (g_PadWords[0].held & 0x4000) + (g_PadWords[1].held & 0x4000);
    if (pressed || held) {
        if (g_Options.row[menu] == g_OptionsLastRow[menu]) {
            g_Options.row[menu] = g_OptionsLastRow[menu];
        } else {
            g_Options.row[menu]++;
            Sfx_Play(0x200, -1, -1, -1);
        }
    }
}

void Options_DrawCursor(int menu)
{
    s16 y, w, h;

    switch (g_OptionsCursorMode) {
    case 0:
        SPRITE_ADD(g_OptionsSprites[5], 0x80, 0x80, 0x80, g_OptionsCursorPos[menu][g_Options.row[menu]].x,
                   g_OptionsCursorPos[menu][g_Options.row[menu]].y, g_OptionsSprites[5].u, g_OptionsSprites[5].v,
                   g_OptionsSprites[5].clut, 16, 16);
        break;
    case 1:
        Options_DrawScaled(0x80, 0x80, 0x80, g_OptionsCursorPos[menu][g_Options.row[menu]].x,
                           g_OptionsCursorPos[menu][g_Options.row[menu]].y, g_OptionsSprites[5].u,
                           g_OptionsSprites[5].v, g_OptionsSprites[5].clut, 16, 16,
                           g_OptionsCursorWidth[g_OptionsCursorTick >> 1], g_OptionsCursorHeight[g_OptionsCursorTick >> 1],
                           g_OptionsSprites[5].tpage, 0, 1, g_OrderingTable);
        if (g_OptionsCursorTick > 32)
            g_OptionsCursorMode = 0;
        g_OptionsCursorTick += 2;
        break;
    case 2:
        y = g_OptionsCursorPos[menu][g_Options.row[menu]].y - (16 - (g_OptionsCursorTick >> 1));
        w = g_OptionsCursorWidth[g_OptionsCursorTick >> 1] + (g_OptionsCursorTick - 32);
        if (w < 0)
            w = 0;
        h = g_OptionsCursorHeight[g_OptionsCursorTick >> 1] + (g_OptionsCursorTick - 32);
        if (h < 0)
            h = 0;
        Options_DrawScaled(0x80, 0x80, 0x80, g_OptionsCursorPos[menu][g_Options.row[menu]].x, y, g_OptionsSprites[5].u,
                           g_OptionsSprites[5].v, g_OptionsSprites[5].clut, 16, 16, w, h, g_OptionsSprites[5].tpage,
                           0, 1, g_OrderingTable);
        if (g_OptionsCursorTick > 32)
            g_OptionsCursorMode = 0;
        g_OptionsCursorTick++;
        break;
    }
}

void Options_DrawPopupFrame(int x, int y, int w, int h, u8 r, u8 g, u8 b, u8 palette)
{
    Options_DrawSolidRect(0xD8, 0xD8, 0xD8, x + 8, y + 8, w, h, 0);
#define FRAME g_OptionsSprites[9]
    SPRITE_ADD(FRAME, r, g, b, x, y, FRAME.u, FRAME.v, FRAME.clut + palette * 64, 8, 8);
    SPRITE_ADD(FRAME, r, g, b, x + w + 8, y, FRAME.u + 24, FRAME.v, FRAME.clut + palette * 64, 8, 8);
    SPRITE_ADD(FRAME, r, g, b, x, y + h + 8, FRAME.u, FRAME.v + 24, FRAME.clut + palette * 64, 8, 8);
    SPRITE_ADD(FRAME, r, g, b, x + w + 8, y + h + 8, FRAME.u + 24, FRAME.v + 24, FRAME.clut + palette * 64, 8, 8);
    Options_DrawScaled(r, g, b, x + 8, y, FRAME.u + 8, FRAME.v, FRAME.clut + palette * 64, 8, 8, w, 8, FRAME.tpage,
                       0, 0, g_OrderingTable);
    Options_DrawScaled(r, g, b, x + 8, y + h + 8, FRAME.u + 8, FRAME.v + 24, FRAME.clut + palette * 64, 8, 8, w, 8,
                       FRAME.tpage, 0, 0, g_OrderingTable);
    Options_DrawScaled(r, g, b, x, y + 8, FRAME.u, FRAME.v + 8, FRAME.clut + palette * 64, 8, 8, 8, h, FRAME.tpage,
                       0, 0, g_OrderingTable);
    Options_DrawScaled(r, g, b, x + w + 8, y + 8, FRAME.u + 24, FRAME.v + 8, FRAME.clut + palette * 64, 8, 8, 8, h,
                       FRAME.tpage, 0, 0, g_OrderingTable);
}

#define SONG_LOCKED(track, flag) (g_BgmTestOrder[g_BgmTestIndex] == (track) && !g_SaveFlags.unlocked[flag])

void Sound_OptionsPage(void)
{
    int palette;

    Options_DrawHeading(1);

    if (PRESSED(0x10) && g_Options.popup == 0 && g_OptionsTransitionOn == 0) {
        Options_TransitionStart();
        Sfx_StopAll();
        Sfx_Play(0x201, -1, -1, -1);
        if (g_BgmTestActive) {
            Xa_RequestFade(30);
            Xa_SeekFile(15);
            g_BgmMenuNext = 1;
        }
    }
    if (Options_TransitionAtPeak()) {
        g_Options.submenu = 0;
        g_Options.row[0] = 0;
    }

    Options_DrawSlider(240, 99, g_BgmVolume >> 2, 0);
    if (g_Options.row[1] == 1 && g_Options.popup == 0)
        Options_SliderInput(0);
    if (!g_BgmFading)
        Xa_ApplyTrackVolume((u8)g_XaTrackPlaying);

    if (PRESSED(0x40) && g_Options.row[1] == 0 && g_Options.popup == 0 && g_Options.busy == 0 &&
        g_OptionsTransitionOn == 0) {
        g_Options.popup = 1;
        g_Options.popup_x = 174;
        g_Options.popup_y = 63;
        g_Options.popup_target_w = 86;
        g_Options.popup_target_h = 10;
        g_Options.popup_next = 4;
        g_Options.popup_armed = 1;
        g_Options.popup_delay = 0;
        g_Options.popup_step_w = 17;
        g_Options.popup_step_h = 2;
        if (g_SoundMode == 1)
            g_Options.popup_choice = 0;
        else
            g_Options.popup_choice = 1;
        Sfx_Play(0x201, -1, -1, -1);
    }
    if (g_Options.popup == 0 && g_OptionsTransitionOn == 0) {
        Options_InputUp(1);
        Options_InputDown(1);
    }
    Options_DrawCursor(1);

/* `palette` is one variable of the whole function: a new one in each block gives other registers. */
#define LABEL(k, text)                                                                                  \
    palette = g_Options.row[1] == (k) ? 6 : 5;                                                          \
    Font_DrawText(0x80, 0x80, 0x80, g_OptionsLabelPos[1][k].x, g_OptionsLabelPos[1][k].y, palette, 0, 1, text)
    LABEL(0, Sound_LabelSound);
    LABEL(1, Sound_LabelBgmVolume);
    LABEL(2, Sound_LabelBgmTest);
    LABEL(3, Sound_LabelSeVolume);
    LABEL(4, Sound_LabelSeTest);

#define SONG g_OptionsSprites[g_BgmTestOrder[g_BgmTestIndex] + 12]
    SPRITE_ADD(SONG, 0x80, 0x80, 0x80, 228, 119, SONG.u, SONG.v, SONG.clut, 192, 20);

    if (g_Options.row[1] == 2 && g_Options.popup == 0) {
        if (PRESSED(0x40) && g_OptionsTransitionOn == 0) {
            if (!g_BgmFading) {
                Xa_RequestFade(30);
                g_BgmFading = 1;
            }
            g_BgmMenuNext = 0;
            g_BgmTestActive = 1;
            Xa_SeekFile(g_BgmTestOrder[g_BgmTestIndex]);
        }
        if (PRESSED(0x2000)) {
            g_BgmTestIndex++;
            if (SONG_LOCKED(11, 1))
                g_BgmTestIndex++;
            if (SONG_LOCKED(6, 0))
                g_BgmTestIndex++;
            g_BgmTestIndex %= 12;
            g_SoundRepeat[0] = 0;
            Sfx_Play(0x200, -1, -1, -1);
        } else if (HELD(0x2000)) {
            if (++g_SoundRepeat[0] > 20 && !(g_OptionsFrame & 7)) {
                g_BgmTestIndex++;
                if (SONG_LOCKED(11, 1))
                    g_BgmTestIndex++;
                if (SONG_LOCKED(6, 0))
                    g_BgmTestIndex++;
                g_BgmTestIndex %= 12;
                Sfx_Play(0x200, -1, -1, -1);
            }
        } else {
            g_SoundRepeat[0] = 0;
        }
        if (PRESSED(0x8000)) {
            g_BgmTestIndex--;
            if (g_BgmTestIndex < 0)
                g_BgmTestIndex = 11;
            g_SoundRepeat[1] = 0;
            g_BgmTestIndex %= 12;
            if (SONG_LOCKED(6, 0))
                g_BgmTestIndex--;
            if (SONG_LOCKED(11, 1))
                g_BgmTestIndex--;
            Sfx_Play(0x200, -1, -1, -1);
        } else if (HELD(0x8000)) {
            if (++g_SoundRepeat[1] > 20 && !(g_OptionsFrame & 7)) {
                g_BgmTestIndex--;
                if (g_BgmTestIndex < 0)
                    g_BgmTestIndex = 11;
                g_BgmTestIndex %= 12;
                if (SONG_LOCKED(11, 1))     /* the other order: track 11 is not skipped when 6 is locked too */
                    g_BgmTestIndex--;
                if (SONG_LOCKED(6, 0))
                    g_BgmTestIndex--;
                Sfx_Play(0x200, -1, -1, -1);
            }
        } else {
            g_SoundRepeat[1] = 0;
        }
    }

    Options_DrawSlider(240, 143, (g_SeVolume >> 7) & 0xFF, 1);
    if (g_Options.row[1] == 3 && g_Options.popup == 0)
        Options_SliderInput(1);

    Font_DrawText(0x80, 0x80, 0x80, 228, 168, 10, 0, 1, g_VoiceNames[g_VoiceIndex]);
    if (g_Options.row[1] == 4 && g_Options.popup == 0) {
        if (PRESSED(0x40) && g_OptionsTransitionOn == 0) {
            Sfx_Stop(g_VoiceHandle);
            g_VoiceHandle = Sfx_Play(g_VoiceSfx[g_VoiceIndex], -1, -1, -1);
        }
        if (PRESSED(0x2000)) {
            if (++g_VoiceIndex >= 3)
                g_VoiceIndex = 0;
            g_SoundRepeat[2] = 0;
            Sfx_Play(0x200, -1, -1, -1);
        } else if (HELD(0x2000)) {
            if (++g_SoundRepeat[2] > 20 && !(g_OptionsFrame & 7)) {
                if (++g_VoiceIndex >= 3)
                    g_VoiceIndex = 0;
                Sfx_Play(0x200, -1, -1, -1);
            }
        } else {
            g_SoundRepeat[2] = 0;
        }
        if (PRESSED(0x8000)) {
            if (--g_VoiceIndex < 0)
                g_VoiceIndex = 2;
            g_SoundRepeat[3] = 0;
            Sfx_Play(0x200, -1, -1, -1);
        } else if (HELD(0x8000)) {
            if (++g_SoundRepeat[3] > 20 && !(g_OptionsFrame & 7)) {
                if (--g_VoiceIndex < 0)
                    g_VoiceIndex = 2;
                Sfx_Play(0x200, -1, -1, -1);
            }
        } else {
            g_SoundRepeat[3] = 0;
        }
    }

    Options_DrawPanel();

    SPRITE_ADD(g_OptionsSprites[1], 0x80, 0x80, 0x80, 358, 205, g_OptionsSprites[1].u, g_OptionsSprites[1].v + 28,
               g_OptionsSprites[1].clut + 128, 20, 14);
    SPRITE_ADD(g_OptionsSprites[10], 0x80, 0x80, 0x80, 382, 209, g_OptionsSprites[10].u, g_OptionsSprites[10].v,
               g_OptionsSprites[10].clut, 92, 8);
    if (g_Options.row[1] == 0 || g_Options.row[1] == 2 || g_Options.row[1] == 4) {
        SPRITE_ADD(g_OptionsSprites[1], 0x80, 0x80, 0x80, 282, 205, g_OptionsSprites[1].u, g_OptionsSprites[1].v,
                   g_OptionsSprites[1].clut, 20, 14);
        SPRITE_ADD(g_OptionsSprites[2], 0x80, 0x80, 0x80, 306, 209, g_OptionsSprites[2].u, g_OptionsSprites[2].v,
                   g_OptionsSprites[2].clut, 44, 8);
    }
}
