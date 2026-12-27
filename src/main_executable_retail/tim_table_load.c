/*
 * tim_table_load.c -- the resident TIM-table loaders (Main Executable): readable, compilable C.
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59, 2026-11-26, instruction by instruction), proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/tim_table_load.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * A TIM table is an array of 0x30-byte TimSprite records ending at a record whose name is "" (name[0] == 0).
 * Record i takes archive child start + i: TIM data, BPE-compressed when record +4 is 1. The routine uploads the
 * CLUT block (if the TIM has one) and the pixel block, to the record's own VRAM position when it gives one
 * (x >= 0) or else to the TIM's, and fills in the record (texture page, CLUT, UV origin, size, both rectangles).
 */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef short          s16;
typedef unsigned int   u32;

typedef struct { s16 x, y, w, h; } RECT;

typedef struct TimSprite {          /* 0x30 bytes (decomp/character_select bag2_select_types.h) */
    char *name;                     /* +00 "" ends the table */
    u8   compressed;                /* +04 1: the archive child is BPE-compressed */
    u8   pad_05;
    s16  vram_clut_x, vram_clut_y;  /* +06 CLUT position, x < 0: the TIM's own */
    s16  vram_pixel_x, vram_pixel_y;/* +0A pixel position, x < 0: the TIM's own */
    u8   u, v;                      /* +0E texture-page origin of the image */
    s16  w, h;                      /* +10 width in texels (w << (2 - mode)), height */
    u16  clut, tpage;               /* +14 GetClut id (0xFFFF: none), LoadTPage id */
    void *clut_data, *pixel_data;   /* +18 cleared (never set here) */
    RECT clut_rect, pixel_rect;     /* +20, +28 where the blocks went */
} TimSprite;

extern TimSprite g_HudSprites[];    /* 80055FCC */

int  Archive_GetChild(void *archive, int index, u8 **child);   /* 8001F8CC: returns the size, *child = data */
void Archive_LoadEntry(int entry, void *dest);                 /* 8001F6C0 (CD) */
int  IsDfsMagic(const void *p);                                /* 8001F86C: *(u32 *)p == "DFS_" */
void Memcpy_Fast(void *dst, const void *src, int n);           /* 8001F038 */
int  Records_IndexPointers(u8 *data, u8 **out);                /* 800140EC: length-prefixed records -> pointers */
void Bpe_Decompress(const void *src, void *dst, int *size);    /* 80035DC4 */
void LoadImage(RECT *r, const void *data);                     /* 80048234 PsyQ libgpu */
u16  GetClut(int x, int y);                                    /* 8004AD3C PsyQ libgpu */
u16  LoadTPage(const void *pix, int tp, int abr, int x, int y, int w, int h);   /* 8004AB0C PsyQ libgpu */
int  DrawSync(int mode);                                       /* 80047F88 PsyQ libgpu */

/* 8002FF80 (844 B) TimTable_LoadCore(table, buffer, archive, start): returns start + the records loaded. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 211 words, 160 bytes shorter. */
int TimTable_LoadCore(TimSprite *t, u8 *buffer, void *archive, int index)
{
    RECT crect, prect;
    while (t->name[0] != 0) {
        u8 *tim;
        u32 flags;
        int mode, shift;
        RECT *cr;
        u16 *clut_words;
        u8 *pix;
        int size;

        Archive_GetChild(archive, index, &tim);
        if (t->compressed == 1) {                      /* 8002FFE0: decompress into the caller's buffer */
            Bpe_Decompress(tim, buffer, &size);
            tim = buffer;
        }
        flags = *(u32 *)(tim + 4);
        mode = flags & 7;
        if (flags & 8) {                               /* 8003001C: a CLUT block at +8 (length, rect, data) */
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
        {                                              /* 800300A0: the pixel block's rect, just before its data */
            u16 *h = (u16 *)pix;
            prect.x = h[-4]; prect.y = h[-3]; prect.w = h[-2]; prect.h = h[-1];
        }
        t->clut_data = 0;
        t->pixel_data = 0;
        if (t->vram_clut_x >= 0 && (flags & 8)) {      /* the record's own CLUT position */
            cr->x = t->vram_clut_x;
            cr->y = t->vram_clut_y;
        }
        if (t->vram_pixel_x >= 0) {
            prect.x = t->vram_pixel_x;
            prect.y = t->vram_pixel_y;
        }
        if (flags & 8) {
            LoadImage(cr, clut_words);
            t->clut = GetClut(cr->x, cr->y);
            t->clut_rect = *cr;
        } else {
            t->clut = 0xFFFF;
            t->clut_rect.x = t->clut_rect.y = t->clut_rect.w = t->clut_rect.h = 0;
        }
        shift = 2 - mode;                              /* 4-bit: x4 texels per VRAM word pair, 8-bit: x2 */
        t->tpage = LoadTPage(pix, mode, 0, prect.x, prect.y, prect.w << shift, prect.h);
        t->u = (prect.x << shift) & (0xFF >> mode);
        t->v = (u8)prect.y;
        t->w = prect.w << shift;
        t->h = prect.h;
        t->pixel_rect = prect;
        index++;
        DrawSync(0);
        t++;
    }
    return index;
}

/* 800302CC (68 B) TimTable_DecompressUpload(table, archive, start): TimTable_LoadCore with a 0x15048-byte
 * decompression buffer in its own frame (frame 0x15058). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 15 of 17 words, same size. */
int TimTable_DecompressUpload(TimSprite *t, void *archive, int index)
{
    u8 buffer[0x15040];
    return TimTable_LoadCore(t, buffer, archive, index);
}

/* 8003227C (224 B) SharedArchive_LoadEntry8(dst, out, buf): reads archive entry 8 into buf until it holds a DFS_
 * archive (the CD retry loop), copies child 0 (length-prefixed records) to dst and indexes them: after the copy,
 * word-aligned, a header {count, pointer to the index} and the index (one pointer per record) follow; *out = the
 * header. Then g_HudSprites loads from children 1... Returns the bytes used at dst. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 29 of 56 words, same size. */
int SharedArchive_LoadEntry8(u8 *dst, u32 **out, u8 *buf)
{
    u8 *child;
    int size;
    u32 *header;
    u8 *p;
    do
        Archive_LoadEntry(8, buf);
    while (!IsDfsMagic(buf));
    size = Archive_GetChild(buf, 0, &child);
    Memcpy_Fast(dst, child, size);
    p = dst + size;
    p = (u8 *)(((u32)p + 3) & ~3u);
    header = (u32 *)p;
    p = (u8 *)(((u32)(header + 2) + 3) & ~3u);
    header[1] = (u32)p;
    header[0] = Records_IndexPointers(dst, (u8 **)p);
    p += header[0] * 4;
    TimTable_DecompressUpload(g_HudSprites, buf, 1);
    *out = header;
    return p - dst;
}
