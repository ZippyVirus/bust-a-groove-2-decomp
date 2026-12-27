/*
 * archive_load.c -- the two synchronous BUST2.BIN loaders (Main Executable): Archive_OpenToc 8001F454 and
 * Archive_StartRead 8001F5E8. Archive_LoadEntry is in archive_core.c.
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/archive_load.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 */

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;
typedef short          s16;

typedef struct { u8 minute, second, sector, track; } CdlLOC;   /* BCD, PsyQ libcd */
typedef struct { CdlLOC pos; u32 size; char name[16]; } CdlFILE;  /* PsyQ, 24 bytes */

extern CdlLOC g_Bust2Loc;                   /* 8005E7D8: BUST2.BIN start on the disc */
int  CdPosToInt(const CdlLOC *p);           /* 80040F4C: BCD m:s:f -> sector, minus 150 */
CdlLOC *CdIntToPos(int i, CdlLOC *p);       /* 80043E0C */
int  CdControl(u8 com, const u8 *param, u8 *result);  /* 80043F5C: com 2 = CdlSetloc */
int  CdRead(int sectors, u32 *buf, int mode);         /* 80044A6C: mode & 0x30 picks 2048/2340/2328-byte sectors */
CdlFILE *CdSearchFile(CdlFILE *fp, const char *name); /* 80040FCC */
int  CdReadSync(int mode, u8 *result);      /* 80044C08: mode 1 = poll, returns sectors left */

/* ------------------------------------------------------------------------ */
/* 8001F454  Archive_OpenToc                             Confirmed           */
/* Decompiled 2026-11-02, every instruction re-checked 2026-11-27. Called once from Game_Main (8001E8F4) with the file name. Builds "\NAME;1" (path[80] initialised from
 * the string "\\" at 800102B4: its two bytes, then memset of the other 78; upper-cased; ";1" at 800102B8), finds it
 * with CdSearchFile (retried while it returns NULL or -1), reads the first two sectors (4096 bytes: room for 511
 * entries) into a stack buffer, retrying until the read completes and the tag is "DF2_", keeps the file's CdlFILE
 * record (position at 8005E7D8 g_Bust2Loc, +6 words), then copies only 0xFB0 bytes (header + 501 entries) to
 * 8005E7F8, which the globals at 8005F7A8 follow. g_ArchiveToc points at the stack buffer during the read (the
 * reads and the magic test go through it) and at the copy afterwards. Returns the entry count. A larger directory
 * needs a larger copy. */
typedef struct ArchiveToc {                                    /* RAM copy of the BUST2.BIN header */
    char tag[4];                                               /* "DF2_" */
    u32 count;                                                 /* 501 */
    struct { u32 offset, size; } entry[501];
} ArchiveToc;

extern ArchiveToc *g_ArchiveToc;            /* 8005E7F0 */
extern CdlFILE g_Bust2File;                 /* 8005E7D8 (g_Bust2Loc is its .pos) */
extern ArchiveToc g_ArchiveTocCopy;         /* 8005E7F8, 0xFB0 bytes */
extern const char s_Root[];                 /* 800102B4 "\\" */
extern const char s_Version[];              /* 800102B8 ";1" */

/* PsyQ library routines (decomp/main_executable/psyq_symbols_USA.csv; libcd ones Likely by their bodies). */
char *strcat(char *d, const char *s);       /* 8004B55C: BIOS A(0x15) */
void *memset(void *d, int c, u32 n);        /* 8004B5CC: LIBC memset */
void Memcpy_Fast(void *d, const void *s, int n);        /* 8001F038 */
int  IsDf2Magic(const ArchiveToc *t);       /* 8001F8B4: *(u32 *)t == "DF2_" */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 102 words, 4 bytes longer. */
u32 Archive_OpenToc(const char *file)
{
    char path[80];                          /* sp+0x10 */
    u32 buffer[1024];                       /* sp+0x60: the two sectors read */
    CdlFILE fp;                             /* sp+0x1060 */
    u8 result[8];                           /* sp+0x1078 */
    char *c;
    int left;

    path[0] = s_Root[0];                    /* = "\\": the initialiser of a char[80] */
    path[1] = s_Root[1];
    memset(path + 2, 0, 0x4E);
    strcat(path, file);
    g_ArchiveToc = (ArchiveToc *)buffer;
    for (c = path; *c; c++)
        if ((u32)((u8)*c - 'a') < 26)
            *c -= 0x20;
    strcat(path, s_Version);
    do {
        while ((u32)CdSearchFile(&fp, path) + 1 < 2)   /* NULL or -1: search again */
            ;
        CdControl(2, (const u8 *)&fp.pos, 0);
        CdRead(2, (u32 *)g_ArchiveToc, 0x80);
        while ((left = CdReadSync(1, result)) > 0)
            ;
    } while (left != 0 || !IsDf2Magic(g_ArchiveToc));
    g_Bust2File = fp;
    Memcpy_Fast(&g_ArchiveTocCopy, g_ArchiveToc, 0xFB0);
    g_ArchiveToc = &g_ArchiveTocCopy;
    return g_ArchiveTocCopy.count;
}

/* ------------------------------------------------------------------------ */
/* 8001F5E8  Archive_StartRead                           Confirmed           */
/* Seek to the entry's sector (its offset is 2048-aligned) and start a 2048-byte
 * sector read of the whole entry into dest. Returns the entry size in bytes.    */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 23 of 45 words, same size. */
int Archive_StartRead(int entry, void *dest)
{
    u32 *row = (u32 *)(entry * 8 + (u32)g_ArchiveToc);
    u32 offset = row[2], sectors;
    int size = (int)row[3];
    CdlLOC loc = g_Bust2Loc;

    offset >>= 11;
    CdIntToPos(CdPosToInt(&g_Bust2Loc) + offset, &loc);
    sectors = (u32)(size + 0x7FF) >> 11;
    CdControl(2 /* CdlSetloc */, (u8 *)&loc, 0);
    CdRead(sectors, (u32 *)dest, 0x80 /* CdlModeSpeed, 2048-byte sectors; srl: unsigned */);
    return size;
}
