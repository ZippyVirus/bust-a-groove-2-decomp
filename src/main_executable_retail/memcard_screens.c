/*
 * memcard_screens.c -- the Options screen's memory card pages of the Main Executable: MemCard_LoadScreen 80025844 (LOAD)
 * and MemCard_SaveScreen 80026038 (SAVE). Names Likely: the texts they show say what they do.
 *
 * Like AutoSave_Enable and AutoSave_Run (memcard_menu.c), each is a state machine that runs once a frame. g_FlowPhase
 * is the state; a state asks the card something, waits for the yes/no box, or counts a timer down, and then
 * sets the next one. Phases 99, 100 and 101 are shared: "PUSH x BUTTON", fade out, and back to the menu.
 * Each frame ends with the message box: g_MsgLines lines from text g_MsgFirst on, each centred.
 *
 * LOAD: 1 probe, 2 "LOAD DATA ?", 4 "LOADING", 5 load and take over the sound settings.
 * SAVE: 1 probe, 2 is there a save already, 3 "OVERWRITE ?" or 5 "SAVE DATA ?", 7 "SAVING", 8 save; 20..24 format
 * an unformatted card first.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;

void Sound_UpdateVoiceSlots(void);                      /* 8002CFCC Likely */
int  MemCard_ProbeRetry(int port);                      /* 80023D90 Confirmed: 0 ok, 1 unformatted, 2 no card, -1 error */
int  MemCard_FileMissing(int port);                     /* 80023978 (annotated MemCard_FileExists): 0 = there is a save */
int  MemCard_LoadRetry(int port);                       /* 80023E90 Confirmed: 0 = loaded into g_Save */
int  MemCard_SaveRetry(int port);                       /* 80023E3C Likely: 0 ok, 1 no free block, -1 error */
int  MemCard_FormatRetry(int port);                     /* 80023DE8 Likely: 0 = formatted */
void Dialog_OpenYesNo(void);                            /* 80026AC8 Confirmed (yesno_box.c) */
int  Dialog_UpdateYesNo(int mode);                      /* 80026B28 Confirmed (yesno_box.c): -1 open, 0 YES, 1 NO */
void Dialog_DrawYesNo(void);                            /* 80026D94 Confirmed (yesno_box.c) */
int  Sfx_Play(int id, int volL, int volR, int pitch);   /* 8002D230 Confirmed (sfx_lookup.c) */
int  Font_TextWidth(const char *text, int font);        /* 8001FD40 Confirmed (font_text.c) */
int  Font_DrawText(int r, int g, int b, int x, int y, int style, int a6, int font, const char *text);  /* 8001F970 */
void Xa_ApplyTrackVolume(int fade);                     /* 80035BE0 Likely */
void SsSetMono(void);                                   /* 8003F25C PsyQ libsnd */
void SsSetStereo(void);                                 /* 8003F26C PsyQ libsnd */
void Options_FadeOut(void);                             /* 8009636C Options overlay, Speculative */
int  Options_FadeDone(void);                            /* 8009638C Options overlay, Speculative */
void Options_DrawBackground(int page);                  /* 80095C6C Options overlay, Speculative */
void Options_DrawFrame(void);                           /* 800963D0 Options overlay, Speculative */

typedef struct Pad { u16 held, pressed, unk_04, unk_06; } Pad;
typedef struct SaveData {
    u32 title[4];
    u8  sound_mode;             /* +10: 1 = mono */
    u16 xa_volume, sfx_volume;  /* +12 */
    u8  unk_16[0x6E];
} SaveData;

extern int g_FlowPhase;                 /* 8005E7B8 */
extern int g_FlowStep;                  /* 8005E7BC */
extern u8  g_SoundMode;                 /* 8005E6B8 */
extern u8  g_XaMasterVolume;            /* 8008A332 */
extern u16 g_SfxMasterVolume;           /* 8006EFA8 */
extern Pad g_Pad[2];                    /* 8005FD60 */
extern s16 g_MsgResult;                 /* 80060A32: the last probe result */
extern s16 g_MsgFirst;                  /* 80060A34: first message id, -1 none */
extern s16 g_MsgLines;                  /* 80060A36 */
extern u16 g_MsgStyle;                  /* 80060A38 */
extern s16 g_MsgTimer;                  /* 80060A3A */
extern s8  g_MsgYesNo;                  /* 80060A3D */
extern const char **g_MsgTexts[1];      /* 80052B44: one table of texts, [0][message id] */
extern u16 g_MsgYLoad[][2];             /* 80052A80: the first line's y, by the number of lines */
extern u16 g_MsgYSave[][2];             /* 80052A8C */
extern const char g_TextPush[];         /* 800103BC "PUSH " */
extern const char g_TextPushXButton[];  /* 800103AC "PUSH x BUTTON" */
extern const char g_TextX[];            /* 800103C4 the x glyph */
extern const char g_TextButton[];       /* 800103C8 "BUTTON" */
extern SaveData g_Save;                 /* 8004F650 */
extern SaveData g_SaveSnap;             /* 80191B60: Options' copy, to see what has changed since the last save */

#define PAD_CROSS 0x40

/* 80025844, Likely */
void MemCard_LoadScreen(void)
{
    int i;
    s16 x, w;

    Sound_UpdateVoiceSlots();
    switch (g_FlowPhase) {
    case 0:
        g_MsgResult = -1;
        g_MsgFirst = -1;
        g_MsgLines = 0;
        g_MsgTimer = 0;
        g_MsgStyle = 1;
        g_FlowPhase++;
        break;
    case 1:
        g_MsgResult = MemCard_ProbeRetry(0);
        switch (g_MsgResult) {
        case -1:
            g_MsgStyle = 2;
            g_MsgFirst = 1;
            g_MsgLines = 1;
            g_FlowPhase = 99;
            break;
        case 2:
            g_MsgStyle = 2;
            g_MsgFirst = 0;
            g_MsgLines = 1;
            g_FlowPhase = 99;
            break;
        case 1:
            g_MsgStyle = 2;
            g_MsgFirst = 5;
            g_MsgLines = 1;
            g_FlowPhase = 99;
            break;
        case 0:
            Dialog_OpenYesNo();
            g_FlowPhase++;
            break;
        }
        break;
    case 2:                                     /* "LOAD DATA ?" */
        g_MsgStyle = 1;
        g_MsgFirst = 9;
        g_MsgLines = 1;
        g_MsgYesNo = Dialog_UpdateYesNo(0);
        if (g_MsgYesNo >= 0) {
            g_MsgTimer = 2;
            g_FlowPhase++;
            if (g_MsgYesNo)
                Sfx_Play(0x201, -1, -1, -1);
            else
                Sfx_Play(0x14, -1, -1, -1);
        }
        Dialog_DrawYesNo();
        break;
    case 3:
        if (g_MsgTimer > 0) {
            g_MsgTimer--;
            Dialog_DrawYesNo();
        } else {
            switch (g_MsgYesNo) {
            case 0:
                g_MsgTimer = 2;
                g_FlowPhase++;
                break;
            case 1:
                g_FlowPhase = 100;
                break;
            }
        }
        break;
    case 4:                                     /* "LOADING DATA FROM MEMORY CARD" */
        if (g_MsgTimer > 0) {
            g_MsgStyle = 1;
            g_MsgFirst = 10;
            g_MsgLines = 1;
            g_MsgTimer--;
        } else {
            g_FlowPhase++;
        }
        break;
    case 5:
        if (MemCard_LoadRetry(0)) {
            g_MsgResult = MemCard_ProbeRetry(0);
            switch (g_MsgResult) {
            case -1:
                g_MsgStyle = 2;
                g_MsgFirst = 1;
                g_MsgLines = 1;
                g_FlowPhase = 99;
                break;
            case 2:
                Dialog_OpenYesNo();
                g_FlowPhase++;
                break;
            case 1:
                g_MsgStyle = 2;
                g_MsgFirst = 5;
                g_MsgLines = 1;
                g_FlowPhase = 99;
                break;
            default:
                g_MsgStyle = 2;
                g_MsgFirst = 3;
                g_MsgLines = 1;
                g_FlowPhase = 99;
                break;
            }
        } else {
            g_MsgStyle = 1;
            g_MsgFirst = 2;
            g_MsgLines = 1;
            g_FlowPhase = 99;
            g_SoundMode = g_Save.sound_mode;
            g_XaMasterVolume = g_Save.xa_volume;
            g_SfxMasterVolume = g_Save.sfx_volume;
            Xa_ApplyTrackVolume(15);
            if (g_SoundMode == 1)
                SsSetMono();
            else
                SsSetStereo();
        }
        break;
    case 6:                                     /* the card is gone: "DO YOU WANT TO CONTINUE THE LOAD ?" */
        g_MsgStyle = 2;
        g_MsgFirst = 11;
        g_MsgLines = 2;
        g_MsgYesNo = Dialog_UpdateYesNo(0);
        if (g_MsgYesNo >= 0) {
            g_MsgTimer = 2;
            g_FlowPhase++;
            Sfx_Play(0x201, -1, -1, -1);
        }
        Dialog_DrawYesNo();
        break;
    case 7:
        if (g_MsgTimer > 0) {
            g_MsgTimer--;
            Dialog_DrawYesNo();
        } else {
            switch (g_MsgYesNo) {
            case 0:
                g_FlowPhase++;
                break;
            case 1:
                g_MsgStyle = 2;
                g_MsgFirst = 13;
                g_MsgLines = 1;
                g_FlowPhase = 99;
                break;
            }
        }
        break;
    case 8:                                     /* "PLEASE PUSH THE x BUTTON WHEN A MEMORY CARD HAS BEEN PLACED" */
        g_MsgStyle = 15;
        g_MsgFirst = 32;
        g_MsgLines = 3;
        if ((g_Pad[0].pressed & PAD_CROSS) || (g_Pad[1].pressed & PAD_CROSS)) {
            g_MsgTimer = 60;
            g_FlowPhase++;
            Sfx_Play(0x201, -1, -1, -1);
        }
        break;
    case 9:
        if (g_MsgTimer > 0)
            g_MsgTimer--;
        else
            g_FlowPhase = 1;
        break;
    case 99:                                    /* "PUSH x BUTTON" in three pieces */
        x = ((0x200 - Font_TextWidth(g_TextPushXButton, 1)) >> 1) - 20;
        w = Font_DrawText(0x80, 0x80, 0x80, x, 184, 5, 0, 1, g_TextPush);
        w += Font_DrawText(0x80, 0x80, 0x80, (s16)(x + w), 184, 5, 0, 1, g_TextX);
        Font_DrawText(0x80, 0x80, 0x80, (s16)(x + w), 184, 5, 0, 1, g_TextButton);
        if ((g_Pad[0].pressed & PAD_CROSS) || (g_Pad[1].pressed & PAD_CROSS)) {
            Sfx_Play(0x201, -1, -1, -1);
            g_FlowPhase = 100;
        }
        break;
    case 100:
        Options_FadeOut();
        g_FlowPhase++;
        break;
    case 101:
        if (Options_FadeDone()) {
            g_FlowStep = 0;
            g_FlowPhase = 0;
        }
        break;
    }

    if (g_MsgLines > 0 && g_MsgFirst != -1) {
        for (i = 0; i < g_MsgLines; i++) {
            Font_DrawText(0x80, 0x80, 0x80,
                          (s16)(((0x200 - Font_TextWidth(g_MsgTexts[0][g_MsgFirst + i], 2)) >> 1) - 20),
                          (s16)(g_MsgYLoad[g_MsgLines - 1][0] + i * 16), g_MsgStyle, 0, 2,
                          g_MsgTexts[0][g_MsgFirst + i]);
        }
    }
    Options_DrawBackground(3);
    Options_DrawFrame();
}

/* 80026038, Likely */
void MemCard_SaveScreen(void)
{
    int i;
    s16 x, w;

    Sound_UpdateVoiceSlots();
    switch (g_FlowPhase) {
    case 0:
        g_MsgResult = -1;
        g_MsgFirst = -1;
        g_MsgLines = 0;
        g_MsgTimer = 0;
        g_MsgStyle = 1;
        g_FlowPhase++;
        break;
    case 1:
        g_MsgResult = MemCard_ProbeRetry(0);
        switch (g_MsgResult) {
        case 0:
            g_FlowPhase++;
            break;
        case -1:
            g_MsgStyle = 2;
            g_MsgFirst = 1;
            g_MsgLines = 1;
            g_FlowPhase = 99;
            break;
        case 2:
            g_MsgStyle = 2;
            g_MsgFirst = 0;
            g_MsgLines = 1;
            g_FlowPhase = 99;
            break;
        case 1:
            Dialog_OpenYesNo();
            g_FlowPhase = 20;
            break;
        }
        break;
    case 2:
        if (MemCard_FileMissing(0) == 0) {      /* "DO YOU WANT TO OVERWRITE YOUR PREVIOUSLY SAVED GAME ?" */
            g_MsgStyle = 15;
            g_MsgFirst = 17;
            g_MsgLines = 2;
            Dialog_OpenYesNo();
            g_FlowPhase = 3;
        } else {                                /* "SAVE DATA ?" */
            g_MsgStyle = 1;
            g_MsgFirst = 16;
            g_MsgLines = 1;
            Dialog_OpenYesNo();
            g_FlowPhase = 5;
        }
        break;
    case 3:
        g_MsgYesNo = Dialog_UpdateYesNo(0);
        if (g_MsgYesNo >= 0) {
            g_MsgTimer = 2;
            g_FlowPhase++;
            if (g_MsgYesNo)
                Sfx_Play(0x201, -1, -1, -1);
            else
                Sfx_Play(0x14, -1, -1, -1);
        }
        Dialog_DrawYesNo();
        break;
    case 4:                                     /* overwrite: the save must still be there */
        if (g_MsgTimer > 0) {
            g_MsgTimer--;
            Dialog_DrawYesNo();
        } else {
            switch (g_MsgYesNo) {
            case 0:
                g_MsgTimer = 2;
                if (MemCard_ProbeRetry(0) == 0) {
                    if (MemCard_FileMissing(0) == 0)
                        g_FlowPhase = 7;
                    else
                        g_FlowPhase = 1;
                } else {
                    g_FlowPhase = 1;
                }
                break;
            case 1:
                g_FlowPhase = 100;
                break;
            }
        }
        break;
    case 5:
        g_MsgYesNo = Dialog_UpdateYesNo(0);
        if (g_MsgYesNo >= 0) {
            g_MsgTimer = 2;
            g_FlowPhase++;
            if (g_MsgYesNo)
                Sfx_Play(0x201, -1, -1, -1);
            else
                Sfx_Play(0x14, -1, -1, -1);
        }
        Dialog_DrawYesNo();
        break;
    case 6:                                     /* a new save: there must still be none */
        if (g_MsgTimer > 0) {
            g_MsgTimer--;
            Dialog_DrawYesNo();
        } else {
            switch (g_MsgYesNo) {
            case 0:
                g_MsgTimer = 2;
                if (MemCard_ProbeRetry(0) == 0 && MemCard_FileMissing(0))
                    g_FlowPhase = 7;
                else
                    g_FlowPhase = 1;
                break;
            case 1:
                g_FlowPhase = 100;
                break;
            }
        }
        break;
    case 7:                                     /* "SAVING DATA TO MEMORY CARD", then the sound settings */
        if (g_MsgTimer > 0) {
            g_MsgStyle = 1;
            g_MsgFirst = 19;
            g_MsgLines = 1;
            g_MsgTimer--;
        } else {
            g_FlowPhase++;
            g_Save.sound_mode = g_SoundMode;
            g_Save.xa_volume = g_XaMasterVolume;
            g_Save.sfx_volume = g_SfxMasterVolume;
        }
        break;
    case 8:
        switch (MemCard_SaveRetry(0)) {
        case 0:
            g_MsgStyle = 1;
            g_MsgFirst = 20;
            g_MsgLines = 1;
            g_FlowPhase = 99;
            g_SaveSnap = g_Save;
            break;
        case 1:
            g_MsgStyle = 2;
            g_MsgFirst = 21;
            g_MsgLines = 2;
            g_FlowPhase = 99;
            break;
        default:
            g_MsgResult = MemCard_ProbeRetry(0);
            switch (g_MsgResult) {
            case 0:
                g_MsgStyle = 2;
                g_MsgFirst = 4;
                g_MsgLines = 1;
                g_FlowPhase = 99;
                break;
            case 2:
                Dialog_OpenYesNo();
                g_FlowPhase++;
                break;
            case 1:
                Dialog_OpenYesNo();
                g_FlowPhase = 20;
                break;
            }
            break;
        }
        break;
    case 9:                                     /* the card is gone: "DO YOU WANT TO CONTINUE THE SAVE ?" */
        g_MsgStyle = 2;
        g_MsgFirst = 23;
        g_MsgLines = 2;
        g_MsgYesNo = Dialog_UpdateYesNo(0);
        if (g_MsgYesNo >= 0) {
            g_MsgTimer = 2;
            g_FlowPhase++;
            Sfx_Play(0x201, -1, -1, -1);
        }
        Dialog_DrawYesNo();
        break;
    case 10:
        if (g_MsgTimer > 0) {
            g_MsgTimer--;
            Dialog_DrawYesNo();
        } else {
            switch (g_MsgYesNo) {
            case 0:
                g_FlowPhase++;
                break;
            case 1:
                g_MsgStyle = 2;
                g_MsgFirst = 4;
                g_MsgLines = 1;
                g_FlowPhase = 99;
                break;
            }
        }
        break;
    case 11:
        g_MsgStyle = 15;
        g_MsgFirst = 32;
        g_MsgLines = 3;
        if ((g_Pad[0].pressed & PAD_CROSS) || (g_Pad[1].pressed & PAD_CROSS)) {
            g_MsgTimer = 60;
            g_FlowPhase++;
            Sfx_Play(0x201, -1, -1, -1);
        }
        break;
    case 12:
        if (g_MsgTimer > 0)
            g_MsgTimer--;
        else
            g_FlowPhase = 1;
        break;
    case 20:                                    /* "MEMORY CARD IS UNFORMATTED, DO YOU WISH TO FORMAT ?" */
        g_MsgStyle = 2;
        g_MsgFirst = 5;
        g_MsgLines = 2;
        g_MsgYesNo = Dialog_UpdateYesNo(0);
        if (g_MsgYesNo >= 0) {
            g_MsgTimer = 2;
            g_FlowPhase++;
            Sfx_Play(0x201, -1, -1, -1);
        }
        Dialog_DrawYesNo();
        break;
    case 21:
        if (g_MsgTimer > 0) {
            g_MsgTimer--;
            Dialog_DrawYesNo();
        } else {
            switch (g_MsgYesNo) {
            case 0:
                g_MsgTimer = 2;
                if (MemCard_ProbeRetry(0) == 1)
                    g_FlowPhase++;
                else
                    g_FlowPhase = 1;
                break;
            case 1:
                g_FlowPhase = 100;
                break;
            }
        }
        break;
    case 22:                                    /* "FORMATTING MEMORY CARD" */
        if (g_MsgTimer > 0) {
            g_MsgStyle = 1;
            g_MsgFirst = 14;
            g_MsgLines = 1;
            g_MsgTimer--;
        } else {
            g_FlowPhase++;
        }
        break;
    case 23:
        if (MemCard_FormatRetry(0) == 0)
            g_FlowPhase = 30;
        else
            g_FlowPhase++;
        break;
    case 24:
        g_MsgResult = MemCard_ProbeRetry(0);
        if (g_MsgResult == 2) {
            g_MsgStyle = 2;
            g_MsgFirst = 0;
            g_MsgLines = 1;
            g_FlowPhase = 99;
        } else {
            g_MsgStyle = 2;
            g_MsgFirst = 1;
            g_MsgLines = 1;
            g_FlowPhase = 99;
        }
        break;
    case 30:                                    /* formatted: go on with the save */
        g_MsgTimer = 2;
        Sfx_Play(0x14, -1, -1, -1);
        if (MemCard_ProbeRetry(0) == 0) {
            if (MemCard_FileMissing(0) == 0)
                g_FlowPhase = 1;
            else
                g_FlowPhase = 7;
        } else {
            g_FlowPhase = 1;
        }
        break;
    case 99:
        x = ((0x200 - Font_TextWidth(g_TextPushXButton, 1)) >> 1) - 20;
        w = Font_DrawText(0x80, 0x80, 0x80, x, 184, 5, 0, 1, g_TextPush);
        w += Font_DrawText(0x80, 0x80, 0x80, (s16)(x + w), 184, 5, 0, 1, g_TextX);
        Font_DrawText(0x80, 0x80, 0x80, (s16)(x + w), 184, 5, 0, 1, g_TextButton);
        if ((g_Pad[0].pressed & PAD_CROSS) || (g_Pad[1].pressed & PAD_CROSS)) {
            g_FlowPhase = 100;
            Sfx_Play(0x201, -1, -1, -1);
        }
        break;
    case 100:
        Options_FadeOut();
        g_FlowPhase++;
        break;
    case 101:
        if (Options_FadeDone()) {
            g_FlowStep = 0;
            g_FlowPhase = 0;
        }
        break;
    }

    if (g_MsgLines > 0 && g_MsgFirst != -1) {
        for (i = 0; i < g_MsgLines; i++) {
            Font_DrawText(0x80, 0x80, 0x80,
                          (s16)(((0x200 - Font_TextWidth(g_MsgTexts[0][g_MsgFirst + i], 2)) >> 1) - 20),
                          (s16)(g_MsgYSave[g_MsgLines - 1][0] + i * 16), g_MsgStyle, 0, 2,
                          g_MsgTexts[0][g_MsgFirst + i]);
        }
    }
    Options_DrawBackground(4);
    Options_DrawFrame();
}
