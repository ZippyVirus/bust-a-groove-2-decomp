/*
 * overlay_loader.c -- mode overlay loading and the scene arena (Main Executable). Mode_LoadOverlay 8002A6C0 is
 * proven; Overlay_Install is only declared (it ends in the BIOS cache flush).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/overlay_loader.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

/* --- globals -------------------------------------------------------------------------------------------------- */
extern const u16 g_ModeEntry[6];          /* 80052CBC  BUST2.BIN entry per mode: {4,6,5,3,2,0}; mode 0 = Game Flow */
extern u8 *g_OverlayBase;                 /* 80010E50  0x8008F6C0, shared by every top-level overlay              */
/* 80010E54/58/5C g_CharOverlayP1 / P2 / g_StageOverlay = 801CC510 / 801D3B64 / 801DB1B8.
 * 8008A304 stage arena base 0x8009F3C0 (set by OnePlayer_Load / VS / Practice load in match_load.c, and by the exe
 * attract-demo setup at 8001E2C0); 8008A310 0x800DDF98: archive staging, then the P1 package; 8008A314 0x80155234:
 * the P2 package, its window ends 0x7729C later; 8008A2CC g_ArenaEnd (bump cursor). */
extern u8 *g_StageObject;                 /* 8008A2C8  stage object, built at the arena base                      */
extern u8 *g_StageWorkBase;               /* 8008A300  cursor handed to the stage overlay's INIT                  */
typedef u8 *(*StageInit)(u8 *cursor);
extern StageInit g_StageInitTable[];      /* 80055F98  by stage kind (first byte of the stage object)             */

extern int  Archive_LoadEntry(int entry, void *dest);       /* 8001F6C0: CdRead of ceil(size/2048) whole sectors */
extern int  IsDbiMagic(const void *p);                      /* 8001F884: *p == "DBI_" */
extern int  IsBpeMagic(const void *p);                      /* 8001F89C: *p == "BPE_" */
extern void *Memcpy_Fast(void *d, const void *s, u32 n);    /* 8001F038 */
extern void Bpe_Decompress(const void *src, void *dst, void *work);   /* 80035DC4 */
extern int  DrawSync(int mode);                             /* 80047F88 */
extern void EnterCriticalSection(void);                     /* 8004B6DC */
extern void FlushCache(void);                               /* 8004B60C (BIOS A(44h)) */
extern void ExitCriticalSection(void);                      /* 8004B6EC */
void Overlay_Install(const u32 *dbi, u8 *dest);             /* 8001F7E0 */

/* 8001F7E0  Overlay_Install(dbi, dest): DBI_ = {"DBI_", body size, BSS count}. Copies the body and byte-zeroes
 * BSS count bytes after it. Used for the top-level overlays (Mode_LoadOverlay) and for the character and stage
 * overlays (800323B0, 8003255C, 80032734 with g_CharOverlayP1/P2 / g_StageOverlay). It never checks a size: the
 * header alone decides how far it writes. Game Flow's header: body 0xF73B, BSS 0x12D70E, so the zeroed extent
 * runs from 0x8009EDFB to 0x801CC509, one word short of the P1 character overlay window.
 * Readable only, so no body is given: it ends in the BIOS cache flush. */
/* 8002A6C0  Mode_LoadOverlay(mode) (ModeOverlay_Load): stages the mode's DBI_ entry ON ITS OWN STACK FRAME, then
 * installs it at 0x8008F6C0. Modes 0..4 are stored plain (retried until the DBI_ magic reads back); mode 5 and up are
 * BPE-packed: read to frame +0xA820, retried until BPE_, decompressed into frame +0 with the work pointer at frame
 * +0x15040 (retail: 8 bytes below the saved registers). `mode` is unsigned at the < 5 test; nothing bounds the table
 * index. At the call the stack pointer is near 0x801FFFxx, so the frame spans about 0x801E6F00..0x801FFFxx:
 * harmless, because the previous mode's data there is dead and the next mode has not loaded anything yet.
 *
 * The frame layout is the routine's observable behaviour (the staging buffers' absolute addresses): outgoing
 * argument words at sp+0, the buffer at sp+0x10, ra/s0..s2 in the top 16 bytes. The C keeps the frame size and the
 * buffer offset (the proof logs each buffer's distance below the caller's stack pointer). */
#define MODE_FRAME 0x15068
/* NONMATCHING (CC1PSX 2.95.2 -O2): 6 of 54 words, same size;
 * order of the address loads. */
void Mode_LoadOverlay(u32 mode)
{
    /* sp+0x10 up to the 8-byte slot GCC -O2 keeps for the packed pointer, then ra/s0..s2: the frame is MODE_FRAME */
    u8 frame[MODE_FRAME - 0x28];
    const u16 *row = &g_ModeEntry[mode];      /* re-read after every load */

    if (mode < 5) {
        do
            Archive_LoadEntry(*row, frame);
        while (!IsDbiMagic(frame));
    } else {
        u8 *packed = frame + (0xA830 - 0x10); /* sp+0xA830 */
        do
            Archive_LoadEntry(*row, packed);
        while (!IsBpeMagic(packed));
        Bpe_Decompress(packed, frame, frame + (0x15050 - 0x10));   /* work at sp+0x15050 */
    }
    Overlay_Install((const u32 *)frame, g_OverlayBase);
}

/* 8002A798  ModeChange_Run: one step of the main loop's state machine, the change to another game mode. The music stops,
 * the mode's overlay replaces the old one, the sounds stop, and the state that was asked for begins. */
extern u8  g_NextOverlayMode;               /* 80060CC4 */
extern int g_NextState;                     /* 80060CC0 */
extern int g_GlobalState;                   /* 8005E7B4 */
extern void Xa_Stop(void);                  /* 800356F8 */
extern void Sfx_StopAll(void);              /* 8002CF88 */
void ModeChange_Run(void)
{
    Xa_Stop();
    Mode_LoadOverlay(g_NextOverlayMode);
    Sfx_StopAll();
    g_GlobalState = g_NextState;
}
