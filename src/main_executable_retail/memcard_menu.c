/*
 * memcard_menu.c -- the memory card state machines of the Main Executable that run without an Options page of their own:
 *
 *   AutoSave_Enable   8002414C  Options step 3: AUTO SAVE was switched ON
 *   MemCard_BootLoad  80024B18  global state 1: loads the save when the console starts
 *   AutoSave_Run      80024EA0  global state 32: the game saves by itself (Options exit, campaign clear, name entry)
 *
 * Names Likely. Read in Ghidra and proven equal to the retail bytes by tools/main_exe_diff.py (units in
 * tools/main_exe_units/memcard_menu.py, randomized states); the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * All three work like the card pages in memcard_screens.c: they run once a frame, g_FlowPhase is the state, and the frame ends
 * with a message box of g_MsgLines lines from text g_MsgFirst on.
 *
 * The two that save first MERGE, so that no progress is lost when the card holds more than the RAM does (say, another evening's
 * save): the RAM's save block is put aside, the card's is loaded over it, and then every flag that was set in the RAM is
 * set again with OR. 0 | 1 = 1 and 1 | 0 = 1: a dancer unlocked in either one stays unlocked. The sound settings, vibration
 * and the ranking come from the RAM alone.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;

void Sound_UpdateVoiceSlots(void);                      /* 8002CFCC Likely */
void Frame_Begin(void);                                 /* 8002C7F0 Confirmed */
void Frame_ResetGraphics(void);                         /* 8002CA20 Confirmed */
void Frame_EndCleanup(void);                            /* 8002C9CC Confirmed */
void Xa_Stop(void);                                     /* 800356F8 Likely */
void Xa_ApplyTrackVolume(int fade);                     /* 80035BE0 Likely */
void SsSetMono(void);                                   /* 8003F25C PsyQ libsnd */
void SsSetStereo(void);                                 /* 8003F26C PsyQ libsnd */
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
void Options_FadeOut(void);                             /* 8009636C Options overlay, Speculative */
int  Options_FadeDone(void);                            /* 8009638C Options overlay, Speculative */
void Options_DrawBackground(int page);                  /* 80095C6C Options overlay, Speculative */
void Options_DrawFrame(void);                           /* 800963D0 Options overlay, Speculative */

typedef struct Pad { u16 held, pressed, unk_04, unk_06; } Pad;
typedef struct RankRow { u32 words[3]; } RankRow;       /* a name and its score */
typedef struct SaveData {       /* 0x84 bytes */
    u32 title[4];
    u8  sound_mode;             /* +10: 1 = mono */
    u16 xa_volume, sfx_volume;  /* +12 */
    u8  vibration;              /* +16 */
    u8  unlocked[8];            /* +17 */
    u8  cleared[18];            /* +1F */
    u8  routes[4];              /* +31 */
    RankRow ranking[6];         /* +38 */
    u8  auto_save;              /* +80 */
} SaveData;

extern int g_FlowPhase;                 /* 8005E7B8 */
extern int g_FlowStep;                  /* 8005E7BC */
extern int g_GlobalState;               /* 8005E7B4 */
extern int g_UnknownE6B4;               /* 8005E6B4 */
extern u8  g_SoundMode;                 /* 8005E6B8 */
extern u8  g_XaMasterVolume;            /* 8008A332 */
extern s16 g_SfxMasterVolume;           /* 8006EFA8 */
extern Pad g_Pad[2];                    /* 8005FD60 */
extern s16 g_MsgResult;                 /* 80060A32: the last probe result */
extern s16 g_MsgFirst;                  /* 80060A34: first message id, -1 none */
extern s16 g_MsgLines;                  /* 80060A36 */
extern u16 g_MsgStyle;                  /* 80060A38 */
extern s16 g_MsgTimer;                  /* 80060A3A */
extern s8  g_MsgYesNo;                  /* 80060A3D */
extern s8  g_CardError;                 /* 80060A14: AutoSave_Run's error kind 1..5 */
extern u8  g_AutoSaveFlag984;           /* 80060984 */
extern int g_AutoSaveReturnState;       /* 80060A40 */
extern int g_AutoSaveNextState;         /* 80060A44 */
extern u8  g_AutoSaveNextMode;          /* 80060A48 */
extern int g_NextState;                 /* 80060CC0 */
extern u8  g_NextOverlayMode;           /* 80060CC4 */
extern const char **g_MsgTexts[1];      /* 80052B44: one table of texts, [0][message id] */
extern u16 g_MsgYOptions[][2];          /* 80052A5C: the first line's y, by the number of lines */
extern u16 g_MsgYBoot[][2];             /* 80052A68 */
extern u16 g_MsgYAutoSave[][2];         /* 80052A74 */
extern const char g_TextPush[];         /* 800103BC "PUSH " */
extern const char g_TextPushXButton[];  /* 800103AC "PUSH x BUTTON" */
extern const char g_TextX[];            /* 800103C4 the x glyph */
extern const char g_TextButton[];       /* 800103C8 "BUTTON" */
extern SaveData g_Save;                 /* 8004F650 */
extern SaveData g_SaveBackupA;          /* 80060900: the RAM's save while AutoSave_Enable loads the card's */
extern SaveData g_SaveBackupB;          /* 80060990: the same for AutoSave_Run */
extern SaveData g_SaveSnap;             /* 80191B60: Options' copy, to see what has changed since the last save */

#define PAD_CROSS 0x40

/* The two halves of a merge, written out in both routines. `i` is the routine's loop counter. */
#define MERGE_PROGRESS(ram)                                                                                     \
    for (i = 0; i < sizeof(g_Save.unlocked); i++)                                                               \
        g_Save.unlocked[i] |= (ram).unlocked[i];                                                                \
    for (i = 0; i < sizeof(g_Save.cleared); i++)                                                                \
        g_Save.cleared[i] |= (ram).cleared[i];                                                                  \
    for (i = 0; i < sizeof(g_Save.routes); i++)                                                                 \
        g_Save.routes[i] |= (ram).routes[i]
#define KEEP_SETTINGS(ram)                                                                                      \
    g_Save.sound_mode = g_SoundMode;                                                                            \
    g_Save.xa_volume = g_XaMasterVolume;                                                                        \
    g_Save.sfx_volume = g_SfxMasterVolume;                                                                      \
    g_Save.vibration = (ram).vibration;                                                                         \
    for (i = 0; i < 6; i++)                                                                                     \
        g_Save.ranking[i] = (ram).ranking[i]

/* 8002414C, Likely */
void AutoSave_Enable(void)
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
        g_AutoSaveFlag984 = 0;
        g_FlowPhase++;
        break;
    case 1:
        g_MsgResult = MemCard_ProbeRetry(0);
        switch (g_MsgResult) {
        case -1:
            g_MsgStyle = 2;
            g_MsgFirst = 1;
            g_MsgLines = 1;
            g_FlowPhase = 90;
            break;
        case 2:
            g_MsgStyle = 2;
            g_MsgFirst = 0;
            g_MsgLines = 1;
            g_FlowPhase = 90;
            break;
        case 1:
            Dialog_OpenYesNo();
            g_FlowPhase = 20;
            break;
        case 0:
            g_FlowPhase++;
            g_SaveBackupA = g_Save;
            break;
        }
        break;
    case 2:                                     /* is there a save already, and did anything change? */
        if (MemCard_FileMissing(0) == 0) {
            if (g_SoundMode != g_SaveSnap.sound_mode || g_XaMasterVolume != g_SaveSnap.xa_volume
                || g_SfxMasterVolume != g_SaveSnap.sfx_volume || g_Save.vibration != g_SaveSnap.vibration
                || g_Save.auto_save != g_SaveSnap.auto_save)
                g_FlowPhase++;
            else
                g_FlowPhase = 100;
        } else {
            g_MsgTimer = 16;
            g_FlowPhase = 4;
        }
        break;
    case 3:
        MemCard_LoadRetry(0);
        MERGE_PROGRESS(g_SaveBackupA);
        g_MsgTimer = 16;
        g_FlowPhase++;
        break;
    case 4:                                     /* "SAVING DATA TO MEMORY CARD" */
        if (g_MsgTimer > 0) {
            g_MsgStyle = 1;
            g_MsgFirst = 19;
            g_MsgLines = 1;
            g_MsgTimer--;
        } else {
            g_FlowPhase++;
            KEEP_SETTINGS(g_SaveBackupA);
            g_Save.auto_save = 1;
            g_MsgTimer = 2;
        }
        break;
    case 5:
        switch (MemCard_SaveRetry(0)) {
        case 0:
            if (g_MsgTimer > 0) {
                g_MsgTimer--;
                g_MsgStyle = 1;
                g_MsgFirst = 20;
                g_MsgLines = 1;
            } else {
                g_FlowPhase = 100;
                g_SaveSnap = g_Save;
            }
            break;
        case 1:                                 /* no free block */
            g_MsgStyle = 2;
            g_MsgFirst = 21;
            g_MsgLines = 2;
            g_FlowPhase = 90;
            break;
        default:
            g_MsgResult = MemCard_ProbeRetry(0);
            switch (g_MsgResult) {
            case 2:
                g_MsgStyle = 2;
                g_MsgFirst = 0;
                g_MsgLines = 1;
                g_FlowPhase = 90;
                break;
            case 1:
                Dialog_OpenYesNo();
                g_FlowPhase = 20;
                break;
            case 0:
                g_MsgStyle = 2;
                g_MsgFirst = 4;
                g_MsgLines = 1;
                g_FlowPhase = 90;
                break;
            }
            break;
        }
        break;
    case 20:                                    /* the card is not formatted: format it? */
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
                g_FlowPhase = 91;
                break;
            }
        }
        break;
    case 22:                                    /* "FORMATTING" */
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
        if (MemCard_FormatRetry(0))
            g_FlowPhase++;
        else
            g_FlowPhase = 1;
        break;
    case 24:
        g_MsgResult = MemCard_ProbeRetry(0);
        if (g_MsgResult == 2) {
            g_MsgStyle = 2;
            g_MsgFirst = 0;
            g_MsgLines = 1;
            g_FlowPhase = 90;
        } else {
            g_MsgStyle = 2;
            g_MsgFirst = 1;
            g_MsgLines = 1;
            g_FlowPhase = 90;
        }
        break;
    case 90:                                    /* "PUSH x BUTTON" in three pieces */
        x = ((0x200 - Font_TextWidth(g_TextPushXButton, 1)) >> 1) - 20;
        w = Font_DrawText(0x80, 0x80, 0x80, x, 184, 5, 0, 1, g_TextPush);
        w += Font_DrawText(0x80, 0x80, 0x80, (s16)(x + w), 184, 5, 0, 1, g_TextX);
        Font_DrawText(0x80, 0x80, 0x80, (s16)(x + w), 184, 5, 0, 1, g_TextButton);
        if ((g_Pad[0].pressed & PAD_CROSS) || (g_Pad[1].pressed & PAD_CROSS)) {
            Sfx_Play(0x201, -1, -1, -1);
            g_MsgFirst = -1;
            g_FlowPhase++;
        }
        break;
    case 91:                                    /* no save possible: AUTO SAVE goes back to OFF */
        g_FlowPhase = 101;
        g_Save.auto_save = 0;
        Options_FadeOut();
        break;
    case 100:
        g_FlowPhase = 101;
        g_MsgFirst = -1;
        Options_FadeOut();
        break;
    case 101:
        if (Options_FadeDone()) {
            g_FlowPhase = 0;
            g_FlowStep = 0;
        }
        break;
    }

    if (g_MsgLines > 0 && g_MsgFirst != -1) {
        for (i = 0; i < g_MsgLines; i++) {
            Font_DrawText(0x80, 0x80, 0x80,
                          (s16)(((0x200 - Font_TextWidth(g_MsgTexts[0][g_MsgFirst + i], 2)) >> 1) - 20),
                          (s16)(g_MsgYOptions[g_MsgLines - 1][0] + i * 16), g_MsgStyle, 0, 2,
                          g_MsgTexts[0][g_MsgFirst + i]);
        }
    }
    Options_DrawBackground(5);
    Options_DrawFrame();
}

/* 80024B18, Likely: a silent load. Whatever goes wrong, the game simply starts without a save; it shows "LOADING" for a second
 * only when there is one. */
void MemCard_BootLoad(void)
{
    int i;

    Sound_UpdateVoiceSlots();
    Frame_Begin();
    switch (g_FlowPhase) {
    case 0:
        Frame_ResetGraphics();
        g_MsgResult = -1;
        g_MsgFirst = -1;
        g_MsgLines = 0;
        g_MsgTimer = 0;
        g_MsgStyle = 22;
        g_FlowPhase++;
        break;
    case 1:
        g_MsgResult = MemCard_ProbeRetry(0);
        switch (g_MsgResult) {
        case 0:
            g_FlowPhase++;
            break;
        case -1:
            g_FlowPhase = 100;
            break;
        case 1:
            g_FlowPhase = 100;
            break;
        case 2:
            g_FlowPhase = 100;
            break;
        }
        break;
    case 2:
        if (MemCard_LoadRetry(0)) {
            g_FlowPhase = 100;
        } else {
            g_MsgTimer = 60;
            g_FlowPhase++;
        }
        break;
    case 3:
        if (g_MsgTimer > 0) {
            g_MsgStyle = 22;
            g_MsgFirst = 10;
            g_MsgLines = 1;
            g_MsgTimer--;
        } else {
            g_FlowPhase++;
        }
        break;
    case 4:
        g_MsgStyle = 22;
        g_MsgFirst = 2;
        g_MsgLines = 1;
        g_FlowPhase = 100;
        g_SoundMode = g_Save.sound_mode;
        g_XaMasterVolume = g_Save.xa_volume;
        g_SfxMasterVolume = g_Save.sfx_volume;
        Xa_ApplyTrackVolume(15);
        if (g_SoundMode == 1)
            SsSetMono();
        else
            SsSetStereo();
        break;
    case 100:
        Frame_ResetGraphics();
        g_FlowStep = 0;
        g_FlowPhase = 0;
        g_UnknownE6B4 = 1;
        Frame_EndCleanup();
        g_GlobalState = 33;
        g_NextOverlayMode = 4;
        g_NextState = 2;
        break;
    }

    if (g_MsgLines > 0 && g_MsgFirst != -1) {
        for (i = 0; i < g_MsgLines; i++) {
            Font_DrawText(0x80, 0x80, 0x80,
                          (s16)((0x200 - Font_TextWidth(g_MsgTexts[0][g_MsgFirst + i], 2)) >> 1),
                          (s16)(g_MsgYBoot[g_MsgLines - 1][0] + i * 16), g_MsgStyle, 0, 2,
                          g_MsgTexts[0][g_MsgFirst + i]);
        }
    }
}

/* 80024EA0, Likely */
void AutoSave_Run(void)
{
    int i;

    Sound_UpdateVoiceSlots();
    Frame_Begin();
    switch (g_FlowPhase) {
    case 0:
        Frame_ResetGraphics();
        g_MsgResult = -1;
        g_MsgFirst = -1;
        g_MsgLines = 0;
        g_MsgTimer = 0;
        g_MsgStyle = 22;
        g_CardError = 0;
        g_FlowPhase++;
        Xa_Stop();
        break;
    case 1:
        if (g_Save.auto_save == 1)
            g_FlowPhase++;
        else
            g_FlowPhase = 100;
        break;
    case 2:
        g_MsgResult = MemCard_ProbeRetry(0);
        switch (g_MsgResult) {
        case -1:
            g_CardError = 1;
            Dialog_OpenYesNo();
            g_FlowPhase = 10;
            break;
        case 2:
            g_CardError = 2;
            Dialog_OpenYesNo();
            g_FlowPhase = 10;
            break;
        case 1:
            Dialog_OpenYesNo();
            g_FlowPhase = 20;
            break;
        case 0:
            g_FlowPhase++;
            g_SaveBackupB = g_Save;
            break;
        }
        break;
    case 3:
        if (MemCard_FileMissing(0) == 0) {
            g_FlowPhase++;
        } else {
            g_MsgTimer = 2;
            g_FlowPhase = 5;
        }
        break;
    case 4:
        MemCard_LoadRetry(0);
        MERGE_PROGRESS(g_SaveBackupB);
        g_MsgTimer = 2;
        g_FlowPhase++;
        break;
    case 5:                                     /* "SAVING DATA TO MEMORY CARD" */
        if (g_MsgTimer > 0) {
            g_MsgStyle = 22;
            g_MsgFirst = 19;
            g_MsgLines = 1;
            g_MsgTimer--;
        } else {
            g_FlowPhase++;
            KEEP_SETTINGS(g_SaveBackupB);
        }
        break;
    case 6:
        switch (MemCard_SaveRetry(0)) {
        case 0:
            g_MsgStyle = 22;
            g_MsgFirst = 20;
            g_MsgLines = 1;
            g_FlowPhase = 100;
            break;
        case 1:
            g_CardError = 3;
            Dialog_OpenYesNo();
            g_FlowPhase = 10;
            break;
        default:
            g_MsgResult = MemCard_ProbeRetry(0);
            switch (g_MsgResult) {
            case 2:
                g_CardError = 2;
                Dialog_OpenYesNo();
                g_FlowPhase = 10;
                break;
            case 1:
                Dialog_OpenYesNo();
                g_FlowPhase = 20;
                break;
            case 0:
                g_CardError = 4;
                Dialog_OpenYesNo();
                g_FlowPhase = 10;
                break;
            }
            break;
        }
        break;
    case 10:                                    /* what went wrong, and "try again?" */
        switch (g_CardError) {
        case 1:
            g_MsgStyle = 23;
            g_MsgFirst = 23;
            g_MsgLines = 2;
            break;
        case 2:
            g_MsgStyle = 23;
            g_MsgFirst = 25;
            g_MsgLines = 2;
            break;
        case 3:
            g_MsgStyle = 23;
            g_MsgFirst = 27;
            g_MsgLines = 3;
            break;
        case 4:
            g_MsgStyle = 23;
            g_MsgFirst = 30;
            g_MsgLines = 2;
            break;
        }
        g_MsgYesNo = Dialog_UpdateYesNo(1);
        if (g_MsgYesNo >= 0) {
            g_MsgTimer = 2;
            g_FlowPhase++;
            Sfx_Play(0x17, -1, -1, -1);
        }
        Dialog_DrawYesNo();
        break;
    case 11:
        if (g_MsgTimer > 0) {
            g_MsgTimer--;
            Dialog_DrawYesNo();
        } else {
            switch (g_MsgYesNo) {
            case 0:
                g_FlowPhase++;
                break;
            case 1:
                g_MsgStyle = 23;
                g_MsgFirst = 4;
                g_MsgLines = 1;
                g_FlowPhase = 100;
                break;
            }
        }
        break;
    case 12:                                    /* "PLEASE PUSH THE x BUTTON WHEN A MEMORY CARD HAS BEEN PLACED" */
        g_MsgStyle = 21;
        g_MsgFirst = 32;
        g_MsgLines = 3;
        if ((g_Pad[0].pressed & PAD_CROSS) || (g_Pad[1].pressed & PAD_CROSS)) {
            g_MsgTimer = 60;
            g_FlowPhase++;
            Sfx_Play(0x17, -1, -1, -1);
        }
        break;
    case 13:
        if (g_MsgTimer > 0)
            g_MsgTimer--;
        else
            g_FlowPhase = 1;
        break;
    case 20:                                    /* the card is not formatted: format it? */
        g_MsgStyle = 23;
        g_MsgFirst = 5;
        g_MsgLines = 2;
        g_MsgYesNo = Dialog_UpdateYesNo(1);
        if (g_MsgYesNo >= 0) {
            g_MsgTimer = 2;
            g_FlowPhase++;
            Sfx_Play(0x17, -1, -1, -1);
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
                g_CardError = 5;
                Dialog_OpenYesNo();
                g_FlowPhase = 30;
                break;
            }
        }
        break;
    case 22:                                    /* "FORMATTING" */
        if (g_MsgTimer > 0) {
            g_MsgStyle = 22;
            g_MsgFirst = 14;
            g_MsgLines = 1;
            g_MsgTimer--;
        } else {
            g_FlowPhase++;
        }
        break;
    case 23:
        if (MemCard_FormatRetry(0))
            g_FlowPhase++;
        else
            g_FlowPhase = 1;
        break;
    case 24:
        g_MsgResult = MemCard_ProbeRetry(0);
        if (g_MsgResult == 2) {
            g_CardError = 2;
            Dialog_OpenYesNo();
            g_FlowPhase = 10;
        } else {
            g_CardError = 1;
            Dialog_OpenYesNo();
            g_FlowPhase = 10;
        }
        break;
    case 30:                                    /* not formatted after all: "try again?" */
        g_MsgStyle = 23;
        g_MsgFirst = 24;
        g_MsgLines = 1;
        g_MsgYesNo = Dialog_UpdateYesNo(1);
        if (g_MsgYesNo >= 0) {
            g_MsgTimer = 2;
            g_FlowPhase++;
            Sfx_Play(0x17, -1, -1, -1);
        }
        Dialog_DrawYesNo();
        break;
    case 31:
        if (g_MsgTimer > 0) {
            g_MsgTimer--;
            Dialog_DrawYesNo();
        } else {
            switch (g_MsgYesNo) {
            case 0:
                g_FlowPhase = 1;
                break;
            case 1:
                g_MsgStyle = 23;
                g_MsgFirst = 4;
                g_MsgLines = 1;
                g_FlowPhase = 100;
                break;
            }
        }
        break;
    case 100:                                   /* on to where the caller wanted to go */
        g_FlowPhase = 0;
        g_UnknownE6B4 = 1;
        Frame_EndCleanup();
        g_GlobalState = g_AutoSaveReturnState;
        g_NextOverlayMode = g_AutoSaveNextMode;
        g_NextState = g_AutoSaveNextState;
        break;
    }

    if (g_MsgLines > 0 && g_MsgFirst != -1) {
        for (i = 0; i < g_MsgLines; i++) {
            Font_DrawText(0x80, 0x80, 0x80,
                          (s16)((0x200 - Font_TextWidth(g_MsgTexts[0][g_MsgFirst + i], 2)) >> 1),
                          (s16)(g_MsgYAutoSave[g_MsgLines - 1][0] + i * 16), g_MsgStyle, 0, 2,
                          g_MsgTexts[0][g_MsgFirst + i]);
        }
    }
}
