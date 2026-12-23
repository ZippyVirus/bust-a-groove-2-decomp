/*
 * init_helpers.c -- sound start-up, font set-up and card format (Main Executable 8002CA9C, 8001F8F0, 800238EC).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/init_helpers.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 */

typedef unsigned char  u8;
typedef int            s32;
typedef unsigned int   u32;

extern void *g_FontGlyphTables[3];      /* 8005F7A8 (font_text.c) */
extern u8    g_FontGlyphData0[];        /* 800520D8  glyph table of font 0 ("SF" header) */
extern u8    g_FontGlyphData1[];        /* 800522BC */
extern u8    g_FontGlyphData2[];        /* 800524A0 */
extern u8    g_FontSheets[];            /* 80052048  TimSprite[2] (font_text.c) */
extern u8    g_LoadBuffer[];            /* 8009D7B0  a load buffer in the Game Flow area */
extern u8    g_CardDeviceName[5];       /* 80052848  "bu00:" without the terminator */

void SsInit(void);                                      /* 800394DC */
void SsSetTickMode(s32 mode);                           /* 8003AD2C */
void SsStart(void);                                     /* 80039C1C */
s32  Archive_LoadEntry(s32 entry, void *dst);           /* 8001F6C0 */
s32  IsDfsMagic(void *data);                            /* 8001F86C */
void TimTable_DecompressUpload(void *sheets, void *data, s32 flags);    /* 800302CC */
s32  MemCard_Ready(void);                               /* 800238C0 */
s32  format(char *device);                              /* 8004B74C */
void MemCard_ClearEvents(void);                         /* 800236C8 */
void _card_load(s32 chan);                              /* 8004B0EC */
s32  MemCard_WaitEvent(void);                           /* 8002362C */

/* ------------------------------------------------------------------------ */
/* 8002CA9C  Sound_Init                                  Confirmed           */
/* libsnd start: tick mode 1 (SS_TICK60: one sequencer tick per vsync).     */
void Sound_Init(void)
{
    SsInit();
    SsSetTickMode(1);
    SsStart();
}

/* ------------------------------------------------------------------------ */
/* 8001F8F0  Font_Init                                   Confirmed           */
/* Points the three font glyph tables at their data, then reads archive
 * entry 0 again and again until it arrives intact (it starts with the DFS
 * magic) and uploads its TIMs into the two font sheets.                     */
void Font_Init(void)
{
    g_FontGlyphTables[0] = g_FontGlyphData0;
    g_FontGlyphTables[1] = g_FontGlyphData1;
    g_FontGlyphTables[2] = g_FontGlyphData2;
    do {
        Archive_LoadEntry(0, g_LoadBuffer);
    } while (IsDfsMagic(g_LoadBuffer) == 0);
    TimTable_DecompressUpload(g_FontSheets, g_LoadBuffer, 0);
}

/* ------------------------------------------------------------------------ */
/* 800238EC  MemCard_Format                              Confirmed           */
/* Formats the card in slot `port` (0 or 1, as a libcard channel port << 4)
 * and reloads its directory. 0 on success, -1 on any failure.              */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 7 of 41 words, 24 bytes longer. */
s32 MemCard_Format(s32 port)
{
    char device[6];

    if (MemCard_Ready() != 0)
        return -1;
    device[0] = g_CardDeviceName[0];
    device[1] = g_CardDeviceName[1];
    device[2] = g_CardDeviceName[2];
    device[3] = g_CardDeviceName[3];
    device[4] = g_CardDeviceName[4];
    device[5] = 0;
    if (format(device) != 1)
        return -1;
    MemCard_ClearEvents();
    _card_load(port << 4);
    if (MemCard_WaitEvent() != 0)
        return -1;
    return 0;
}
