/*
 * mesh_packets.c -- Mesh_BuildPackets 8001FF34..80021D5C: writes a type-1 mesh's GPU packets, once per display
 * buffer, when a model is loaded (Model_BuildPackets 8002254C calls it for node types 1 and 2).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-23 and proven against the
 * untouched retail bytes by tools/test_mesh_packets_decomp.py (random meshes).
 * Readable representation; not built into the disc.
 * The retail loops are kept, but this is not a byte match (score in decomp/main_executable/byte_match.csv).
 *
 * WHY IT MATTERS: the loop for primitive type k advances the packet cursor by a fixed number of bytes per record,
 * so a mesh's packet memory is sum over k of count[k] * stride[k]. Each model node gets this twice (one copy per
 * display buffer). The strides size the dancer's run-time memory after its model package.
 * The 32 renderers step through the same strides.
 *
 *   type   0  1  2  3  4  5  6  7  8  9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31
 *   bytes 20 24 32 40 40 52 28 36 64 88 32 40 60 76 52 64 20 24 28 32 36 44 28 32 28 36 40 52 68 88 36 44
 *
 * All 32 types are built here, 11 and 27 included.
 *
 * Mesh (file block, fixed up by Mesh_Fixup 80021E24): +0x14 + 4k = the type's records, +0xAC + 2k = s16 count.
 * Order of the loops is retail's (0, 6, 2, 4, 8, 1, 7, 3, 5, 9, then 10..31): packets are laid out in this order,
 * the order Mesh_Draw 80029588 reads them. A count of 0 or less builds nothing.
 *
 * Textured records end with u/v pairs, then a flags byte (low 5 bits: texture slot, high 3: semi-transparency) and
 * a palette row. The slot (0x30 bytes) gives the page's u/v offset (+0xE, +0xF), palette (+0x14) and tpage (+0x16).
 * The renderers only rewrite screen positions and lit colours each frame.
 */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef short          s16;
typedef unsigned int   u32;
typedef int            s32;

void SetPolyF3(u8 *p);                                        /* 8004ADCC */
void SetPolyFT3(u8 *p);                                       /* 8004ADEC */
void SetPolyG3(u8 *p);                                        /* 8004AE0C */
void SetPolyGT3(u8 *p);                                       /* 8004AE2C */
void SetPolyF4(u8 *p);                                        /* 8004AE4C */
void SetPolyFT4(u8 *p);                                       /* 8004AE6C */
void SetPolyG4(u8 *p);                                        /* 8004AE8C */
void SetPolyGT4(u8 *p);                                       /* 8004AEAC */
void SetSemiTrans(u8 *p, int on);                             /* 8004AD9C */
void AddPrim(u8 *ot, u8 *p);                                  /* 8004AD5C */
u32  GetTPage(int tp, int abr, int x, int y);                 /* 8004ACFC */
void SetDrawTPage(u8 *p, int dfe, int dtd, int tpage);        /* 8004AF6C */
void Memcpy_Fast(u8 *dst, u8 *src, u32 n);                    /* 8001F038 */

#define S16(p, off)  (*(s16 *)((p) + (off)))
#define H16(p, off)  (*(u16 *)((p) + (off)))
#define W32(p, off)  (*(u32 *)((p) + (off)))
#define COUNT(k)     S16(mesh, 0xAC + 2 * (k))
#define LIST(k)      (*(u8 **)(mesh + 0x14 + 4 * (k)))
#define EACH(k)      for (i = 0; i < COUNT(k); i++)
#define REC(k, size) u8 *r = LIST(k) + i * (size)

#define uv(pkt, pa, r, ra, slot) ((pkt)[pa] = (r)[ra] + (slot)[0xE], (pkt)[(pa) + 1] = (r)[(ra) + 1] + (slot)[0xF])
#define TPAGE(pk, at, slot, semi) do { if (semi) H16(pk, at) = H16(slot, 0x16) | ((semi) - 1) * 0x20; else H16(pk, at) = H16(slot, 0x16); } while (0)
#define SLOT(flags)  (tex + ((flags) & 0x1F) * 0x30)

/* palette: the slot's CLUT id plus one row (0x40) per step of the record's palette byte */
#define CLUT(at, row) H16(p, at) = H16(slot, 0x14) + (row) * 0x40

/* NONMATCHING (CC1PSX 2.95.2 -O2): 137 of 1930 words, 396 bytes shorter;
 * open: no exact form found yet. */
u8 *Mesh_BuildPackets(u8 *mesh, u8 *tex, u8 *p)
{
    int i, semi;

    /* lit, untextured and textured, without draw-mode packets */
    EACH(0) { SetPolyF3(p); p += 0x14; }
    EACH(6) { SetPolyG3(p); p += 0x1C; }

    EACH(2) {                                                 /* FT3 */
        REC(2, 0x10);
        u8 *slot;
        SetPolyFT3(p);
        semi = r[0xE] >> 5;
        if (semi)
            SetSemiTrans(p, 1);
        slot = SLOT(r[0xE]);
        uv(p, 0x0C, r, 0x8, slot);
        uv(p, 0x14, r, 0xA, slot);
        uv(p, 0x1C, r, 0xC, slot);
        CLUT(0x0E, r[0xF]);
        TPAGE(p, 0x16, slot, semi);
        p += 0x20;
    }
    EACH(4) {                                                 /* GT3 */
        REC(4, 0x14);
        u8 *slot;
        SetPolyGT3(p);
        semi = r[0x12] >> 5;
        if (semi)
            SetSemiTrans(p, 1);
        slot = SLOT(r[0x12]);
        uv(p, 0x0C, r, 0xC, slot);
        uv(p, 0x18, r, 0xE, slot);
        uv(p, 0x24, r, 0x10, slot);
        CLUT(0x0E, r[0x13]);
        TPAGE(p, 0x1A, slot, semi);
        p += 0x28;
    }
    EACH(8) {                                                 /* G3 + GT3 slid down into one 15-word packet */
        REC(8, 0x18);
        u8 *slot, *t = p + 0x1C;
        SetPolyG3(p);
        SetPolyGT3(t);
        semi = r[0x16] >> 5;
        if (semi)
            SetSemiTrans(t, 1);
        slot = SLOT(r[0x16]);
        uv(t, 0x0C, r, 0x10, slot);
        uv(t, 0x18, r, 0x12, slot);
        uv(t, 0x24, r, 0x14, slot);
        H16(t, 0x0E) = H16(slot, 0x14) + r[0x17] * 0x40;
        TPAGE(t, 0x1A, slot, semi);
        Memcpy_Fast(t, t + 4, 0x24);                          /* the GT3's words over its own tag */
        p[3] = 0x0F;                                          /* packet length in words */
        p += 0x40;
    }
    EACH(1) { SetPolyF4(p); p += 0x18; }
    EACH(7) { SetPolyG4(p); p += 0x24; }
    EACH(3) {                                                 /* FT4 */
        REC(3, 0x10);
        u8 *slot;
        SetPolyFT4(p);
        semi = r[0xE] >> 5;
        if (semi)
            SetSemiTrans(p, 1);
        slot = SLOT(r[0xE]);
        uv(p, 0x0C, r, 0x6, slot);
        uv(p, 0x14, r, 0xC, slot);
        uv(p, 0x1C, r, 0x8, slot);
        uv(p, 0x24, r, 0xA, slot);
        CLUT(0x0E, r[0xF]);
        TPAGE(p, 0x16, slot, semi);
        p += 0x28;
    }
    EACH(5) {                                                 /* GT4 */
        REC(5, 0x18);
        u8 *slot;
        SetPolyGT4(p);
        semi = r[0x14] >> 5;
        if (semi)
            SetSemiTrans(p, 1);
        slot = SLOT(r[0x14]);
        uv(p, 0x0C, r, 0xC, slot);
        uv(p, 0x18, r, 0x12, slot);
        uv(p, 0x24, r, 0xE, slot);
        uv(p, 0x30, r, 0x10, slot);
        CLUT(0x0E, r[0x15]);
        TPAGE(p, 0x1A, slot, semi);
        p += 0x34;
    }
    EACH(9) {                                                 /* G4 + GT4, linked as one chain */
        REC(9, 0x20);
        u8 *slot, *t = p + 0x24;
        SetPolyG4(p);
        SetPolyGT4(t);
        semi = r[0x1C] >> 5;
        if (semi)
            SetSemiTrans(t, 1);
        slot = SLOT(r[0x1C]);
        uv(t, 0x0C, r, 0x14, slot);
        uv(t, 0x18, r, 0x1A, slot);
        uv(t, 0x24, r, 0x16, slot);
        uv(t, 0x30, r, 0x18, slot);
        H16(t, 0x0E) = H16(slot, 0x14) + r[0x1D] * 0x40;
        TPAGE(t, 0x1A, slot, semi);
        AddPrim(p, t);
        p += 0x58;
    }

    /* baked colours (the record's RGB words) */
    EACH(10) {                                                /* FT3 */
        REC(10, 0x10);
        u8 *slot = SLOT(r[0xE]);
        semi = r[0xE] >> 5;
        uv(p, 0x0C, r, 0x8, slot);
        uv(p, 0x14, r, 0xA, slot);
        uv(p, 0x1C, r, 0xC, slot);
        CLUT(0x0E, r[0xF]);
        TPAGE(p, 0x16, slot, semi);
        W32(p, 4) = W32(r, 4);
        SetPolyFT3(p);
        if (semi)
            SetSemiTrans(p, 1);
        p += 0x20;
    }
    EACH(11) {                                                /* FT4 */
        REC(11, 0x14);
        u8 *slot = SLOT(r[0x10]);
        semi = r[0x10] >> 5;
        uv(p, 0x0C, r, 0x8, slot);
        uv(p, 0x14, r, 0xE, slot);
        uv(p, 0x1C, r, 0xA, slot);
        uv(p, 0x24, r, 0xC, slot);
        CLUT(0x0E, r[0x11]);
        TPAGE(p, 0x16, slot, semi);
        W32(p, 4) = W32(r, 4);
        SetPolyFT4(p);
        if (semi)
            SetSemiTrans(p, 1);
        p += 0x28;
    }

    /* two-layer decals: an untextured polygon under a textured one (lit: 12-15; 12/13 draw the texture unlit) */
    EACH(12) {                                                /* G3 + FT3 */
        REC(12, 0x14);
        u8 *slot, *t = p + 0x1C;
        SetPolyG3(p);
        SetPolyFT3(t);
        semi = r[0x12] >> 5;
        if (semi)
            SetSemiTrans(t, 1);
        slot = SLOT(r[0x12]);
        p[0x22] = 0x80;
        p[0x21] = 0x80;
        p[0x20] = 0x80;
        uv(t, 0x0C, r, 0xC, slot);
        uv(t, 0x14, r, 0xE, slot);
        uv(t, 0x1C, r, 0x10, slot);
        H16(t, 0x0E) = H16(slot, 0x14) + r[0x13] * 0x40;
        TPAGE(t, 0x16, slot, semi);
        AddPrim(p, t);
        p += 0x3C;
    }
    EACH(13) {                                                /* G4 + FT4 */
        REC(13, 0x18);
        u8 *slot, *t = p + 0x24;
        SetPolyG4(p);
        SetPolyFT4(t);
        semi = r[0x14] >> 5;
        if (semi)
            SetSemiTrans(t, 1);
        slot = SLOT(r[0x14]);
        p[0x2A] = 0x80;
        p[0x29] = 0x80;
        p[0x28] = 0x80;
        uv(t, 0x0C, r, 0xC, slot);
        uv(t, 0x14, r, 0x12, slot);
        uv(t, 0x1C, r, 0xE, slot);
        uv(t, 0x24, r, 0x10, slot);
        H16(t, 0x0E) = H16(slot, 0x14) + r[0x15] * 0x40;
        TPAGE(t, 0x16, slot, semi);
        AddPrim(p, t);
        p += 0x4C;
    }
    EACH(14) {                                                /* F3 + FT3 */
        REC(14, 0x10);
        u8 *slot, *t = p + 0x14;
        SetPolyF3(p);
        SetPolyFT3(t);
        semi = r[0xE] >> 5;
        if (semi)
            SetSemiTrans(t, 1);
        slot = SLOT(r[0xE]);
        uv(t, 0x0C, r, 0x8, slot);
        uv(t, 0x14, r, 0xA, slot);
        uv(t, 0x1C, r, 0xC, slot);
        H16(t, 0x0E) = H16(slot, 0x14) + r[0xF] * 0x40;
        TPAGE(t, 0x16, slot, semi);
        AddPrim(p, t);
        p += 0x34;
    }
    EACH(15) {                                                /* F4 + FT4 */
        REC(15, 0x14);
        u8 *slot, *t = p + 0x18;
        SetPolyF4(p);
        SetPolyFT4(t);
        semi = r[0x10] >> 5;
        if (semi)
            SetSemiTrans(t, 1);
        slot = SLOT(r[0x10]);
        uv(t, 0x0C, r, 0x8, slot);
        uv(t, 0x14, r, 0xE, slot);
        uv(t, 0x1C, r, 0xA, slot);
        uv(t, 0x24, r, 0xC, slot);
        H16(t, 0x0E) = H16(slot, 0x14) + r[0x11] * 0x40;
        TPAGE(t, 0x16, slot, semi);
        AddPrim(p, t);
        p += 0x40;
    }

    /* baked flat */
    EACH(16) { W32(p, 4) = W32(LIST(16), 8 * i + 4); SetPolyF3(p); p += 0x14; }
    EACH(17) { W32(p, 4) = W32(LIST(17), 8 * i + 4); SetPolyF4(p); p += 0x18; }

    /* semi-transparent untextured polygons: a draw-mode (tpage) packet first; abr is stored 1-based */
    EACH(18) {                                                /* F3, lit */
        SetDrawTPage(p, 1, 1, GetTPage(0, H16(LIST(18), 8 * i + 6) - 1, 0, 0));
        SetPolyF3(p + 8);
        SetSemiTrans(p + 8, 1);
        AddPrim(p, p + 8);
        p += 0x1C;
    }
    EACH(19) {                                                /* F4, lit */
        SetDrawTPage(p, 1, 1, GetTPage(0, H16(LIST(19), 8 * i + 6) - 1, 0, 0));
        SetPolyF4(p + 8);
        SetSemiTrans(p + 8, 1);
        AddPrim(p, p + 8);
        p += 0x20;
    }
    EACH(20) {                                                /* G3, lit */
        SetDrawTPage(p, 1, 1, GetTPage(0, H16(LIST(20), 0xC * i + 10) - 1, 0, 0));
        SetPolyG3(p + 8);
        SetSemiTrans(p + 8, 1);
        AddPrim(p, p + 8);
        p += 0x24;
    }
    EACH(21) {                                                /* G4, lit */
        SetDrawTPage(p, 1, 1, GetTPage(0, W32(LIST(21), 0x10 * i + 0xC) - 1, 0, 0));
        SetPolyG4(p + 8);
        SetSemiTrans(p + 8, 1);
        AddPrim(p, p + 8);
        p += 0x2C;
    }
    EACH(22) {                                                /* F3, baked: colour's top byte = abr + 1 */
        REC(22, 8);
        W32(p, 0xC) = W32(r, 4);
        SetDrawTPage(p, 1, 1, GetTPage(0, r[7] - 1, 0, 0));
        SetPolyF3(p + 8);
        SetSemiTrans(p + 8, 1);
        AddPrim(p, p + 8);
        p += 0x1C;
    }
    EACH(23) {                                                /* F4, baked */
        REC(23, 8);
        W32(p, 0xC) = W32(r, 4);
        SetDrawTPage(p, 1, 1, GetTPage(0, r[7] - 1, 0, 0));
        SetPolyF4(p + 8);
        SetSemiTrans(p + 8, 1);
        AddPrim(p, p + 8);
        p += 0x20;
    }
    EACH(24) {                                                /* G3, baked */
        REC(24, 0x10);
        W32(p, 4) = W32(r, 0xC);
        W32(p, 0xC) = W32(r, 8);
        W32(p, 0x14) = W32(r, 4);
        SetPolyG3(p);
        p += 0x1C;
    }
    EACH(25) {                                                /* G4, baked */
        REC(25, 0x14);
        W32(p, 4) = W32(r, 4);
        W32(p, 0xC) = W32(r, 0x10);
        W32(p, 0x14) = W32(r, 8);
        W32(p, 0x1C) = W32(r, 0xC);
        SetPolyG4(p);
        p += 0x24;
    }
    EACH(26) {                                                /* GT3, baked */
        REC(26, 0x18);
        u8 *slot = SLOT(r[0x16]);
        semi = r[0x16] >> 5;
        uv(p, 0x0C, r, 0x10, slot);
        uv(p, 0x18, r, 0x12, slot);
        uv(p, 0x24, r, 0x14, slot);
        CLUT(0x0E, r[0x17]);
        TPAGE(p, 0x1A, slot, semi);
        W32(p, 4) = W32(r, 0xC);
        W32(p, 0x10) = W32(r, 8);
        W32(p, 0x1C) = W32(r, 4);
        SetPolyGT3(p);
        if (semi)
            SetSemiTrans(p, 1);
        p += 0x28;
    }
    EACH(27) {                                                /* GT4, baked */
        REC(27, 0x20);
        u8 *slot = SLOT(r[0x1C]);
        semi = r[0x1C] >> 5;
        uv(p, 0x0C, r, 0x14, slot);
        uv(p, 0x18, r, 0x1A, slot);
        uv(p, 0x24, r, 0x16, slot);
        uv(p, 0x30, r, 0x18, slot);
        CLUT(0x0E, r[0x1D]);
        TPAGE(p, 0x1A, slot, semi);
        W32(p, 4) = W32(r, 4);
        W32(p, 0x10) = W32(r, 0x10);
        W32(p, 0x1C) = W32(r, 8);
        W32(p, 0x28) = W32(r, 0xC);
        SetPolyGT4(p);
        if (semi)
            SetSemiTrans(p, 1);
        p += 0x34;
    }
    EACH(28) {                                                /* G3 + GT3, baked (two packets, not merged) */
        REC(28, 0x18);
        u8 *slot = SLOT(r[0x16]), *t = p + 0x1C;
        semi = r[0x16] >> 5;
        uv(t, 0x0C, r, 0x10, slot);
        uv(t, 0x18, r, 0x12, slot);
        uv(t, 0x24, r, 0x14, slot);
        H16(t, 0x0E) = H16(slot, 0x14) + r[0x17] * 0x40;
        TPAGE(t, 0x1A, slot, semi);
        W32(p, 4) = W32(r, 0xC);
        W32(p, 0xC) = W32(r, 8);
        W32(p, 0x14) = W32(r, 4);
        W32(t, 4) = W32(r, 0xC);
        W32(t, 0x10) = W32(r, 8);
        W32(t, 0x1C) = W32(r, 4);
        SetPolyG3(p);
        SetPolyGT3(t);
        if (semi)
            SetSemiTrans(t, 1);
        AddPrim(p, t);
        p += 0x44;
    }
    EACH(29) {                                                /* G4 + GT4, baked */
        REC(29, 0x20);
        u8 *slot = SLOT(r[0x1C]), *t = p + 0x24;
        semi = r[0x1C] >> 5;
        uv(t, 0x0C, r, 0x14, slot);
        uv(t, 0x18, r, 0x1A, slot);
        uv(t, 0x24, r, 0x16, slot);
        uv(t, 0x30, r, 0x18, slot);
        H16(t, 0x0E) = H16(slot, 0x14) + r[0x1D] * 0x40;
        TPAGE(t, 0x1A, slot, semi);
        W32(p, 4) = W32(r, 4);
        W32(p, 0xC) = W32(r, 0x10);
        W32(p, 0x14) = W32(r, 8);
        W32(p, 0x1C) = W32(r, 0xC);
        W32(t, 4) = W32(r, 4);
        W32(t, 0x10) = W32(r, 0x10);
        W32(t, 0x1C) = W32(r, 8);
        W32(t, 0x28) = W32(r, 0xC);
        SetPolyG4(p);
        SetPolyGT4(t);
        if (semi)
            SetSemiTrans(t, 1);
        AddPrim(p, t);
        p += 0x58;
    }
    EACH(30) {                                                /* tpage + G3, baked, semi-transparent */
        REC(30, 0x10);
        W32(p, 0xC) = W32(r, 0xC);
        W32(p, 0x14) = W32(r, 8);
        W32(p, 0x1C) = W32(r, 4);
        SetDrawTPage(p, 1, 1, GetTPage(0, r[7] - 1, 0, 0));
        SetPolyG3(p + 8);
        SetSemiTrans(p + 8, 1);
        AddPrim(p, p + 8);
        p += 0x24;
    }
    EACH(31) {                                                /* tpage + G4, baked, semi-transparent */
        REC(31, 0x14);
        W32(p, 0xC) = W32(r, 4);
        W32(p, 0x14) = W32(r, 0x10);
        W32(p, 0x1C) = W32(r, 8);
        W32(p, 0x24) = W32(r, 0xC);
        SetDrawTPage(p, 1, 1, GetTPage(0, r[7] - 1, 0, 0));
        SetPolyG4(p + 8);
        SetSemiTrans(p + 8, 1);
        AddPrim(p, p + 8);
        p += 0x2C;
    }
    return p;
}
