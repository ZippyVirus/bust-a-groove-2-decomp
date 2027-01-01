/*
 * memcard_card.c -- memory card start-up, probing and the file name (Main Executable 8002362C, 800236C8, 80023814,
 * 800238C0, 80023978, 80023EE4).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/memcard_card.py, randomized states). That is behaviour only; the
 * byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * A card operation runs in the background. The BIOS reports its end by "firing" one of four events: done, error, time-out
 * (no card answered) and new card (a card was inserted since the last access). There are two sets of four: the software set
 * 800608E0..800608EC for _card_info, _card_load and format, and the hardware set 800608F0..800608FC (system_helpers.c) for
 * _card_clear. Testing a fired event also resets it, so the game clears all four before it starts a new operation.
 *
 * Ports: the game counts 0 and 1, the BIOS wants the channel, port << 4 (0x00, 0x10). In the file name "bu00:BASLUS-01159..."
 * the third character is the slot.
 */

typedef int            s32;
typedef unsigned int   u32;

extern s32 g_CardSwDone;                /* 800608E0 */
extern s32 g_CardSwError;               /* 800608E4 */
extern s32 g_CardSwTimeout;             /* 800608E8 */
extern s32 g_CardSwNew;                 /* 800608EC */
extern s32 g_CardEventDone;             /* 800608F0 */
extern s32 g_CardEventError;            /* 800608F4 */
extern s32 g_CardEventTimeout;          /* 800608F8 */
extern s32 g_CardEventNew;              /* 800608FC */
extern char g_SaveName[];               /* 80052848 "bu00:BASLUS-01159..." */

s32  OpenEvent(u32 desc, s32 spec, s32 mode, void *handler);    /* 8004B66C */
s32  TestEvent(s32 event);              /* 8004B68C */
s32  EnableEvent(s32 event);            /* 8004B69C */
s32  open(const char *name, s32 mode);  /* 8004B6FC */
s32  close(s32 fd);                     /* 8004B73C */
void _bu_init(void);                    /* 8004B0CC */
s32  _card_info(s32 chan);              /* 8004B0DC */
s32  _card_load(s32 chan);              /* 8004B0EC */
s32  _card_clear(s32 chan);             /* 8004B0FC */
void InitCARD(s32 pad_enable);          /* 8004B15C */
void StartCARD(void);                   /* 8004B1EC */
s32  MemCard_WaitHwEvent(void);         /* 80023720 */
void MemCard_ClearHwEvents(void);       /* 800237BC */

#define SwCARD    0xF4000001            /* PsyQ event classes */
#define HwCARD    0xF0000011
#define EvSpIOE   0x0004                /* PsyQ event kinds: operation done, error, time-out, new card */
#define EvSpERROR 0x8000
#define EvSpTIMOUT 0x0100
#define EvSpNEW   0x2000
#define EvMdNOINTR 0x2000               /* no handler: the program polls */

/* ------------------------------------------------------------------------ */
/* 8002362C  MemCard_WaitEvent                           Confirmed           */
/* Polls the software events until one has fired; returns its index.         */
s32 MemCard_WaitEvent(void)
{
    for (;;) {
        if (TestEvent(g_CardSwDone) == 1)
            return 0;
        if (TestEvent(g_CardSwError) == 1)
            return 1;
        if (TestEvent(g_CardSwTimeout) == 1)
            return 2;
        if (TestEvent(g_CardSwNew) == 1)
            return 3;
    }
}

/* ------------------------------------------------------------------------ */
/* 800236C8  MemCard_ClearEvents                         Confirmed           */
void MemCard_ClearEvents(void)
{
    TestEvent(g_CardSwDone);
    TestEvent(g_CardSwError);
    TestEvent(g_CardSwTimeout);
    TestEvent(g_CardSwNew);
}

/* ------------------------------------------------------------------------ */
/* 80023814  MemCard_Probe                               Confirmed           */
/* 0 a formatted card, 1 an unformatted one, 2 no card, -1 an error. A card that was just inserted is acknowledged with
 * _card_clear first; reading its directory (_card_load) then tells whether it is formatted. */
s32 MemCard_Probe(s32 port)
{
    s32 r;

    MemCard_ClearEvents();
    port <<= 4;
    _card_info(port);
    r = MemCard_WaitEvent();
    if (r == 1)
        return -1;
    if (r == 2)
        return 2;
    if (r == 3) {
        MemCard_ClearHwEvents();
        _card_clear(port);
        MemCard_WaitHwEvent();
    }
    MemCard_ClearEvents();
    _card_load(port);
    r = MemCard_WaitEvent();
    if (r == 1 || r == 2)
        return -1;
    return r == 3;
}

/* ------------------------------------------------------------------------ */
/* 800238C0  MemCard_Ready                               Confirmed           */
/* Writes the slot digit into the file name; -1 for a port that does not exist. It does not talk to the card. */
s32 MemCard_Ready(s32 port)
{
    switch (port) {
    case 0:
        g_SaveName[2] = '0';
        return 0;
    case 1:
        g_SaveName[2] = '1';
        return 0;
    }
    return -1;
}

/* ------------------------------------------------------------------------ */
/* 80023978  MemCard_FileExists                          Confirmed           */
/* 0 when the save file can be opened, -1 when it cannot.                    */
s32 MemCard_FileExists(s32 port)
{
    s32 fd;

    if (MemCard_Ready(port) != 0)
        return -1;
    fd = open(g_SaveName, 1);
    if (fd == -1)
        return -1;
    close(fd);
    return 0;
}

/* ------------------------------------------------------------------------ */
/* 80023EE4  MemCard_Init                                Confirmed           */
/* Opens and enables the eight events, then starts the card driver (the 0 keeps it from taking over the pads). */
void MemCard_Init(void)
{
    g_CardSwDone = OpenEvent(SwCARD, EvSpIOE, EvMdNOINTR, 0);
    g_CardSwError = OpenEvent(SwCARD, EvSpERROR, EvMdNOINTR, 0);
    g_CardSwTimeout = OpenEvent(SwCARD, EvSpTIMOUT, EvMdNOINTR, 0);
    g_CardSwNew = OpenEvent(SwCARD, EvSpNEW, EvMdNOINTR, 0);
    g_CardEventDone = OpenEvent(HwCARD, EvSpIOE, EvMdNOINTR, 0);
    g_CardEventError = OpenEvent(HwCARD, EvSpERROR, EvMdNOINTR, 0);
    g_CardEventTimeout = OpenEvent(HwCARD, EvSpTIMOUT, EvMdNOINTR, 0);
    g_CardEventNew = OpenEvent(HwCARD, EvSpNEW, EvMdNOINTR, 0);
    EnableEvent(g_CardSwDone);
    EnableEvent(g_CardSwError);
    EnableEvent(g_CardSwTimeout);
    EnableEvent(g_CardSwNew);
    EnableEvent(g_CardEventDone);
    EnableEvent(g_CardEventError);
    EnableEvent(g_CardEventTimeout);
    EnableEvent(g_CardEventNew);
    InitCARD(0);
    StartCARD();
    _bu_init();
}

/* ------------------------------------------------------------------------ */
/* 800240AC  MemCard_CountBlocks                         Likely              */
/* How many blocks the files take whose names match `pattern`. A card has 15
 * blocks of 8192 bytes, and a file always takes whole ones: 8193 bytes are 2
 * blocks. `files` receives the directory entries. Nothing on the disc calls
 * it.                                                                       */
typedef struct DirEntry {               /* PsyQ's struct DIRENTRY, 0x28 bytes */
    char name[20];
    s32 attr;
    s32 size;                           /* +0x18 */
    struct DirEntry *next;
    s32 head;
    char system[4];
} DirEntry;

DirEntry *firstfile(const char *pattern, DirEntry *entry);      /* 8004B8FC */
DirEntry *nextfile(DirEntry *entry);                            /* 8004B75C */

s32 MemCard_CountBlocks(const char *pattern, DirEntry *files)
{
    DirEntry *first = files;
    s32 count = 0, blocks, i;

    if (firstfile(pattern, files) == files) {
        do {
            count++;
            files++;
        } while (nextfile(files) == files);
    }
    blocks = 0;
    files = first;
    for (i = 0; i < count; i++) {
        blocks += (files->size + 0x1FFF) / 0x2000;
        files++;
    }
    return blocks;
}
