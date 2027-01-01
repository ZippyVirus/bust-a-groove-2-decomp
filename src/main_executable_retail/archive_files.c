/*
 * archive_files.c -- small helpers around BUST2.BIN and its contents (Main Executable 8001F038, 8001F69C..8001F8CC).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/archive_files.py, randomized states). That is behaviour only; the
 * byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Every part of BUST2.BIN begins with four letters that say what it is, a "magic" number:
 *
 *   "DF2_"  the directory at the start of BUST2.BIN        "DFS_"  an archive with numbered children
 *   "DBI_"  program code (an overlay)                      "BPE_"  compressed data (IsBpeMagic, archive_core.c)
 *
 * The loaders read a part again until its magic is right, so a read error on a scratched disc costs time, not a crash.
 * As a number the letters stand in reverse, because the PlayStation stores the lowest byte first: 'D' 'F' 'S' '_' = 0x5F534644.
 */
typedef unsigned char  u8;
typedef unsigned int   u32;

typedef struct { u8 minute, second, sector, track; } CdlLOC;        /* BCD, PsyQ libcd */
typedef struct { CdlLOC pos; u32 size; char name[16]; } CdlFILE;    /* PsyQ, 24 bytes */
typedef struct { char tag[4]; u32 count; struct { u32 offset, size; } entry[501]; } ArchiveToc;

extern CdlLOC g_Bust2Loc;                   /* 8005E7D8: where BUST2.BIN starts on the disc */
extern ArchiveToc *g_ArchiveToc;            /* 8005E7F0 */

void *memcpy(void *dst, const void *src, u32 n);        /* 8004B5BC  BIOS */
int  CdReadSync(int mode, u8 *result);                  /* 80044C08  mode 1: only ask */
int  CdPosToInt(const CdlLOC *p);                       /* 80040F4C  minutes:seconds:sector to a sector number */
CdlLOC *CdIntToPos(int i, CdlLOC *p);                   /* 80043E0C  and back */
int  CdControl(u8 com, const u8 *param, u8 *result);    /* 80043F5C */
CdlFILE *CdSearchFile(CdlFILE *fp, const char *name);   /* 80040FCC */
int  DrawSync(int mode);                                /* 80047F88 */
void EnterCriticalSection(void);                        /* 8004B6DC */
void FlushCache(void);                                  /* 8004B60C */
void ExitCriticalSection(void);                         /* 8004B6EC */

#define CdlSetloc 2
#define CdlSeekL  0x15

/* ------------------------------------------------------------------------ */
/* 8001F038  Memcpy_Fast                                 Confirmed           */
/* A copy by words when both addresses are multiples of 4, the rest by bytes;
 * any other copy goes to the BIOS, which copies byte by byte. Returns dst + n
 * after a word copy, but dst after a BIOS copy.
 * Retail wrote the two loops as inline assembly: they use t0, which the
 * compiler never picks while a0 is free, and fill the branch's delay slot by
 * hand. In C each loop is  while (src != end) *dst++ = *src++;              */
#define COPY_LOOP(load, store, step, end)                                                                       \
    "beq %1, " end ", 2f\n\tnop\n1:\t" load " $8, 0(%1)\n\taddiu %1, %1, " #step "\n\taddiu %0, %0, " #step "\n\t"  \
    "bne %1, " end ", 1b\n\t" store " $8, -" #step "(%0)\n2:\n\t"

void *Memcpy_Fast(void *dst_, const void *src_, u32 n)
{
    u8 *dst = dst_;
    const u8 *src = src_;

    if (((u32)dst & 3) || ((u32)src & 3)) {
        memcpy(dst, src, n);
    } else {
        u32 count = n >> 2, rest = n & 3;
        const u8 *words = src + count * 4;
        const u8 *end = words + rest;

        __asm__ volatile(".set push\n\t.set\tnoreorder\n\t"
                         COPY_LOOP("lw", "sw", 4, "%2")
                         COPY_LOOP("lbu", "sb", 1, "%3")
                         ".set\treorder\n\t.set pop"
                         : "+r"(dst), "+r"(src) : "r"(words), "r"(end) : "$8", "memory");
    }
    return dst;
}

/* ------------------------------------------------------------------------ */
/* 8001F69C  Archive_PollRead                            Confirmed           */
/* Sectors still to come, 0 when the read is complete, below 0 on an error.  */
int Archive_PollRead(void)
{
    u8 result[8];

    return CdReadSync(1, result);
}

/* ------------------------------------------------------------------------ */
/* 8001F720  Archive_SeekEntry                           Likely              */
/* Tells the drive where an entry of BUST2.BIN begins: the file's first sector
 * plus the entry's offset / 2048. Nothing on the disc calls it.             */
void Archive_SeekEntry(int entry)
{
    u32 *row = (u32 *)(entry * 8 + (u32)g_ArchiveToc);
    u32 offset = row[2];
    CdlLOC loc = g_Bust2Loc;

    CdIntToPos(CdPosToInt(&g_Bust2Loc) + (offset >> 11), &loc);
    CdControl(CdlSetloc, (u8 *)&loc, 0);
}

/* ------------------------------------------------------------------------ */
/* 8001F7A0  empty, and nothing on the disc calls it                         */
void func_8001F7A0(void)
{
}

/* ------------------------------------------------------------------------ */
/* 8001F7A8  Cd_SeekFile                                 Likely              */
/* Moves the drive's head to a file, if it exists. Nothing calls it.         */
void Cd_SeekFile(const char *name)
{
    CdlFILE file;
    u8 result[8];

    if (CdSearchFile(&file, name))
        CdControl(CdlSeekL, (u8 *)&file.pos, result);
}

/* ------------------------------------------------------------------------ */
/* 8001F7E0  Overlay_Install                             Confirmed           */
/* Puts an overlay in its place: {"DBI_", size of the code, size of its empty
 * variables}, then the code. Copies the code, clears the variables behind it,
 * and empties the CPU's instruction cache, which may still hold the code that
 * stood there before. It checks no size: the header alone says how far it
 * writes.                                                                   */
void Overlay_Install(const u32 *dbi, u8 *dest)
{
    u32 size = dbi[1], empty = dbi[2], i;

    Memcpy_Fast(dest, dbi + 3, size);
    dest += size;
    for (i = 0; i < empty; i++)
        *dest++ = 0;
    DrawSync(0);
    EnterCriticalSection();
    FlushCache();
    ExitCriticalSection();
}

/* ------------------------------------------------------------------------ */
/* 8001F86C  IsDfsMagic                                  Confirmed           */
int IsDfsMagic(const u32 *data)
{
    return *data == 0x5F534644;             /* "DFS_" */
}

/* ------------------------------------------------------------------------ */
/* 8001F884  IsDbiMagic                                  Confirmed           */
int IsDbiMagic(const u32 *data)
{
    return *data == 0x5F494244;             /* "DBI_" */
}

/* ------------------------------------------------------------------------ */
/* 8001F8B4  IsDf2Magic                                  Confirmed           */
int IsDf2Magic(const u32 *data)
{
    return *data == 0x5F324644;             /* "DF2_" */
}
