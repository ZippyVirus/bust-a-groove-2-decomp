/*
 * mesh_packets.c -- Mesh_BuildPackets 8001FF34..80021D5C: writes a type-1 mesh's GPU packets, once per display
 * buffer, when a model is loaded (Model_BuildPackets 8002254C calls it for node types 1 and 2).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-23 and proven against the
 * untouched retail bytes by tools/test_mesh_packets_decomp.py (random meshes).
 * Readable representation; not built into the disc.
 * Every textured packet takes its texture slot and palette row from the record; a colour is copied as four bytes.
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

typedef struct { u8 r, g, b, code; } COLOR;
typedef struct { s16 x, y; } XY;
typedef struct { u8 u, v; } UV;
typedef struct { u32 tag, code; } DR_TPAGE;
typedef struct { u32 tag; COLOR c0; XY xy0, xy1, xy2; } POLY_F3;
typedef struct { u32 tag; COLOR c0; XY xy0, xy1, xy2, xy3; } POLY_F4;
typedef struct { u32 tag; COLOR c0; XY xy0; UV uv0; u16 clut; XY xy1; UV uv1; u16 tpage; XY xy2; UV uv2; u16 pad; } POLY_FT3;
typedef struct { u32 tag; COLOR c0; XY xy0; UV uv0; u16 clut; XY xy1; UV uv1; u16 tpage; XY xy2; UV uv2; u16 pad2; XY xy3; UV uv3; u16 pad3; } POLY_FT4;
typedef struct { u32 tag; COLOR c0; XY xy0; COLOR c1; XY xy1; COLOR c2; XY xy2; } POLY_G3;
typedef struct { u32 tag; COLOR c0; XY xy0; COLOR c1; XY xy1; COLOR c2; XY xy2; COLOR c3; XY xy3; } POLY_G4;
typedef struct { u32 tag; COLOR c0; XY xy0; UV uv0; u16 clut; COLOR c1; XY xy1; UV uv1; u16 tpage; COLOR c2; XY xy2; UV uv2; u16 pad; } POLY_GT3;
typedef struct { u32 tag; COLOR c0; XY xy0; UV uv0; u16 clut; COLOR c1; XY xy1; UV uv1; u16 tpage; COLOR c2; XY xy2; UV uv2; u16 pad2;
                 COLOR c3; XY xy3; UV uv3; u16 pad3; } POLY_GT4;

/* the end of a textured record: texture slot in the low 5 bits, 1 + blend mode (0: opaque) in the high 3; palette row */
#define TEXTURE u8 flags, row

typedef struct { u8 points[8]; UV uv[3]; TEXTURE; } Rec2;                                                                /* 0x10 */
typedef struct { u8 points[6]; UV uv[4]; TEXTURE; } Rec3;                                                                /* 0x10 */
typedef struct { u8 points[12]; UV uv[3]; TEXTURE; } Rec4;                                                               /* 0x14 */
typedef struct { u8 points[12]; UV uv[4]; TEXTURE; u8 pad[2]; } Rec5;                                                    /* 0x18 */
typedef struct { u8 points[16]; UV uv[3]; TEXTURE; } Rec8;                                                               /* 0x18 */
typedef struct { u8 points[20]; UV uv[4]; TEXTURE; u8 pad[2]; } Rec9;                                                    /* 0x20 */
typedef struct { u32 points; COLOR c0; UV uv[3]; TEXTURE; } Rec10;                                                       /* 0x10 */
typedef struct { u32 points; COLOR c0; UV uv[4]; TEXTURE; u8 pad[2]; } Rec11;                                            /* 0x14 */
typedef struct { u8 points[12]; UV uv[3]; TEXTURE; } Rec12;                                                              /* 0x14 */
typedef struct { u8 points[12]; UV uv[4]; TEXTURE; u8 pad[2]; } Rec13;                                                   /* 0x18 */
typedef struct { u8 points[8]; UV uv[3]; TEXTURE; } Rec14;                                                               /* 0x10 */
typedef struct { u8 points[8]; UV uv[4]; TEXTURE; u8 pad[2]; } Rec15;                                                    /* 0x14 */
typedef struct { u32 points; COLOR c0; } Rec16;                                                                          /* 0x8 */
typedef struct { u16 points[3]; u16 blend; } Rec18;                                                                      /* 0x8 */
typedef struct { u16 points[5]; u16 blend; } Rec20;                                                                      /* 0xc */
typedef struct { u32 points[3]; u32 blend; } Rec21;                                                                      /* 0x10 */
typedef struct { u32 points; COLOR c[3]; } Rec24;                                                                        /* 0x10 */
typedef struct { u32 points; COLOR c[4]; } Rec25;                                                                        /* 0x14 */
typedef struct { u32 points; COLOR c[3]; UV uv[3]; TEXTURE; } Rec26;                                                     /* 0x18 */
typedef struct { u32 points; COLOR c[4]; UV uv[4]; TEXTURE; u8 pad[2]; } Rec27;                                          /* 0x20 */

typedef struct {
    u8 unk_00[0x14];
    void *list[38];                     /* +14 the records of each type */
    s16 count[32];                      /* +AC */
} Mesh;

typedef struct {                        /* a texture slot, as in font_text.c */
    u8 unk_00[0x0E];
    u8 u, v;                            /* +0E */
    u8 unk_10[4];
    u16 clut, tpage;                    /* +14 */
    u8 unk_18[0x18];
} TimSprite;                            /* 0x30 */

void SetPolyF3(void *p);                                        /* 8004ADCC */
void SetPolyFT3(void *p);                                       /* 8004ADEC */
void SetPolyG3(void *p);                                        /* 8004AE0C */
void SetPolyGT3(void *p);                                       /* 8004AE2C */
void SetPolyF4(void *p);                                        /* 8004AE4C */
void SetPolyFT4(void *p);                                       /* 8004AE6C */
void SetPolyG4(void *p);                                        /* 8004AE8C */
void SetPolyGT4(void *p);                                       /* 8004AEAC */
void SetSemiTrans(void *p, int on);                             /* 8004AD9C */
void AddPrim(void *ot, void *p);                                  /* 8004AD5C */
u32  GetTPage(int tp, int abr, int x, int y);                 /* 8004ACFC */
void SetDrawTPage(void *p, int dfe, int dtd, int tpage);        /* 8004AF6C */
void Memcpy_Fast(void *dst, const void *src, u32 n);                    /* 8001F038 */

#define EACH(k)      for (i = 0; i < mesh->count[k]; i++)
#define REC(type, k) type *rec = &((type *)mesh->list[k])[i]
#define SLOT         ((TimSprite *)((rec->flags & 0x1F) * sizeof(TimSprite) + (u32)tex))

#define SET_UV(to, from) (to).u = (from).u + slot->u; (to).v = (from).v + slot->v
#define SET_PAGE(pk)                                                                   \
    (pk)->clut = slot->clut + rec->row * 0x40;      /* a palette row is 64 further */   \
    if (semi != 0)                                                                     \
        (pk)->tpage = slot->tpage | (semi - 1) << 5;                                    \
    else                                                                               \
        (pk)->tpage = slot->tpage

u8 *Mesh_BuildPackets(Mesh *mesh, TimSprite *tex, u8 *p)
{
    int i;

    EACH(0) {
        SetPolyF3(p);
        p += sizeof(POLY_F3);
    }
    EACH(6) {
        SetPolyG3(p);
        p += sizeof(POLY_G3);
    }
    EACH(2) {
        REC(Rec2, 2);
        TimSprite *slot;
        int semi;
        POLY_FT3 *pk = (POLY_FT3 *)p;

        SetPolyFT3(pk);
        semi = rec->flags >> 5;
        if (semi != 0)
            SetSemiTrans(pk, 1);
        slot = SLOT;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[1]);
        SET_UV(pk->uv2, rec->uv[2]);
        SET_PAGE(pk);
        p = (u8 *)(pk + 1);
    }
    EACH(4) {
        REC(Rec4, 4);
        TimSprite *slot;
        int semi;
        POLY_GT3 *pk = (POLY_GT3 *)p;

        SetPolyGT3(pk);
        semi = rec->flags >> 5;
        if (semi != 0)
            SetSemiTrans(pk, 1);
        slot = SLOT;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[1]);
        SET_UV(pk->uv2, rec->uv[2]);
        SET_PAGE(pk);
        p = (u8 *)(pk + 1);
    }
    EACH(8) {
        REC(Rec8, 8);
        TimSprite *slot;
        int semi;
        POLY_G3 *under = (POLY_G3 *)p;
        POLY_GT3 *pk = (POLY_GT3 *)(under + 1);

        SetPolyG3(under);
        SetPolyGT3(pk);
        semi = rec->flags >> 5;
        if (semi != 0)
            SetSemiTrans(pk, 1);
        slot = SLOT;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[1]);
        SET_UV(pk->uv2, rec->uv[2]);
        SET_PAGE(pk);
        Memcpy_Fast(pk, &pk->c0, 0x24);
        ((u8 *)under)[3] = 0x0F;
        p += 0x40;
    }
    EACH(1) {
        SetPolyF4(p);
        p += sizeof(POLY_F4);
    }
    EACH(7) {
        SetPolyG4(p);
        p += sizeof(POLY_G4);
    }
    EACH(3) {
        REC(Rec3, 3);
        TimSprite *slot;
        int semi;
        POLY_FT4 *pk = (POLY_FT4 *)p;

        SetPolyFT4(pk);
        semi = rec->flags >> 5;
        if (semi != 0)
            SetSemiTrans(pk, 1);
        slot = SLOT;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[3]);
        SET_UV(pk->uv2, rec->uv[1]);
        SET_UV(pk->uv3, rec->uv[2]);
        SET_PAGE(pk);
        p = (u8 *)(pk + 1);
    }
    EACH(5) {
        REC(Rec5, 5);
        TimSprite *slot;
        int semi;
        POLY_GT4 *pk = (POLY_GT4 *)p;

        SetPolyGT4(pk);
        semi = rec->flags >> 5;
        if (semi != 0)
            SetSemiTrans(pk, 1);
        slot = SLOT;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[3]);
        SET_UV(pk->uv2, rec->uv[1]);
        SET_UV(pk->uv3, rec->uv[2]);
        SET_PAGE(pk);
        p = (u8 *)(pk + 1);
    }
    EACH(9) {
        POLY_G4 *under = (POLY_G4 *)p;
        POLY_GT4 *pk = (POLY_GT4 *)(under + 1);
        REC(Rec9, 9);
        TimSprite *slot;
        int semi;

        SetPolyG4(under);
        SetPolyGT4(pk);
        semi = rec->flags >> 5;
        if (semi != 0)
            SetSemiTrans(pk, 1);
        slot = SLOT;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[3]);
        SET_UV(pk->uv2, rec->uv[1]);
        SET_UV(pk->uv3, rec->uv[2]);
        SET_PAGE(pk);
        AddPrim(under, pk);
        p = (u8 *)(pk + 1);
    }
    EACH(10) {
        REC(Rec10, 10);
        TimSprite *slot;
        int semi;
        POLY_FT3 *pk = (POLY_FT3 *)p;

        slot = SLOT;
        semi = rec->flags >> 5;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[1]);
        SET_UV(pk->uv2, rec->uv[2]);
        SET_PAGE(pk);
        pk->c0  = rec->c0;
        SetPolyFT3(pk);
        if (semi != 0)
            SetSemiTrans(pk, 1);
        p = (u8 *)(pk + 1);
    }
    EACH(11) {
        REC(Rec11, 11);
        TimSprite *slot;
        int semi;
        POLY_FT4 *pk = (POLY_FT4 *)p;

        slot = SLOT;
        semi = rec->flags >> 5;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[3]);
        SET_UV(pk->uv2, rec->uv[1]);
        SET_UV(pk->uv3, rec->uv[2]);
        SET_PAGE(pk);
        pk->c0  = rec->c0;
        SetPolyFT4(pk);
        if (semi != 0)
            SetSemiTrans(pk, 1);
        p = (u8 *)(pk + 1);
    }
    EACH(12) {
        REC(Rec12, 12);
        TimSprite *slot;
        int semi;
        POLY_G3 *under = (POLY_G3 *)p;
        POLY_FT3 *pk = (POLY_FT3 *)(under + 1);

        SetPolyG3(under);
        SetPolyFT3(pk);
        semi = rec->flags >> 5;
        if (semi != 0)
            SetSemiTrans(pk, 1);
        slot = SLOT;
        pk->c0.r = pk->c0.g = pk->c0.b = 0x80;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[1]);
        SET_UV(pk->uv2, rec->uv[2]);
        SET_PAGE(pk);
        AddPrim(under, pk);
        p = (u8 *)(pk + 1);
    }
    EACH(13) {
        REC(Rec13, 13);
        TimSprite *slot;
        int semi;
        POLY_G4 *under = (POLY_G4 *)p;
        POLY_FT4 *pk = (POLY_FT4 *)(under + 1);

        SetPolyG4(under);
        SetPolyFT4(pk);
        semi = rec->flags >> 5;
        if (semi != 0)
            SetSemiTrans(pk, 1);
        slot = SLOT;
        pk->c0.r = pk->c0.g = pk->c0.b = 0x80;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[3]);
        SET_UV(pk->uv2, rec->uv[1]);
        SET_UV(pk->uv3, rec->uv[2]);
        SET_PAGE(pk);
        AddPrim(under, pk);
        p = (u8 *)(pk + 1);
    }
    EACH(14) {
        POLY_F3 *under = (POLY_F3 *)p;
        POLY_FT3 *pk = (POLY_FT3 *)(under + 1);
        REC(Rec14, 14);
        TimSprite *slot;
        int semi;

        SetPolyF3(under);
        SetPolyFT3(pk);
        semi = rec->flags >> 5;
        if (semi != 0)
            SetSemiTrans(pk, 1);
        slot = SLOT;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[1]);
        SET_UV(pk->uv2, rec->uv[2]);
        SET_PAGE(pk);
        AddPrim(under, pk);
        p = (u8 *)(pk + 1);
    }
    EACH(15) {
        REC(Rec15, 15);
        TimSprite *slot;
        int semi;
        POLY_F4 *under = (POLY_F4 *)p;
        POLY_FT4 *pk = (POLY_FT4 *)(under + 1);

        SetPolyF4(under);
        SetPolyFT4(pk);
        semi = rec->flags >> 5;
        if (semi != 0)
            SetSemiTrans(pk, 1);
        slot = SLOT;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[3]);
        SET_UV(pk->uv2, rec->uv[1]);
        SET_UV(pk->uv3, rec->uv[2]);
        SET_PAGE(pk);
        AddPrim(under, pk);
        p = (u8 *)(pk + 1);
    }
    EACH(16) {
        REC(Rec16, 16);
        POLY_F3 *pk = (POLY_F3 *)p;

        pk->c0  = rec->c0;
        SetPolyF3(pk);
        p = (u8 *)(pk + 1);
    }
    EACH(17) {
        REC(Rec16, 17);
        POLY_F4 *pk = (POLY_F4 *)p;

        pk->c0  = rec->c0;
        SetPolyF4(pk);
        p = (u8 *)(pk + 1);
    }
    EACH(18) {
        REC(Rec18, 18);
        DR_TPAGE *mode;
        POLY_F3 *pk;

        mode = (DR_TPAGE *)p;
        pk = (POLY_F3 *)(mode + 1);
        p = (u8 *)(pk + 1);
        SetDrawTPage(mode, 1, 1, GetTPage(0, rec->blend - 1, 0, 0));
        SetPolyF3(pk);
        SetSemiTrans(pk, 1);
        AddPrim(mode, pk);
    }
    EACH(19) {
        REC(Rec18, 19);
        DR_TPAGE *mode;
        POLY_F4 *pk;

        mode = (DR_TPAGE *)p;
        pk = (POLY_F4 *)(mode + 1);
        p = (u8 *)(pk + 1);
        SetDrawTPage(mode, 1, 1, GetTPage(0, rec->blend - 1, 0, 0));
        SetPolyF4(pk);
        SetSemiTrans(pk, 1);
        AddPrim(mode, pk);
    }
    EACH(20) {
        REC(Rec20, 20);
        DR_TPAGE *mode;
        POLY_G3 *pk;

        mode = (DR_TPAGE *)p;
        pk = (POLY_G3 *)(mode + 1);
        p = (u8 *)(pk + 1);
        SetDrawTPage(mode, 1, 1, GetTPage(0, rec->blend - 1, 0, 0));
        SetPolyG3(pk);
        SetSemiTrans(pk, 1);
        AddPrim(mode, pk);
    }
    EACH(21) {
        REC(Rec21, 21);
        DR_TPAGE *mode;
        POLY_G4 *pk;

        mode = (DR_TPAGE *)p;
        pk = (POLY_G4 *)(mode + 1);
        p = (u8 *)(pk + 1);
        SetDrawTPage(mode, 1, 1, GetTPage(0, rec->blend - 1, 0, 0));
        SetPolyG4(pk);
        SetSemiTrans(pk, 1);
        AddPrim(mode, pk);
    }
    EACH(22) {
        REC(Rec16, 22);
        DR_TPAGE *mode;
        POLY_F3 *pk;

        mode = (DR_TPAGE *)p;
        pk = (POLY_F3 *)(mode + 1);
        p = (u8 *)(pk + 1);
        pk->c0 = rec->c0;
        SetDrawTPage(mode, 1, 1, GetTPage(0, rec->c0.code - 1, 0, 0));
        SetPolyF3(pk);
        SetSemiTrans(pk, 1);
        AddPrim(mode, pk);
    }
    EACH(23) {
        REC(Rec16, 23);
        DR_TPAGE *mode;
        POLY_F4 *pk;

        mode = (DR_TPAGE *)p;
        pk = (POLY_F4 *)(mode + 1);
        p = (u8 *)(pk + 1);
        pk->c0 = rec->c0;
        SetDrawTPage(mode, 1, 1, GetTPage(0, rec->c0.code - 1, 0, 0));
        SetPolyF4(pk);
        SetSemiTrans(pk, 1);
        AddPrim(mode, pk);
    }
    EACH(24) {
        REC(Rec24, 24);
        POLY_G3 *pk = (POLY_G3 *)p;

        pk->c0  = rec->c[2];
        pk->c1  = rec->c[1];
        pk->c2  = rec->c[0];
        SetPolyG3(pk);
        p = (u8 *)(pk + 1);
    }
    EACH(25) {
        REC(Rec25, 25);
        POLY_G4 *pk = (POLY_G4 *)p;

        pk->c0  = rec->c[0];
        pk->c1  = rec->c[3];
        pk->c2  = rec->c[1];
        pk->c3  = rec->c[2];
        SetPolyG4(pk);
        p = (u8 *)(pk + 1);
    }
    EACH(26) {
        REC(Rec26, 26);
        TimSprite *slot;
        int semi;
        POLY_GT3 *pk = (POLY_GT3 *)p;

        slot = SLOT;
        semi = rec->flags >> 5;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[1]);
        SET_UV(pk->uv2, rec->uv[2]);
        SET_PAGE(pk);
        pk->c0  = rec->c[2];
        pk->c1  = rec->c[1];
        pk->c2  = rec->c[0];
        SetPolyGT3(pk);
        if (semi != 0)
            SetSemiTrans(pk, 1);
        p = (u8 *)(pk + 1);
    }
    EACH(27) {
        REC(Rec27, 27);
        TimSprite *slot;
        int semi;
        POLY_GT4 *pk = (POLY_GT4 *)p;

        slot = SLOT;
        semi = rec->flags >> 5;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[3]);
        SET_UV(pk->uv2, rec->uv[1]);
        SET_UV(pk->uv3, rec->uv[2]);
        SET_PAGE(pk);
        pk->c0  = rec->c[0];
        pk->c1  = rec->c[3];
        pk->c2  = rec->c[1];
        pk->c3  = rec->c[2];
        SetPolyGT4(pk);
        if (semi != 0)
            SetSemiTrans(pk, 1);
        p = (u8 *)(pk + 1);
    }
    EACH(28) {
        REC(Rec26, 28);
        TimSprite *slot;
        int semi;
        POLY_G3 *under = (POLY_G3 *)p;
        POLY_GT3 *pk = (POLY_GT3 *)(under + 1);

        slot = SLOT;
        semi = rec->flags >> 5;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[1]);
        SET_UV(pk->uv2, rec->uv[2]);
        SET_PAGE(pk);
        under->c0  = rec->c[2];
        under->c1  = rec->c[1];
        under->c2  = rec->c[0];
        pk->c0  = rec->c[2];
        pk->c1  = rec->c[1];
        pk->c2  = rec->c[0];
        SetPolyG3(under);
        SetPolyGT3(pk);
        if (semi != 0)
            SetSemiTrans(pk, 1);
        AddPrim(under, pk);
        p = (u8 *)(pk + 1);
    }
    EACH(29) {
        REC(Rec27, 29);
        TimSprite *slot;
        int semi;
        POLY_G4 *under = (POLY_G4 *)p;
        POLY_GT4 *pk = (POLY_GT4 *)(under + 1);

        slot = SLOT;
        semi = rec->flags >> 5;
        SET_UV(pk->uv0, rec->uv[0]);
        SET_UV(pk->uv1, rec->uv[3]);
        SET_UV(pk->uv2, rec->uv[1]);
        SET_UV(pk->uv3, rec->uv[2]);
        SET_PAGE(pk);
        under->c0  = rec->c[0];
        under->c1  = rec->c[3];
        under->c2  = rec->c[1];
        under->c3  = rec->c[2];
        pk->c0  = rec->c[0];
        pk->c1  = rec->c[3];
        pk->c2  = rec->c[1];
        pk->c3  = rec->c[2];
        SetPolyG4(under);
        SetPolyGT4(pk);
        if (semi != 0)
            SetSemiTrans(pk, 1);
        AddPrim(under, pk);
        p = (u8 *)(pk + 1);
    }
    EACH(30) {
        REC(Rec24, 30);
        DR_TPAGE *mode;
        POLY_G3 *pk;

        mode = (DR_TPAGE *)p;
        pk = (POLY_G3 *)(mode + 1);
        p = (u8 *)(pk + 1);
        pk->c0 = rec->c[2];
        pk->c1 = rec->c[1];
        pk->c2 = rec->c[0];
        SetDrawTPage(mode, 1, 1, GetTPage(0, rec->c[0].code - 1, 0, 0));
        SetPolyG3(pk);
        SetSemiTrans(pk, 1);
        AddPrim(mode, pk);
    }
    EACH(31) {
        REC(Rec25, 31);
        DR_TPAGE *mode;
        POLY_G4 *pk;

        mode = (DR_TPAGE *)p;
        pk = (POLY_G4 *)(mode + 1);
        p = (u8 *)(pk + 1);
        pk->c0 = rec->c[0];
        pk->c1 = rec->c[3];
        pk->c2 = rec->c[1];
        pk->c3 = rec->c[2];
        SetDrawTPage(mode, 1, 1, GetTPage(0, rec->c[0].code - 1, 0, 0));
        SetPolyG4(pk);
        SetSemiTrans(pk, 1);
        AddPrim(mode, pk);
    }
    return p;
}
