/*
 * memcard_menu.c -- the two memory card state machines of the Main Executable, run once a frame through state /
 * step tables: AutoSave_Enable 8002414C (Options step 3, AUTO SAVE switched ON) and AutoSave_Run 80024EA0 (global
 * state 32, the game's autosave: Options exit, campaign clear, name entry). Names Likely.
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/memcard_menu.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Both share a message box (first message id, line count, y, timer; texts *80052B44) and a yes/no box (80026B28),
 * probe the card (80023D90: 0 ok, 1 unformatted, 2 no card, -1 error), load (80023E90), save (80023E3C: 0 ok, 1 no
 * free block, -1 error) and format (80023DE8). A merge keeps the card's progress: the card is loaded into g_Save and
 * the RAM copy's unlock flags, cleared flags and route clears are OR-ed back in from a backup; the sound settings, the
 * vibration byte and the name / score table come from RAM.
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
int  MemCard_ProbeRetry(int port);                      /* 80023D90 Confirmed */
int  MemCard_FileMissing(int port);                     /* 80023978 (annotated MemCard_FileExists): non-zero = create */
int  MemCard_LoadRetry(int port);                       /* 80023E90 Confirmed (memcard_save.c) */
int  MemCard_SaveRetry(int port);                       /* 80023E3C Likely: MemCard_Save up to six times */
int  MemCard_FormatRetry(int port);                     /* 80023DE8 Speculative: 0 when formatted */
void Dialog_OpenYesNo(void);                            /* 80026AC8 Confirmed (yesno_box.c) */
int  Dialog_UpdateYesNo(int mode);                      /* 80026B28 Confirmed (yesno_box.c): -1 open, 0 YES, 1 NO */
void Dialog_DrawYesNo(void);                            /* 80026D94 Confirmed (yesno_box.c) */
int  Sfx_Play(int id, int volL, int volR, int pitch);   /* 8002D230 Confirmed (sfx_lookup.c) */
int  Font_TextWidth(const char *text, int font);        /* 8001FD40 Confirmed (font_text.c) */
int  Font_DrawText(int r, int g, int b, int x, int y, int a5, int a6, int font, const char *text);  /* 8001F970 */
void Options_FadeOut(void);                             /* 8009636C Options overlay, Speculative */
int  Options_FadeDone(void);                            /* 8009638C Options overlay, Speculative */
void Options_DrawBackground(int n);                     /* 80095C6C Options overlay, Speculative */
void Options_DrawFrame(void);                           /* 800963D0 Options overlay, Speculative */

extern int g_FlowPhase;                 /* 8005E7B8 */
extern int g_FlowStep;                  /* 8005E7BC */
extern int g_GlobalState;               /* 8005E7B4 */
extern int g_UnknownE6B4;               /* 8005E6B4 */
extern u8  g_SoundMode;                 /* 8005E6B8 */
extern u8  g_XaMasterVolume;            /* 8008A332 */
extern s16 g_SfxMasterVolume;           /* 8006EFA8 */
extern u16 g_PadPressed0;               /* 8005FD62 g_Pad[0].pressed */
extern u16 g_PadPressed1;               /* 8005FD6A g_Pad[1].pressed */
extern s16 g_MsgResult;                 /* 80060A32: the last probe result */
extern s16 g_MsgFirst;                  /* 80060A34: first message id, -1 none */
extern s16 g_MsgLines;                  /* 80060A36 */
extern u16 g_MsgStyle;                      /* 80060A38 */
extern s16 g_MsgTimer;                  /* 80060A3A */
extern s8  g_MsgYesNo;                  /* 80060A3D */
extern s8  g_CardError;                 /* 80060A14: AutoSave_Run's error kind 1..5 */
extern u8  g_AutoSaveFlag984;           /* 80060984 */
extern int g_AutoSaveReturnState;       /* 80060A40 */
extern int g_AutoSaveNextState;         /* 80060A44 */
extern u8  g_AutoSaveNextMode;          /* 80060A48 */
extern int g_NextState;                 /* 80060CC0 */
extern u8  g_NextOverlayMode;           /* 80060CC4 */
extern const char **g_MsgTexts;         /* 80052B44 */
extern u16 g_MsgYOptions[];             /* 80052A5C: first line's y per line count (4-byte rows) */
extern u16 g_MsgYAutoSave[];            /* 80052A74 */
extern const char g_TextPush[];         /* 800103BC "PUSH " */
extern const char g_TextPushXButton[];  /* 800103AC "PUSH x BUTTON" */
extern const char g_TextX[];            /* 800103C4 the x glyph */
extern const char g_TextButton[];       /* 800103C8 "BUTTON" */

/* The save block and its three copies (save_block.py instances) */
extern u8 g_Save[];                     /* 8004F650 */
extern u8 g_SaveBackupA[];              /* 80060900: AutoSave_Enable's RAM copy */
extern u8 g_SaveBackupB[];              /* 80060990: AutoSave_Run's RAM copy */
extern u8 g_SaveSnap[];                 /* 80191B60: Options' snapshot at entry */
#define SAVE_BYTES   0x84
#define SAVE_CLEARED 18
#define SAVE_ROUTES  0x31
#define SAVE_KEEP    0x35
#define SAVE_NAMES   0x38
#define SAVE_AUTO    0x80
#define MERGE_LOAD(port) MemCard_LoadRetry(port)

static void Save_Copy(u8 *dst, const u8 *src)
{
    int k;
    for (k = 0; k < SAVE_BYTES; k += 4)
        *(u32 *)(dst + k) = *(const u32 *)(src + k);
}

/* The merge after the load (phases AutoSave_Enable 3 / AutoSave_Run 4): progress flags OR-ed back in from RAM */
static void Save_MergeFlags(const u8 *ram)
{
    u32 i;
    for (i = 0; i < 8; i++)
        g_Save[0x17 + i] |= ram[0x17 + i];
    for (i = 0; i < SAVE_CLEARED; i++)
        g_Save[0x1F + i] |= ram[0x1F + i];
    for (i = 0; i < 4; i++)
        g_Save[SAVE_ROUTES + i] |= ram[SAVE_ROUTES + i];
}

/* Before the save (AutoSave_Enable 4 / AutoSave_Run 5): live sound settings, vibration and names from RAM */
static void Save_RestoreSettings(const u8 *ram)
{
    int k;
    g_Save[0x10] = g_SoundMode;
    *(u16 *)(g_Save + 0x12) = g_XaMasterVolume;
    *(u16 *)(g_Save + 0x14) = g_SfxMasterVolume;
    g_Save[0x16] = ram[0x16];
    for (k = 0; k < 72; k += 4)
        *(u32 *)(g_Save + SAVE_NAMES + k) = *(const u32 *)(ram + SAVE_NAMES + k);
}

static void Msg_Set(int y, int first, int lines)
{
    g_MsgStyle = y;
    g_MsgFirst = first;
    g_MsgLines = lines;
}

/* the message box: g_MsgLines lines from g_MsgFirst, centred, the first line's y from the per-count table */
static void Msg_Draw(const u16 *ytable, int options)
{
    int i;
    if (g_MsgLines <= 0 || g_MsgFirst == -1)
        return;
    for (i = 0; i < g_MsgLines; i++) {
        const char *text = g_MsgTexts[g_MsgFirst + i];
        int w = Font_TextWidth(text, 2);
        s16 y = (s16)(ytable[(g_MsgLines - 1) * 2] + i * 16);
        s16 x;
        if (options)
            x = (s16)(((0x200 - w) >> 1) - 0x14);
        else
            x = (s16)((int)((u32)(0x200 - w) << 15) >> 16);
        Font_DrawText(0x80, 0x80, 0x80, x, y, g_MsgStyle, 0, 2, g_MsgTexts[g_MsgFirst + i]);
    }
}

/* 8002414C AutoSave_Enable (Options step 3), Likely */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 38 of 627 words, 604 bytes shorter;
 * open: no exact form found yet. */
void AutoSave_Enable(void)
{
    int r;
    Sound_UpdateVoiceSlots();
    switch ((u32)g_FlowPhase < 0x66 ? g_FlowPhase : -1) {
    case 0:
        g_MsgFirst = -1;
        g_MsgResult = -1;
        g_MsgTimer = 0;
        g_MsgStyle = 1;
        g_MsgLines = 0;
        g_AutoSaveFlag984 = 0;
        g_FlowPhase++;
        break;
    case 1:                                             /* probe; keep RAM's block */
        r = MemCard_ProbeRetry(0);
        g_MsgResult = r;
        switch ((s16)r) {
        case 0:
            g_FlowPhase++;
            Save_Copy(g_SaveBackupA, g_Save);
            break;
        case 1:
            Dialog_OpenYesNo();
            g_FlowPhase = 20;
            break;
        case 2:
            g_MsgStyle = 2;
            g_MsgFirst = 0;
            g_MsgLines = 1;
            g_FlowPhase = 90;
            break;
        case -1:
            g_MsgStyle = 2;
            g_MsgFirst = 1;
            g_MsgLines = 1;
            g_FlowPhase = 90;
            break;
        }
        break;
    case 2:                                             /* the file exists: anything to save? */
        if (MemCard_FileMissing(0)) {
            g_MsgTimer = 0x10;
            g_FlowPhase = 4;
            break;
        }
        if (g_SoundMode != g_SaveSnap[0x10] || g_XaMasterVolume != *(u16 *)(g_SaveSnap + 0x12)
            || g_SfxMasterVolume != *(u16 *)(g_SaveSnap + 0x14) || g_Save[0x16] != g_SaveSnap[0x16]
            || g_Save[SAVE_AUTO] != g_SaveSnap[SAVE_AUTO])
            g_FlowPhase++;
        else
            g_FlowPhase = 100;
        break;
    case 3:                                             /* load and merge */
        MERGE_LOAD(0);
        Save_MergeFlags(g_SaveBackupA);
        g_MsgTimer = 0x10;
        g_FlowPhase++;
        break;
    case 4:                                             /* "SAVING", then the settings */
        if (g_MsgTimer > 0) {
            g_MsgStyle = 1;
            g_MsgFirst = 0x13;
            g_MsgLines = 1;
            g_MsgTimer = g_MsgTimer - 1;
            break;
        }
        g_FlowPhase++;
        Save_RestoreSettings(g_SaveBackupA);
        g_Save[SAVE_AUTO] = 1;
        g_MsgTimer = 2;
        break;
    case 5:                                             /* save */
        r = MemCard_SaveRetry(0);
        if (r == 0) {
            if (g_MsgTimer > 0) {
                g_MsgTimer = g_MsgTimer - 1;
                g_MsgStyle = 1;
                g_MsgFirst = 0x14;
                g_MsgLines = 1;
            } else {
                g_FlowPhase = 100;
                Save_Copy(g_SaveSnap, g_Save);
            }
        } else if (r == 1) {
            g_MsgStyle = 2;
            g_MsgFirst = 0x15;
            g_MsgLines = 2;
            g_FlowPhase = 90;
        } else {
            r = MemCard_ProbeRetry(0);
            g_MsgResult = r;
            switch ((s16)r) {
            case 1:
                Dialog_OpenYesNo();
                g_FlowPhase = 20;
                break;
            case 0:
                Msg_Set(2, 4, 1);
                g_FlowPhase = 90;
                break;
            case 2:
                g_MsgStyle = 2;
                g_MsgLines = 1;
                g_MsgFirst = 0;
                g_FlowPhase = 90;
                break;
            }
        }
        break;
    case 20:                                            /* format? */
        g_MsgStyle = 2;
        g_MsgFirst = 5;
        g_MsgLines = 2;
        r = Dialog_UpdateYesNo(0);
        g_MsgYesNo = r;
        if ((s8)r >= 0) {
            g_MsgTimer = 2;
            g_FlowPhase++;
            Sfx_Play(0x201, -1, -1, -1);
        }
        Dialog_DrawYesNo();
        break;
    case 21:
        if (g_MsgTimer > 0) {
            g_MsgTimer = g_MsgTimer - 1;
            Dialog_DrawYesNo();
        } else if (g_MsgYesNo == 0) {
            g_MsgTimer = 2;
            if (MemCard_ProbeRetry(0) == 1)
                g_FlowPhase++;
            else
                g_FlowPhase = 1;
        } else if (g_MsgYesNo == 1) {
            g_FlowPhase = 91;
        }
        break;
    case 22:                                            /* "FORMATTING" */
        if (g_MsgTimer <= 0) {
            g_FlowPhase++;
            break;
        }
        g_MsgStyle = 1;
        g_MsgFirst = 0xE;
        g_MsgLines = 1;
        g_MsgTimer = g_MsgTimer - 1;
        break;
    case 23:
        if (MemCard_FormatRetry(0) == 0)
            g_FlowPhase = 1;
        else
            g_FlowPhase++;
        break;
    case 24:
        r = MemCard_ProbeRetry(0);
        g_MsgResult = r;
        if ((s16)r == 2) {
            g_MsgStyle = 2;
            g_MsgFirst = 0;
            g_MsgLines = 1;
        } else {
            g_MsgStyle = 2;
            g_MsgFirst = 1;
            g_MsgLines = 1;
        }
        g_FlowPhase = 90;
        break;
    case 90: {                                          /* message + PUSH x BUTTON */
        s16 x = (s16)(((0x200 - Font_TextWidth(g_TextPushXButton, 1)) >> 1) - 0x14);
        s16 w = Font_DrawText(0x80, 0x80, 0x80, x, 0xB8, 5, 0, 1, g_TextPush);
        w = w + Font_DrawText(0x80, 0x80, 0x80, (s16)(x + w), 0xB8, 5, 0, 1, g_TextX);
        Font_DrawText(0x80, 0x80, 0x80, (s16)(x + w), 0xB8, 5, 0, 1, g_TextButton);
        if ((g_PadPressed0 & 0x40) || (g_PadPressed1 & 0x40)) {   /* CROSS */
            Sfx_Play(0x201, -1, -1, -1);
            g_MsgFirst = -1;
            g_FlowPhase++;
        }
        break;
    }
    case 91:                                            /* declined: AUTO SAVE stays off */
        g_FlowPhase = 101;
        g_Save[SAVE_AUTO] = 0;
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
    Msg_Draw(g_MsgYOptions, 1);
    Options_DrawBackground(5);
    Options_DrawFrame();
}

/* error kind -> card error box (AutoSave_Run phase 10) */
static void AutoSave_Fail(int kind)
{
    g_CardError = kind;
    Dialog_OpenYesNo();
    g_FlowPhase = 10;
}

/* 80024EA0 AutoSave_Run (global state 32), Likely */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 6 of 617 words, 624 bytes shorter;
 * open: no exact form found yet. */
void AutoSave_Run(void)
{
    int r;
    Sound_UpdateVoiceSlots();
    Frame_Begin();
    switch ((u32)g_FlowPhase < 0x65 ? g_FlowPhase : -1) {
    case 0:
        Frame_ResetGraphics();
        g_MsgFirst = -1;
        g_MsgResult = -1;
        g_MsgTimer = 0;
        g_MsgStyle = 0x16;
        g_MsgLines = 0;
        g_CardError = 0;
        g_FlowPhase++;
        Xa_Stop();
        break;
    case 1:                                             /* AUTO SAVE off: nothing to do */
        if (g_Save[SAVE_AUTO] == 1)
            g_FlowPhase++;
        else
            g_FlowPhase = 100;
        break;
    case 2:
        r = MemCard_ProbeRetry(0);
        g_MsgResult = r;
        switch ((s16)r) {
        case 0:
            g_FlowPhase++;
            Save_Copy(g_SaveBackupB, g_Save);
            break;
        case 1:
            Dialog_OpenYesNo();
            g_FlowPhase = 20;
            break;
        case 2:
            AutoSave_Fail(2);
            break;
        case -1:
            AutoSave_Fail(1);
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
        MERGE_LOAD(0);
        Save_MergeFlags(g_SaveBackupB);
        g_MsgTimer = 2;
        g_FlowPhase++;
        break;
    case 5:
        if (g_MsgTimer > 0) {
            g_MsgStyle = 0x16;
            g_MsgFirst = 0x13;
            g_MsgLines = 1;
            g_MsgTimer = g_MsgTimer - 1;
            break;
        }
        g_FlowPhase++;
        Save_RestoreSettings(g_SaveBackupB);
        break;
    case 6:
        r = MemCard_SaveRetry(0);
        if (r == 0) {
            g_MsgStyle = 0x16;
            g_MsgFirst = 0x14;
            g_MsgLines = 1;
            g_FlowPhase = 100;
        } else if (r == 1) {
            AutoSave_Fail(3);
        } else {
            r = MemCard_ProbeRetry(0);
            g_MsgResult = r;
            switch ((s16)r) {
            case 1:
                Dialog_OpenYesNo();
                g_FlowPhase = 20;
                break;
            case 0:
                AutoSave_Fail(4);
                break;
            case 2:
                AutoSave_Fail(2);
                break;
            }
        }
        break;
    case 10:                                            /* the error and "continue?" */
        switch (g_CardError) {
        case 1:
            g_MsgStyle = 0x17;
            g_MsgFirst = 0x17;
            g_MsgLines = 2;
            break;
        case 2:
            g_MsgStyle = 0x17;
            g_MsgFirst = 0x19;
            g_MsgLines = 2;
            break;
        case 3:
            g_MsgStyle = 0x17;
            g_MsgFirst = 0x1B;
            g_MsgLines = 3;
            break;
        case 4:
            g_MsgStyle = 0x17;
            g_MsgFirst = 0x1E;
            g_MsgLines = 2;
            break;
        }
        r = Dialog_UpdateYesNo(1);
        g_MsgYesNo = r;
        if ((s8)r >= 0) {
            g_MsgTimer = 2;
            g_FlowPhase++;
            Sfx_Play(0x17, -1, -1, -1);
        }
        Dialog_DrawYesNo();
        break;
    case 11:
        if (g_MsgTimer > 0) {
            g_MsgTimer = g_MsgTimer - 1;
            Dialog_DrawYesNo();
        } else if (g_MsgYesNo == 0) {
            g_FlowPhase++;
        } else if (g_MsgYesNo == 1) {
            Msg_Set(0x17, 4, 1);
            g_FlowPhase = 100;
        }
        break;
    case 12:                                            /* PLEASE PUSH x WHEN A MEMORY CARD HAS BEEN PLACED */
        g_MsgStyle = 0x15;
        g_MsgFirst = 0x20;
        g_MsgLines = 3;
        if ((g_PadPressed0 & 0x40) || (g_PadPressed1 & 0x40)) {
            g_MsgTimer = 0x3C;
            g_FlowPhase++;
            Sfx_Play(0x17, -1, -1, -1);
        }
        break;
    case 13:
        if (g_MsgTimer <= 0)
            g_FlowPhase = 1;
        else
            g_MsgTimer = g_MsgTimer - 1;
        break;
    case 20:                                            /* format? */
        g_MsgStyle = 0x17;
        g_MsgFirst = 5;
        g_MsgLines = 2;
        r = Dialog_UpdateYesNo(1);
        g_MsgYesNo = r;
        if ((s8)r >= 0) {
            g_MsgTimer = 2;
            g_FlowPhase++;
            Sfx_Play(0x17, -1, -1, -1);
        }
        Dialog_DrawYesNo();
        break;
    case 21:
        if (g_MsgTimer > 0) {
            g_MsgTimer = g_MsgTimer - 1;
            Dialog_DrawYesNo();
        } else if (g_MsgYesNo == 0) {
            g_MsgTimer = 2;
            if (MemCard_ProbeRetry(0) == 1)
                g_FlowPhase++;
            else
                g_FlowPhase = 1;
        } else if (g_MsgYesNo == 1) {
            g_CardError = 5;
            Dialog_OpenYesNo();
            g_FlowPhase = 30;
        }
        break;
    case 22:
        if (g_MsgTimer <= 0) {
            g_FlowPhase++;
            break;
        }
        g_MsgStyle = 0x16;
        g_MsgFirst = 0xE;
        g_MsgLines = 1;
        g_MsgTimer = g_MsgTimer - 1;
        break;
    case 23:
        if (MemCard_FormatRetry(0) == 0)
            g_FlowPhase = 1;
        else
            g_FlowPhase++;
        break;
    case 24:
        r = MemCard_ProbeRetry(0);
        g_MsgResult = r;
        AutoSave_Fail((s16)r == 2 ? 2 : 1);
        break;
    case 30:                                            /* continue without saving? */
        g_MsgStyle = 0x17;
        g_MsgFirst = 0x18;
        g_MsgLines = 1;
        r = Dialog_UpdateYesNo(1);
        g_MsgYesNo = r;
        if ((s8)r >= 0) {
            g_MsgTimer = 2;
            g_FlowPhase++;
            Sfx_Play(0x17, -1, -1, -1);
        }
        Dialog_DrawYesNo();
        break;
    case 31:
        if (g_MsgTimer > 0) {
            g_MsgTimer = g_MsgTimer - 1;
            Dialog_DrawYesNo();
        } else if (g_MsgYesNo == 0) {
            g_FlowPhase = 1;
        } else if (g_MsgYesNo == 1) {
            Msg_Set(0x17, 4, 1);
            g_FlowPhase = 100;
        }
        break;
    case 100:                                           /* leave: the caller's next state */
        g_FlowPhase = 0;
        g_UnknownE6B4 = 1;
        Frame_EndCleanup();
        g_GlobalState = g_AutoSaveReturnState;
        g_NextOverlayMode = g_AutoSaveNextMode;
        g_NextState = g_AutoSaveNextState;
        break;
    }
    Msg_Draw(g_MsgYAutoSave, 0);
}
