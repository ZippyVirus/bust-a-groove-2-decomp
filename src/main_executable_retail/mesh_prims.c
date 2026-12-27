/*
 * mesh_prims.c -- the mesh primitive renderers of the Main Executable (USA 80036230..8003811C), the routines Mesh_Draw
 * 80029588 (mesh_draw.c) calls once per primitive type. DECOMPILED 2026-11-27 from the retail listing, every
 * instruction; proven equal to the untouched retail bytes by tools/main_exe_diff.py (units in
 * tools/main_exe_units/mesh_prims.py, randomized states, the GTE on tools/gte_model.py). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv. Types 11 (80036E44) and 27 (80037D1C), the
 * two that waited after NCLIP, are in mesh_draw.c; the other 30 are here.
 *
 * Interface (hand-written, not compiled C): a0 count (Mesh_Draw passes the s16 mesh->count[type], sign-extended),
 * a1 the packet cursor, a2 the type's primitive records, a3 the screen xy table (Mesh_Draw: the scratchpad 1F800000),
 * stack sp+0x10 z (1F800200 or Mesh_Draw's frame), sp+0x14 lit (the object's lit colours + this mesh's normal base),
 * sp+0x18 the ordering table (g_OrderingTable - 0x60 entries). Returns the packet cursor past `count` packets.
 * Per primitive: SXY0..2 <- xy[a], xy[b], xy[c]; NCLIP; drop it when MAC0 <= 0 (back face or degenerate); else
 * store the screen xy (and the lit colours) into the prebuilt double-buffered packet and link it into the ordering
 * table at (z[i] + z[j]) >> 3, (i, j) = (a, b) for triangles, (a, c) for quads. The cursor advances for dropped
 * primitives too. No screen, depth or near-plane test; UVs, CLUT, tpage and baked colours are never touched (the
 * packet builder 8001FF34 wrote them once).
 * Record word 0 packs the vertex indices: bits 8-15 a, 16-23 b, 24-31 c (the NCLIP triangle), 0-7 d (a quad's
 * fourth). Lit types: each following record word holds two 16-bit normal indices (low, high) into lit[].
 *
 * Quirks kept: the first colour of a packet is stored with swl (3 bytes: the GPU command byte at +3 stays), every
 * other colour as a whole word (its high byte lands in the packet's pad byte); the OT link is a 3-byte swl too (the
 * tag's length byte stays) and the OT entry gets the packet address & 0xFFFFFF; `count` is compared for equality
 * (a negative count would run about 2^32 times; Mesh_Draw never passes one); the sum of the two depths is unsigned.
 * Not observable, so not kept: which registers they use, the record words and depths read before the NCLIP test,
 * and the callee-saved s0 / s1 parked in the CALLER's argument slots sp+0 / sp+4 (types 0 and 18: s0 at sp+8).
 *
 * Names: MeshPrim_Type<N> after the primitive type N (the mesh's prims[N] / count[N], Confirmed by Mesh_Draw's
 * calls); the GPU packet kinds in the comments (F3, GT4, DR_MODE + ...) are Likely (packet sizes and the colour /
 * xy slots they write match the libgpu layouts).
 */
#include "gte_asm.h"

typedef unsigned char u8;
typedef int s32;
typedef unsigned int u32;

#define WORD(p, off)    (*(const u32 *)((const u8 *)(p) + (off)))
#define SET(off, v)     (*(u32 *)(pkt + (off)) = (v))
/* byte offsets of the four vertices into the 4-byte xy / z tables */
#define VA(w)           ((w) >> 6 & 0x3FC)
#define VB(w)           ((w) >> 14 & 0x3FC)
#define VC(w)           ((w) >> 22 & 0x3FC)
#define VD(w)           ((w) << 2 & 0x3FC)
/* lit[] by the low / high 16-bit normal index of a record word */
#define LIT0(w)         WORD(lit, (w) << 2 & 0x3FFFC)
#define LIT1(w)         WORD(lit, (w) >> 14 & 0x3FFFC)
#define REC(n)          WORD(prim, 4 * (n))           /* record word n */
#define XYD             WORD(xy, VD(w))               /* the quad's fourth screen xy */

/* sw (v << 8) with swl at p + 2: the low 24 bits of v into p[0..2], p[3] kept */
static inline void put24(u8 *p, u32 v)
{
    p[0] = v;
    p[1] = v >> 8;
    p[2] = v >> 16;
}

/* SXY0..2 <- xy[a], xy[b], xy[c]; NCLIP; MAC0 */
static inline s32 MeshPrim_Nclip(const u8 *xy, u32 w)
{
    gte_lwc2(12, xy + VA(w));
    gte_lwc2(13, xy + VB(w));
    gte_lwc2(14, xy + VC(w));
    gte_cmd(GTE_NCLIP);
    return (s32)gte_mfc2(24);
}

/* the three projected vertices into the packet */
#define SXY(o0, o1, o2) do { gte_swc2(12, pkt + (o0)); gte_swc2(13, pkt + (o1)); gte_swc2(14, pkt + (o2)); } while (0)

/* link: `tag` (the packet's first tag, or its second packet's for the two-packet and draw-mode types) takes the
 * entry's old head, the entry the packet; slot = (z[i] + z[j]) >> 3 */
static inline void MeshPrim_Link(u8 *tag, u8 *pkt, u32 *ot, const u8 *z, u32 i, u32 j)
{
    u32 *slot = (u32 *)((u8 *)ot + ((WORD(z, i) + WORD(z, j)) >> 3 << 2));

    put24(tag, *slot);
    *slot = (u32)pkt & 0xFFFFFF;
}
#define LINK_TRI(tag_off)  MeshPrim_Link(pkt + (tag_off), pkt, ot, z, VA(w), VB(w))
#define LINK_QUAD(tag_off) MeshPrim_Link(pkt + (tag_off), pkt, ot, z, VA(w), VC(w))

#define MESHPRIM_ARGS int count, u8 *pkt, const u8 *prim, const u8 *xy, const u8 *z, const u8 *lit, u32 *ot
/* the loop all 30 share: `count` records of `prim_size`, packets of `pkt_size`, the body for a front face */
#define MESHPRIM_LOOP(prim_size, pkt_size, ...)                                                                   \
    int k = 0;                                                                                                    \
                                                                                                                  \
    if (count == 0)                                                                                               \
        return pkt;                                                                                               \
    do {                                                                                                          \
        u32 w = REC(0);                                                                                           \
                                                                                                                  \
        k++;                                                                                                      \
        if (MeshPrim_Nclip(xy, w) > 0) {                                                                          \
            __VA_ARGS__                                                                                           \
        }                                                                                                         \
        prim += (prim_size);                                                                                      \
        pkt += (pkt_size);                                                                                        \
    } while (k != count);                                                                                         \
    return pkt

/* ---- lit types (0-9): colours from lit[] ------------------------------------------------------------------------ */

/* 80036230 type 0: F3 (0x14). Record { idx, normals n0 } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 73 words, 68 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type0(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x08, 0x14,
        SXY(0x08, 0x0C, 0x10);
        put24(pkt + 0x04, LIT0(REC(1)));
        LINK_TRI(0);
    );
}

/* 80036778 type 1: F4 (0x18). Record { idx, n0 }; a, b, c -> xy3, xy2, xy0; d -> xy1 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 79 words, 64 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type1(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x08, 0x18,
        SET(0x0C, XYD);
        SXY(0x14, 0x10, 0x08);
        put24(pkt + 0x04, LIT0(REC(1)));
        LINK_QUAD(0);
    );
}

/* 80036424 type 2: FT3 (0x20). Record { idx, n0, uv... } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 73 words, 64 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type2(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x10, 0x20,
        SXY(0x08, 0x10, 0x18);
        put24(pkt + 0x04, LIT0(REC(1)));
        LINK_TRI(0);
    );
}

/* 800369B0 type 3: FT4 (0x28). Record { idx, n0, uv... } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 79 words, 64 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type3(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x10, 0x28,
        SXY(0x20, 0x18, 0x08);
        put24(pkt + 0x04, LIT0(REC(1)));
        SET(0x10, XYD);
        LINK_QUAD(0);
    );
}

/* 80036508 type 4: GT3 (0x28). Record { idx, n0 | n1, n2, uv... } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 86 words, 72 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type4(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x14, 0x28,
        u32 r1 = REC(1);
        SXY(0x08, 0x14, 0x20);
        put24(pkt + 0x04, LIT0(r1));
        SET(0x10, LIT1(r1));
        SET(0x1C, LIT0(REC(2)));
        LINK_TRI(0);
    );
}

/* 80036AAC type 5: GT4 (0x34). Record { idx, n0 | n1, n2 | n3, uv... } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 98 words, 76 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type5(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x18, 0x34,
        u32 r1 = REC(1), r2 = REC(2);
        SXY(0x2C, 0x20, 0x08);
        put24(pkt + 0x04, LIT0(r1));
        SET(0x1C, LIT1(r1));
        SET(0x28, LIT0(r2));
        SET(0x10, LIT1(r2));
        SET(0x14, XYD);
        LINK_QUAD(0);
    );
}

/* 80036310 type 6: G3 (0x1C). Record { idx, n0 | n1, n2 } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 86 words, 68 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type6(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x0C, 0x1C,
        u32 r1 = REC(1);
        SXY(0x08, 0x10, 0x18);
        put24(pkt + 0x04, LIT0(r1));
        SET(0x0C, LIT1(r1));
        SET(0x14, LIT0(REC(2)));
        LINK_TRI(0);
    );
}

/* 80036874 type 7: G4 (0x24). Record { idx, n0 | n1, n2 | n3 } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 98 words, 76 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type7(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x0C, 0x24,
        u32 r1 = REC(1), r2 = REC(2);
        SXY(0x20, 0x18, 0x08);
        put24(pkt + 0x04, LIT0(r1));
        SET(0x14, LIT1(r1));
        SET(0x1C, LIT0(r2));
        SET(0x0C, LIT1(r2));
        SET(0x10, XYD);
        LINK_QUAD(0);
    );
}

/* 80036618 type 8: G3 merged with a GT3 four bytes down (one 15-word packet, 0x40; the decal's base and its
 * texture). Record { idx, n0 | n1, n2 | n3, n4 | n5, uv... } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 116 words, 112 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type8(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x18, 0x40,
        u32 r1 = REC(1), r2 = REC(2), r3 = REC(3);
        SXY(0x08, 0x10, 0x18);                                  /* G3 */
        put24(pkt + 0x04, LIT0(r1));
        SET(0x0C, LIT1(r1));
        SET(0x14, LIT0(r2));
        put24(pkt + 0x1C, LIT1(r2));                            /* GT3 colour 0 (its command byte kept) */
        SXY(0x20, 0x2C, 0x38);
        SET(0x28, LIT0(r3));
        SET(0x34, LIT1(r3));
        LINK_TRI(0);
    );
}

/* 80036BE8 type 9: G4 + GT4 (two packets, 0x58; the second's tag at +0x24). Record { idx, n0 | n1, n2 | n3,
 * n4 | n5, n6 | n7, uv... } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 136 words, 120 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type9(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x20, 0x58,
        u32 r1 = REC(1), r2 = REC(2), r3 = REC(3), r4 = REC(4), d = XYD;
        SXY(0x20, 0x18, 0x08);                                  /* G4 */
        put24(pkt + 0x04, LIT0(r1));
        SET(0x14, LIT1(r1));
        SET(0x1C, LIT0(r2));
        SET(0x0C, LIT1(r2));
        SET(0x10, d);
        SXY(0x50, 0x44, 0x2C);                                  /* GT4 */
        put24(pkt + 0x28, LIT0(r3));
        SET(0x40, LIT1(r3));
        SET(0x4C, LIT0(r4));
        SET(0x34, LIT1(r4));
        SET(0x38, d);
        LINK_QUAD(0x24);
    );
}

/* ---- baked-colour types (10, 16, 17, 22-31: no lit[]) and the decal pairs 12-15 ---------------------------------- */

/* 80036D90 type 10: FT3 (0x20), baked colour */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 59 words, 56 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type10(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x10, 0x20,
        SXY(0x08, 0x10, 0x18);
        LINK_TRI(0);
    );
}

/* 80036F20 type 12: G3 + FT3 (0x3C; second tag +0x1C), lit base. Record { idx, n0 | n1, n2, uv... } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 93 words, 88 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type12(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x14, 0x3C,
        u32 r1 = REC(1);
        SXY(0x08, 0x10, 0x18);                                  /* G3 */
        put24(pkt + 0x04, LIT0(r1));
        SET(0x0C, LIT1(r1));
        SET(0x14, LIT0(REC(2)));
        SXY(0x24, 0x2C, 0x34);                                  /* FT3 */
        LINK_TRI(0x1C);
    );
}

/* 8003703C type 13: G4 + FT4 (0x4C; second tag +0x24), lit base. Record { idx, n0 | n1, n2 | n3, uv... } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 104 words, 84 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type13(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x18, 0x4C,
        u32 r1 = REC(1), r2 = REC(2), d = XYD;
        SXY(0x20, 0x18, 0x08);                                  /* G4 */
        SET(0x10, d);
        put24(pkt + 0x04, LIT0(r1));
        SET(0x14, LIT1(r1));
        SET(0x1C, LIT0(r2));
        SET(0x0C, LIT1(r2));
        SXY(0x44, 0x3C, 0x2C);                                  /* FT4 */
        SET(0x34, d);
        LINK_QUAD(0x24);
    );
}

/* 80037188 type 14: F3 + FT3 (0x34; second tag +0x14). Record { idx, n0 | n1, uv... }: n1 colours the FT3 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 90 words, 100 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type14(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x10, 0x34,
        u32 r1 = REC(1);
        SXY(0x08, 0x0C, 0x10);                                  /* F3 */
        put24(pkt + 0x04, LIT0(r1));
        SXY(0x1C, 0x24, 0x2C);                                  /* FT3 */
        put24(pkt + 0x18, LIT1(r1));
        LINK_TRI(0x14);
    );
}

/* 8003728C type 15: F4 + FT4 (0x40; second tag +0x18). Record { idx, n0 | n1, uv... } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 96 words, 92 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type15(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x14, 0x40,
        u32 r1 = REC(1), d = XYD;
        SXY(0x14, 0x10, 0x08);                                  /* F4 */
        SET(0x0C, d);
        put24(pkt + 0x04, LIT0(r1));
        SXY(0x38, 0x30, 0x20);                                  /* FT4 */
        SET(0x28, d);
        put24(pkt + 0x1C, LIT1(r1));
        LINK_QUAD(0x18);
    );
}

/* 800373B0 type 16: F3 (0x14), baked */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 59 words, 56 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type16(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x08, 0x14,
        SXY(0x08, 0x0C, 0x10);
        LINK_TRI(0);
    );
}

/* 80037464 type 17: F4 (0x18), baked */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 64 words, 48 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type17(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x08, 0x18,
        SXY(0x14, 0x10, 0x08);
        SET(0x0C, XYD);
        LINK_QUAD(0);
    );
}

/* ---- draw-mode types (18-23, 30, 31): a DR_MODE packet (2 words) first, the polygon's tag at +8 -------------------- */

/* 80037534 type 18: DR_MODE + F3 (0x1C), lit. Record { idx, n0 } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 73 words, 68 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type18(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x08, 0x1C,
        SXY(0x10, 0x14, 0x18);
        put24(pkt + 0x0C, LIT0(REC(1)));
        LINK_TRI(0x08);
    );
}

/* 80037614 type 19: DR_MODE + F4 (0x20), lit. Record { idx, n0 } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 79 words, 64 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type19(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x08, 0x20,
        SET(0x14, XYD);
        SXY(0x1C, 0x18, 0x10);
        put24(pkt + 0x0C, LIT0(REC(1)));
        LINK_QUAD(0x08);
    );
}

/* 80037710 type 20: DR_MODE + G3 (0x24), lit. Record { idx, n0 | n1, n2 } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 86 words, 68 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type20(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x0C, 0x24,
        u32 r1 = REC(1);
        SXY(0x10, 0x18, 0x20);
        put24(pkt + 0x0C, LIT0(r1));
        SET(0x14, LIT1(r1));
        SET(0x1C, LIT0(REC(2)));
        LINK_TRI(0x08);
    );
}

/* 80037824 type 21: DR_MODE + G4 (0x2C), lit. Record { idx, n0 | n1, n2 | n3 } */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 98 words, 76 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type21(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x10, 0x2C,
        u32 r1 = REC(1), r2 = REC(2);
        SXY(0x28, 0x20, 0x10);
        put24(pkt + 0x0C, LIT0(r1));
        SET(0x1C, LIT1(r1));
        SET(0x24, LIT0(r2));
        SET(0x14, LIT1(r2));
        SET(0x18, XYD);
        LINK_QUAD(0x08);
    );
}

/* 80037960 type 22: DR_MODE + F3 (0x1C), baked */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 61 words, 64 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type22(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x08, 0x1C,
        SXY(0x10, 0x14, 0x18);
        LINK_TRI(0x08);
    );
}

/* 80037A14 type 23: DR_MODE + F4 (0x20), baked */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 66 words, 56 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type23(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x08, 0x20,
        SXY(0x1C, 0x18, 0x10);
        SET(0x14, XYD);
        LINK_QUAD(0x08);
    );
}

/* 80037AE4 type 24: G3 (0x1C), baked */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 59 words, 56 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type24(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x10, 0x1C,
        SXY(0x08, 0x10, 0x18);
        LINK_TRI(0);
    );
}

/* 80037B98 type 25: G4 (0x24), baked */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 64 words, 48 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type25(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x14, 0x24,
        SXY(0x20, 0x18, 0x08);
        SET(0x10, XYD);
        LINK_QUAD(0);
    );
}

/* 80037C68 type 26: GT3 (0x28), baked */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 59 words, 56 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type26(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x18, 0x28,
        SXY(0x08, 0x14, 0x20);
        LINK_TRI(0);
    );
}

/* 80037DF8 type 28: G3 + GT3 (0x44; second tag +0x1C), baked */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 67 words, 76 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type28(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x18, 0x44,
        SXY(0x08, 0x10, 0x18);
        SXY(0x24, 0x30, 0x3C);
        LINK_TRI(0x1C);
    );
}

/* 80037EB8 type 29: G4 + GT4 (0x58; second tag +0x24), baked */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 72 words, 64 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type29(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x20, 0x58,
        u32 d = XYD;
        SXY(0x20, 0x18, 0x08);
        SET(0x10, d);
        SXY(0x50, 0x44, 0x2C);
        SET(0x38, d);
        LINK_QUAD(0x24);
    );
}

/* 80037F98 type 30: DR_MODE + G3 (0x24), baked */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 61 words, 64 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type30(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x10, 0x24,
        SXY(0x10, 0x18, 0x20);
        LINK_TRI(0x08);
    );
}

/* 8003804C type 31: DR_MODE + G4 (0x2C), baked */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 66 words, 56 bytes longer;
 * reads as hand-written assembly: values go to the t registers first. */
u8 *MeshPrim_Type31(MESHPRIM_ARGS)
{
    MESHPRIM_LOOP(0x14, 0x2C,
        SXY(0x28, 0x20, 0x10);
        SET(0x18, XYD);
        LINK_QUAD(0x08);
    );
}
