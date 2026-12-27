/*
 * archive_core.c -- the archive, decompression and TIM-table helpers of the Main Executable.
 *
 * DECOMPILED 2026-11-27 from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/archive_core.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 *   8001DFAC Match_LoadSharedArchive  Likely
 *   8001F6C0 Archive_LoadEntry        Confirmed
 *   8001F89C IsBpeMagic               Confirmed
 *   8001F8CC Archive_GetChild         Confirmed
 *   8001F0C8 Copy32Bytes              Confirmed
 *   80035DC4 Bpe_Decompress           Confirmed  (byte-pair decoding; the third argument receives the source end)
 *   80030310 TimTable_Resolve         Confirmed
 */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef short          s16;
typedef unsigned int   u32;
typedef int            s32;

typedef struct { s16 x, y, w, h; } RECT;

/* ==== 8001DFAC Match_LoadSharedArchive (Likely) =======================================================================
 * Loads the shared archive (BUST2.BIN entry 8: SharedArchive_LoadEntry8, tim_table_load.c) into `dst` with `buf` as
 * the read buffer, keeps the record index header in g_SharedIndex and the end of the used space in g_SharedEnd.
 * Callers: Match_Prepare / VsMatch_LoadScene / Practice_LoadScene (Game Flow), Game_Main. */
extern u32 *g_SharedIndex;          /* 8005E668 */
extern u8 *g_SharedEnd;             /* 8005E66C */
int SharedArchive_LoadEntry8(u8 *dst, u32 **out, u8 *buf);   /* 8003227C */

int Match_LoadSharedArchive(u8 *dst, u8 *buf)
{
    int used = SharedArchive_LoadEntry8(dst, &g_SharedIndex, buf);

    g_SharedEnd = dst + used;
    return used;                    /* retail leaves the callee's v0 */
}

/* ==== 8001F6C0 Archive_LoadEntry (Confirmed) ==========================================================================
 * Synchronous archive read: start the read of the whole entry, poll until it ends; restart while it ended in an error.
 * Returns the entry size (Archive_StartRead's value). */
int Archive_StartRead(int entry, void *dest);   /* 8001F5E8 (CD) */
int Archive_PollRead(void);                     /* 8001F69C: CdReadSync(1): > 0 sectors left, 0 done, < 0 error */

int Archive_LoadEntry(int entry, void *dest)
{
    int size, left;

    do {
        size = Archive_StartRead(entry, dest);
        do
            left = Archive_PollRead();
        while (left > 0);
    } while (left != 0);
    return size;
}

/* ==== 8001F89C IsBpeMagic (Confirmed) ================================================================================= */
int IsBpeMagic(const void *p)
{
    return *(const u32 *)p == 0x5F455042;      /* "BPE_" */
}

/* ==== 8001F8CC Archive_GetChild (Confirmed) ===========================================================================
 * A DFS_ / DBI_ style archive: {magic, count, {offset, size}[count]}. *child = archive + offset[index]; returns
 * size[index]. No range check. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 8 of 9 words, same size. */
u32 Archive_GetChild(u8 *archive, int index, u8 **child)
{
    u32 *row = (u32 *)(index * 8 + (u32)archive);

    *child = archive + row[2];
    return row[3];
}

/* ==== 8001F0C8 Copy32Bytes (Confirmed) ================================================================================
 * Copies 32 bytes (a MATRIX) as words: four loads then four stores, twice (the order matters for overlapping
 * buffers, which the loads-then-stores halves keep). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 18 words, 4 bytes shorter. */
void Copy32Bytes(u32 *dst, const u32 *src)
{
    u32 a, b, c, d;

    a = src[0]; b = src[1]; c = src[2]; d = src[3];
    dst[0] = a; dst[1] = b; dst[2] = c; dst[3] = d;
    a = src[4]; b = src[5]; c = src[6]; d = src[7];
    dst[4] = a; dst[5] = b; dst[6] = c; dst[7] = d;
}

/* ==== 80035DC4 Bpe_Decompress (Confirmed) =============================================================================
 * Hand-written byte-pair decoder (Philip Gage's BPE) working in the scratchpad: it saves its s0 / s1 at 1F800000 /
 * 1F800004 (left there: the scratchpad keeps the caller's registers), the left / right pair tables at 1F800008 /
 * 1F800108 and the expansion stack from 1F800208 (pushes two bytes, pops one).
 * Input: "BPE_", a big-endian u32 size (counted from the start, header included), then blocks until the size is used:
 *   pair table: from code 0, a byte b > 0x7F skips b - 0x7F codes (literal codes, stopping at 256), otherwise b + 1
 *               codes follow, each {left[, right when left != code]}; until code 256;
 *   a big-endian u16 count of packed bytes, then the bytes, each expanded through the tables.
 * Every block starts from left[c] = c (written as words). Returns the end of the output; *src_end = the end of the
 * input. (Callers: ModeOverlay_Load, TimTable_LoadCore.) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 122 words, 76 bytes longer. */
u8 *Bpe_Decompress(const u8 *src, u8 *dst, const u8 **src_end)
{
    u32 *save = (u32 *)0x1F800000;
    u8 *left = (u8 *)0x1F800008, *right = (u8 *)0x1F800108, *bottom = (u8 *)0x1F800208;
    const u8 *end;

    /* the retail routine keeps two constants in s0 / s1 and saves the caller's values in the scratchpad */
    __asm__ volatile("sw $16, 0(%0)\n\tsw $17, 4(%0)" :: "r"(save) : "memory");
    end = src + (((u32)src[4] << 24 | (u32)src[5] << 16 | (u32)src[6] << 8 | src[7]));
    src += 8;
    if (src < end) {
        u8 *stack = bottom;

        do {
            u32 *w = (u32 *)left, v = 0x03020100, c, b, last, count, x;

            do {
                w[0] = v; v += 0x04040404;
                w[1] = v; v += 0x04040404;
                w[2] = v; v += 0x04040404;
                w[3] = v; v += 0x04040404;
                w[4] = v; v += 0x04040404;
                w[5] = v; v += 0x04040404;
                w[6] = v; v += 0x04040404;
                w[7] = v; v += 0x04040404;
                w += 8;
            } while (w != (u32 *)right);
            c = 0;
            b = *src;
            for (;;) {
                src++;
                if ((s32)(b - 0x7F) > 0) {
                    c += b - 0x7F;
                    if (c == 0x100)
                        break;
                    b = 0;
                }
                last = c + b;
                do {
                    u32 l = *src++;

                    left[c] = l;
                    if (c != l)
                        right[c] = *src++;
                } while (c++ != last);
                b = *src;
                if (c == 0x100)
                    break;
            }
            count = (u32)src[0] << 8 | src[1];
            src += 2;
            for (;;) {
                if (stack == bottom) {
                    if (count == 0)
                        break;
                    count--;
                    x = *src++;
                } else {
                    x = *--stack;
                }
                if (x == left[x]) {
                    *dst++ = x;
                } else {
                    stack[1] = left[x];
                    stack[0] = right[x];
                    stack += 2;
                }
            }
        } while (src < end);
    }
    *src_end = src;
    return dst;
}

/* ==== 80030310 TimTable_Resolve (Confirmed) ===========================================================================
 * TimTable_LoadCore (tim_table_load.c) without the uploads: for a TIM table whose images are already in VRAM, fills in
 * each record from archive child start + i (texture page, CLUT id, UV origin, size, both rectangles; the record's own
 * VRAM positions when x >= 0) and points +0x18 / +0x1C at the TIM's CLUT words / pixel block (LoadCore clears them).
 * No decompression, no LoadImage, no DrawSync. Returns start + the records resolved. */
typedef struct TimSprite {          /* 0x30 bytes (tim_table_load.c) */
    char *name;                     /* +00 "" ends the table (lb: signed) */
    u8   compressed;                /* +04 (not read here) */
    u8   pad_05;
    s16  vram_clut_x, vram_clut_y;  /* +06 */
    s16  vram_pixel_x, vram_pixel_y;/* +0A */
    u8   u, v;                      /* +0E */
    s16  w, h;                      /* +10 */
    u16  clut, tpage;               /* +14 */
    void *clut_data, *pixel_data;   /* +18 */
    RECT clut_rect, pixel_rect;     /* +20, +28 */
} TimSprite;

u16 GetClut(int x, int y);                                 /* 8004AD3C PsyQ LIBGPU */
u16 GetTPage(int tp, int abr, int x, int y);               /* 8004ACFC PsyQ LIBGPU */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 188 words, 164 bytes shorter. */
int TimTable_Resolve(TimSprite *t, u8 *archive, int index)
{
    RECT crect, prect;

    while (t->name[0] != 0) {
        u8 *tim, *pix;
        u32 flags, mode, shift;
        RECT *cr;
        u16 *clut_words;

        Archive_GetChild(archive, index, &tim);
        flags = *(u32 *)(tim + 4);
        mode = flags & 7;
        if (flags & 8) {
            u16 *h = (u16 *)(tim + 0x14);

            cr = &crect;
            clut_words = h;
            crect.x = h[-4]; crect.y = h[-3]; crect.w = h[-2]; crect.h = h[-1];
            pix = tim + 0x14 + ((*(u32 *)(tim + 8) >> 2) << 2);
        } else {
            cr = 0;
            clut_words = 0;
            pix = tim + 0x14;
        }
        {
            u16 *h = (u16 *)pix;

            prect.x = h[-4]; prect.y = h[-3]; prect.w = h[-2]; prect.h = h[-1];
        }
        t->clut_data = clut_words;
        t->pixel_data = pix;
        if (t->vram_clut_x >= 0 && (flags & 8)) {
            cr->x = t->vram_clut_x;
            cr->y = t->vram_clut_y;
        }
        if (t->vram_pixel_x >= 0) {
            prect.x = t->vram_pixel_x;
            prect.y = t->vram_pixel_y;
        }
        if (flags & 8) {
            t->clut = GetClut(cr->x, cr->y);
            t->clut_rect = *cr;
        } else {
            t->clut = 0xFFFF;
            t->clut_rect.h = 0;
            t->clut_rect.w = 0;
            t->clut_rect.y = 0;
            t->clut_rect.x = 0;
        }
        t->tpage = GetTPage(mode, 0, prect.x, prect.y);
        shift = (2 - mode) & 31;                       /* sllv: 4-bit x4, 8-bit x2, 16-bit x1 (others wrap) */
        t->u = (prect.x << shift) & (0xFF >> mode);
        t->v = (u8)prect.y;
        t->w = prect.w << shift;
        t->h = prect.h;
        t->pixel_rect = prect;
        t++;
        index++;
    }
    return index;
}
