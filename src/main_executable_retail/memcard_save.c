/*
 * memcard_save.c -- the save-file write and read (Main Executable): MemCard_Save 800239CC, MemCard_Load
 * 80023C90.
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/memcard_save.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * The card I/O (PsyQ LIBAPI open/lseek/read/write/close, the card event helpers) are stubs in the proof.
 */
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned int u32;

int  open(const char *name, int mode);                  /* 8004B6FC LIBAPI */
int  lseek(int fd, int offset, int whence);             /* 8004B70C */
int  read(int fd, void *buf, int n);                    /* 8004B71C */
int  write(int fd, void *buf, int n);                   /* 8004B72C */
int  close(int fd);                                     /* 8004B73C */
int  MemCard_Ready(int port);                           /* 800238C0 Likely: 0 when the card answers */
int  MemCard_Probe(int port);                           /* 80023814 Confirmed */
int  MemCard_FileMissing(int port);                     /* 80023978 (annotated MemCard_FileExists, Likely): the
                                                           file is created when it returns non-zero, so the
                                                           polarity of that name is reversed (Speculative) */
int  SaveRecord_Bad(const u8 *record);                  /* 80023C48 Confirmed: 0 when word 63 = XOR of words 0..62 */

extern const char g_SaveName[];                         /* 80052848 "bu00:BASLUS-01159..." */
extern const u8 g_SaveHeader[512];                      /* 8005285C card header and icon; byte 3 = block count */
extern u8 g_Save[];                                     /* 8004F650 */
#define RECORD_BYTES 0x84                               /* 33 words */
typedef struct SaveRecord { u32 word[RECORD_BYTES / 4]; } SaveRecord;

/* 800239CC MemCard_Save(port), Confirmed: header + two identical records (+0x200, +0x300) with the XOR of their first
 * 63 words in word 63, written and read back to verify. 0, -1, or 1 when the file cannot be created. */
typedef struct { u32 words[0x80]; } SaveHeader;
typedef struct { SaveHeader header; union { SaveRecord record; u32 words[64]; } copy[2]; } SaveFile;
int MemCard_Save(int port)
{
    u8 buf[1024], check[1024];
    u32 sum, k;
    int fd;

    if (MemCard_Ready(port))
        return -1;
    for (k = 0; k < 1024; k++)
        buf[k] = 0;
    ((SaveFile *)buf)->header = *(SaveHeader *)g_SaveHeader;
    ((SaveFile *)buf)->copy[0].record = *(SaveRecord *)g_Save;
    ((SaveFile *)buf)->copy[1].record = *(SaveRecord *)g_Save;
    sum = 0;
    for (k = 0; k < 63; k++)
        sum ^= ((u32 *)(buf + 0x200))[k];
    ((SaveFile *)buf)->copy[0].words[63] = sum;
    ((SaveFile *)buf)->copy[1].words[63] = sum;
    if (MemCard_Probe(port))
        return -1;
    if (MemCard_FileMissing(port)) {                    /* create with the header's block count */
        fd = open(g_SaveName, ((s8)g_SaveHeader[3] << 16) | 0x200);
        if (fd == -1)
            return 1;
        close(fd);
    }
    fd = open(g_SaveName, 2);
    if (fd == -1)
        return -1;
    k = write(fd, buf, 1024);
    close(fd);
    if (k != 1024)
        return -1;
    fd = open(g_SaveName, 1);
    if (fd == -1)
        return -1;
    k = read(fd, check, 1024);
    close(fd);
    if (k != 1024)
        return -1;
    for (k = 0; k < 1024; k++)
        if (buf[k] != check[k])
            return -1;
    return 0;
}

/* 80023C48 SaveRecord_Bad(record), Confirmed: 0 when word 63 is the XOR of words 0..62, else -1. */
int SaveRecord_Bad(const u8 *record)
{
    u32 sum = 0, i;

    for (i = 0; i < 63; i++)
        sum ^= ((const u32 *)record)[i];
    if (((const u32 *)record)[i] != sum)
        return -1;
    return 0;
}

/* 80023C90 MemCard_Load(port), Confirmed: read the two records (file offset 512) and load the first valid one. */
int MemCard_Load(int port)
{
    u8 rec[512];
    const u8 *use;
    int fd, n;

    if (MemCard_Ready(port))
        return -1;
    fd = open(g_SaveName, 1);
    if (fd == -1 || lseek(fd, 512, 0) == -1)            /* a failed seek leaves the file open */
        return -1;
    n = read(fd, rec, 512);
    close(fd);
    if (n != 512)
        return -1;
    use = rec;
    if (SaveRecord_Bad(use)) {
        use = rec + 256;
        if (SaveRecord_Bad(use))
            return -1;
    }
    *(SaveRecord *)g_Save = *(const SaveRecord *)use;
    return 0;
}

