/* Retail USA Title and Options: the options screen's set-up, frame routine, pages and popups.
 *
 * Three function tables drive it: g_OptionsPages by submenu, g_MemoryCardSteps by g_FlowStep, and g_OptionsPopupSteps by
 * the state of the small popup. A page change waits for the panel's flash: the page is switched at its brightest frame
 * (Options_TransitionAtPeak). */
#include "bag2_options.h"

extern s32 g_NextScreen;        /* 80060A40 what state 0x20 does: 6 = auto save, then the title */
extern const char Options_LabelSoundOption[];   /* 8008F76C */
extern const char Options_LabelMemoryCard[];    /* 8008F77C */
extern const char Options_LabelVibration[];     /* 8008F788 */
extern const char Options_LabelSaveData[];      /* 8008F7C8 */
extern const char Options_LabelLoadData[];      /* 8008F7D4 */
extern const char Options_LabelAutoSave[];      /* 8008F7E0 */
void SsSetMono(void);           /* 8003F25C */
void SsSetStereo(void);         /* 8003F26C */

/* 80092564: main state 0x14. Loads pictures and sounds, starts the menu song and keeps a copy of the save block, so
 * that leaving can tell whether anything changed. */
void Options_Init(void)
{
    void *bank;
    int i;

    Sound_SetReverb(3, 0x7F, 0x7F);
    Frame_ResetGraphics();
    do {
        Archive_LoadEntry(g_OptionsArchiveEntry, g_RankingArchive);
    } while (!Archive_Valid(g_RankingArchive));
    Archive_GetChild(g_RankingArchive, 0, &bank);
    g_OptionsSoundBank = Sound_OpenBankGroup(bank, 0);
    TimTable_DecompressUpload(g_OptionsSprites, g_RankingArchive, 1);
    Xa_Stop();
    Xa_Update(0);
    Xa_SeekFile(15);
    Xa_ApplyTrackVolume(15);
    Xa_Play(15, 0);
    Sound_SetMixLevel(0x28, 0x28);

    for (i = 0; i < 20; i++)
        g_Options.row[i] = 0;
    g_OptionsLeaving = 0;
    g_Options.submenu = 0;
    g_Options.popup = 0;
    g_OptionsFrame = 0;
    g_BgmMenuNext = 1;
    g_BgmTestActive = 0;
    g_BgmTestIndex = 0;
    g_VoiceIndex = 0;
    g_BgmFading = 0;
    g_VoiceHandle = 0;
    g_OptionsRepeating[0] = 0;
    g_OptionsRepeating[1] = 0;
    g_OptionsHoldTimer[0] = 0;
    g_OptionsHoldTimer[1] = 0;
    g_OptionsBrightness = 180;
    g_OptionsTransitionOn = 0;
    g_OptionsBrightening = 1;
    g_OptionsUnknownB5C = 1;
    g_OptionsCursorMode = 2;
    g_OptionsCursorTick = 0;
    if (g_Save.vibration)
        g_Options.row[3] = 0;
    else
        g_Options.row[3] = 1;
    if (g_SoundMode == 1)
        g_Options.row[5] = 0;
    else
        g_Options.row[5] = 1;
    if (g_Save.auto_save)
        g_Options.row[4] = 0;
    else
        g_Options.row[4] = 1;
    g_GlobalState = 0x15;
    g_FlowPhase = 0;
    g_FlowStep = 0;
    g_OptionsSaveBefore = g_Save;
}

/* 800927F4 */
void Options_CloseAudio(void)
{
    Sound_CloseBanksFrom(g_OptionsSoundBank);
    Sound_SetMixLevel(0, 0);
}

/* 80092828: main state 0x15, one frame. The three lamps at the right blink with periods of their own. Leaving fades the
 * song out, flashes the panel and goes on to the title, by way of the auto save when a setting changed. */
#define LAMP g_OptionsSprites[8]
#define LAMP_ADD(y, step)                                                                                           \
    SPRITE_ADD_BLEND(LAMP, 0x80, 0x80, 0x80, 459, y, LAMP.u, LAMP.v,                                                \
                     LAMP.clut + g_OptionsLampPalette[(step) & 15] * 64, 24, 15, 2);                                \
    SPRITE_ADD_BLEND(LAMP, 0x80, 0x80, 0x80, 464, (y) + 3, LAMP.u, LAMP.v, LAMP.clut + 8 * 64, 24, 15, 2)

void Options_Update(void)
{
    g_Options.busy = 0;
    Frame_Begin();
    Options_PopupUpdate();
    Options_TransitionUpdate();
    g_OptionsPages[g_Options.submenu]();

    LAMP_ADD(57, g_OptionsFrame / 8);
    LAMP_ADD(82, (g_OptionsFrame + 0x7FE) / 12);
    LAMP_ADD(107, (g_OptionsFrame + 0x400) / 10);
    Sound_UpdateVoiceSlots();
    Xa_Update(0);

    switch (g_OptionsLeaving) {
    case 1:
        if (g_XaTrackPlaying == -1 && g_SfxSlots[g_VoiceHandle].sound == 0xFFFF) {
            Options_TransitionStart();
            g_OptionsLeaving++;
        }
        break;
    case 2:
        if (Options_TransitionAtPeak()) {
            Options_CloseAudio();
            if (g_Save.auto_save == 1 &&
                (g_SoundMode != g_OptionsSaveBefore.sound_mode || g_BgmVolume != g_OptionsSaveBefore.bgm_volume ||
                 (s16)g_SeVolume != g_OptionsSaveBefore.se_volume || g_Save.vibration != g_OptionsSaveBefore.vibration ||
                 g_OptionsSaveBefore.auto_save != 1)) {
                g_GlobalState = 0x20;
                g_FlowPhase = 0;
                g_NextScreen = 6;
            } else {
                g_GlobalState = 6;
            }
        }
        break;
    }
    if (g_OptionsLeaving == 0 && g_XaTrackPlaying == -1) {
        if (g_BgmMenuNext) {
            Xa_ApplyTrackVolume(15);
            Xa_Play(15, 0);
            g_BgmTestActive = 0;
        } else {
            Xa_ApplyTrackVolume((u8)g_BgmTestOrder[g_BgmTestIndex]);
            Xa_Play(g_BgmTestOrder[g_BgmTestIndex], 0);
            g_BgmMenuNext = 1;
        }
        g_BgmFading = 0;
    }
    Options_DrawSolidRect(0x78, 0xB0, 0xD0, 0, 0, 0x200, 0xF0, 0);
    g_OptionsFrame++;
}

/* The button line: Triangle and its caption at the right, Cross and its caption at the left. */
#define BUTTONS g_OptionsSprites[1]
#define DRAW_BUTTON_LINE                                                                                            \
    SPRITE_ADD(BUTTONS, 0x80, 0x80, 0x80, 358, 205, BUTTONS.u, BUTTONS.v + 28, BUTTONS.clut + 2 * 64, 20, 14);      \
    SPRITE_ADD(g_OptionsSprites[10], 0x80, 0x80, 0x80, 382, 209, g_OptionsSprites[10].u, g_OptionsSprites[10].v,    \
               g_OptionsSprites[10].clut, 92, 8);                                                                   \
    SPRITE_ADD(BUTTONS, 0x80, 0x80, 0x80, 282, 205, BUTTONS.u, BUTTONS.v, BUTTONS.clut, 20, 14);                    \
    SPRITE_ADD(g_OptionsSprites[2], 0x80, 0x80, 0x80, 306, 209, g_OptionsSprites[2].u, g_OptionsSprites[2].v,       \
               g_OptionsSprites[2].clut, 44, 8)

/* 8009311C: sound option, memory card, vibration. The last opens a popup, the others a page. */
void Options_MainList(void)
{
    int palette;

    Options_DrawHeading(0);

    if (PRESSED(0x10) && g_Options.popup == 0 && g_OptionsLeaving == 0 && g_OptionsTransitionOn == 0) {
        Xa_RequestFade(10);
        g_OptionsLeaving = 1;
        g_VoiceHandle = Sfx_Play(0x201, -1, -1, -1);
    }
    if (PRESSED(0x40) && g_Options.row[0] == 2 && g_Options.popup == 0 && g_Options.busy == 0 &&
        g_OptionsTransitionOn == 0 && g_OptionsLeaving == 0) {
        g_Options.popup = 1;
        g_Options.popup_x = 234;
        g_Options.popup_y = 143;
        g_Options.popup_target_w = 42;
        g_Options.popup_target_h = 10;
        g_Options.popup_next = 2;
        g_Options.popup_armed = 1;
        g_Options.popup_delay = 0;
        g_Options.popup_step_w = 8;
        g_Options.popup_step_h = 2;
        if (g_Save.vibration)
            g_Options.row[3] = 0;
        else
            g_Options.row[3] = 1;
        Sfx_Play(0x201, -1, -1, -1);
    }
    if (PRESSED(0x40) && g_Options.row[0] != 2 && g_Options.popup == 0 && g_OptionsLeaving == 0 &&
        g_OptionsTransitionOn == 0) {
        Options_TransitionStart();
        Sfx_Play(0x201, -1, -1, -1);
    }
    if (Options_TransitionAtPeak()) {
        switch (g_Options.row[0]) {
        case 0:
            g_Options.submenu = 1;
            g_Options.row[1] = 0;
            break;
        case 1:
            g_Options.submenu = 2;
            g_Options.row[2] = 0;
            break;
        }
    }
    if (g_Options.popup == 0 && g_OptionsTransitionOn == 0 && g_OptionsLeaving == 0) {
        Options_InputUp(0);
        Options_InputDown(0);
    }
    Options_DrawCursor(0);
    MENU_LABEL(0, 0, Options_LabelSoundOption);
    MENU_LABEL(0, 1, Options_LabelMemoryCard);
    MENU_LABEL(0, 2, Options_LabelVibration);
    Options_DrawPanel();
    DRAW_BUTTON_LINE;
}

/* 80094A74: submenu 2 runs the memory card menu or one of the card routines. */
void Options_MemoryCardPage(void)
{
    g_MemoryCardSteps[g_FlowStep]();
}

/* 80094AB4: save, load, auto save. g_OptionsUnknownB5C is 0 while the way back to the main list runs. */
void Options_MemoryCardMenu(void)
{
    int palette;

    Options_DrawHeading(2);

    if (PRESSED(0x10) && g_Options.popup == 0 && g_OptionsTransitionOn == 0) {
        Options_TransitionStart();
        Sfx_Play(0x201, -1, -1, -1);
        g_OptionsUnknownB5C = 0;
    }
    if (Options_TransitionAtPeak() && g_Options.popup == 0) {
        if (g_OptionsUnknownB5C != 0) {
            switch (g_Options.row[2]) {
            case 0:
                g_FlowStep = 1;
                break;
            case 1:
                g_FlowStep = 2;
                break;
            }
        } else {
            g_Options.submenu = 0;
            g_Options.row[0] = 0;
        }
    }
    if (PRESSED(0x40) && g_OptionsTransitionOn == 0) {
        if (g_Options.row[2] == 2) {
            if (g_Options.busy == 0 && g_Options.popup == 0) {
                g_Options.popup = 1;
                g_Options.popup_x = 242;
                g_Options.popup_y = 143;
                g_Options.popup_target_w = 42;
                g_Options.popup_target_h = 10;
                g_Options.popup_next = 3;
                g_Options.popup_armed = 1;
                g_Options.popup_delay = 0;
                g_Options.popup_step_w = 8;
                g_Options.popup_step_h = 2;
                if (g_Save.auto_save)
                    g_Options.row[4] = 0;
                else
                    g_Options.row[4] = 1;
                Sfx_Play(0x201, -1, -1, -1);
            }
        } else {
            Options_TransitionStart();
            Sfx_Play(0x201, -1, -1, -1);
        }
    }
    if (g_Options.popup == 0 && g_OptionsTransitionOn == 0) {
        Options_InputUp(2);
        Options_InputDown(2);
    }
    Options_DrawCursor(2);
    MENU_LABEL(2, 0, Options_LabelSaveData);
    MENU_LABEL(2, 1, Options_LabelLoadData);
    MENU_LABEL(2, 2, Options_LabelAutoSave);
    Options_DrawPanel();
    DRAW_BUTTON_LINE;
}

/* 800951A0 */
void Options_PopupUpdate(void)
{
    g_OptionsPopupSteps[g_Options.popup]();
}

/* 800951E0: popup state 0 */
void Options_PopupClosed(void)
{
}

/* One of the two answers in a popup, in the second palette while the cursor is on it. */
#define WORDS g_OptionsSprites[6]
#define POPUP_WORD(chosen, y, v_offset, width, height)                                                              \
    palette = (chosen);                                                                                             \
    SPRITE_ADD(WORDS, 0x80, 0x80, 0x80, g_Options.popup_x + 8, g_Options.popup_y + (y), WORDS.u,                    \
               WORDS.v + (v_offset), WORDS.clut + palette * 64, width, height)
#define POPUP_FRAME                                                                                                 \
    Options_DrawPopupFrame(g_Options.popup_x, g_Options.popup_y, g_Options.popup_target_w, g_Options.popup_target_h, 0x80, 0x80,  \
                           0x80, 0)

/* 800952DC: ON or OFF, for vibration (popup 2) and auto save (popup 3). Auto save ON goes on to the card routine.
 * `on` is set before the button test: literal ones are loaded at each use and give other registers. */
void Options_PopupOnOff(void)
{
    int palette, on;

    POPUP_WORD(g_Options.row[g_Options.popup + 1] == 0, 3, 0, 30, 8);
    POPUP_WORD(g_Options.row[g_Options.popup + 1] == 1, 14, 8, 41, 8);
    POPUP_FRAME;
    on = 1;
    if (PRESSED(0x40) && g_OptionsTransitionOn == 0) {
        if (g_Options.popup == 2) {
            if (g_Options.row[3] == 0)
                g_Save.vibration = on;
            else
                g_Save.vibration = 0;
            g_Options.popup = 0;
            g_Options.busy = 1;
        } else if (g_Options.row[4] == 0) {
            Options_TransitionStart();
            g_Save.auto_save = on;
        } else {
            g_Options.popup = 0;
            g_Options.busy = 1;
            g_Save.auto_save = 0;
        }
        Sfx_Play(0x201, -1, -1, -1);
    }
    if (Options_TransitionAtPeak() && g_Options.popup != 2) {
        g_FlowStep = 3;
        g_Options.popup = 0;
        g_Options.busy = 1;
    }
    Options_PopupInputUp(g_Options.popup + 1);
    Options_PopupInputDown(g_Options.popup + 1);
}

/* 800956A0: STEREO or MONAURAL */
void Options_PopupSound(void)
{
    int palette;

    POPUP_WORD(g_Options.row[5] == 0, 3, 16, 64, 8);
    POPUP_WORD(g_Options.row[5] == 1, 14, 24, 86, 8);
    POPUP_FRAME;
    if (PRESSED(0x40)) {
        if (g_Options.row[5] == 0) {
            SsSetMono();
            g_SoundMode = 1;
        } else {
            SsSetStereo();
            g_SoundMode = 0;
        }
        g_Options.popup = 0;
        g_Options.busy = 1;
        Sfx_Play(0x201, -1, -1, -1);
    }
    Options_PopupInputUp(5);
    Options_PopupInputDown(5);
}

/* 800959CC: popup state 5, two words and a cursor but no choice. Nothing in the options sets this state. */
void Options_PopupUnused(void)
{
    int palette;

    POPUP_WORD(g_Options.row[6] == 0, 3, 77, 32, 9);
    POPUP_WORD(g_Options.row[6] == 1, 14, 88, 31, 9);
    POPUP_FRAME;
    Options_PopupInputUp(6);
    Options_PopupInputDown(6);
}
