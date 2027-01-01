/* Vanilla USA SLUS_011.59, value-level reference for the model-tree matrix
 * leaves. MATRIX is 32 bytes: nine 4.12 rotation coefficients, a halfword
 * pad, then three signed translation words. This file is for retail proofs:
 * tools/main_exe_diff.py compares its memory and return value with the retail routines (not the GTE trace).
 * It does not replace the PsyQ/GTE routines or reproduce their register
 * clobbers. Composition permits out == a or out == b; scale is a separate
 * vector. For example, 4096 × 2048 >> 12 gives the coefficient 2048.
 */
typedef signed short s16;
typedef signed int s32;
typedef signed long long s64;

typedef struct {
    s16 m[3][3];
    s16 pad;
    s32 t[3];
} MATRIX;

/* MVMVA shifts a dot product by 12. Rotation comes back via the saturated
 * IR registers; translation comes back via the (unclamped) MAC registers.
 * A 64-bit sum preserves the GTE accumulator range before the shift. */
static s32 dot12(const s16 row[3], s16 x, s16 y, s16 z)
{
    return ((s64)row[0] * x + (s64)row[1] * y + (s64)row[2] * z) >> 12;
}

static s16 clamp_ir(s32 x)
{
    if (x > 32767)
        return 32767;
    if (x < -32768)
        return -32768;
    return x;
}

static void rotate_product(const MATRIX *a, const MATRIX *b, MATRIX *out)
{
    s16 m[3][3];
    int i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            m[i][j] = clamp_ir(dot12(a->m[i], b->m[0][j], b->m[1][j], b->m[2][j]));

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            out->m[i][j] = m[i][j];
    /* SWC2 d11 stores the signed IR3 word into the last short and pad. */
    out->pad = m[2][2] < 0 ? -1 : 0;
}

/* 8004561C: PsyQ MulMatrix0. Translation at out+0x14 is untouched. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 67 words, 228 bytes shorter;
 * PsyQ library: retail's bytes are those of LIBGTE.LIB, object MTX_000 (library_ledger.csv). */
MATRIX *MulMatrix0(const MATRIX *a, const MATRIX *b, MATRIX *out)
{
    rotate_product(a, b, out);
    return out;
}

/* 8004572C: PsyQ CompMatrix. V0 takes only the low 16 bits of each word of
 * b->t. The last CPU ADDs require translations whose sum fits signed s32. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 88 words, 100 bytes shorter;
 * PsyQ library: retail's bytes are those of LIBGTE.LIB, object MTX_003 (library_ledger.csv). */
MATRIX *CompMatrix(const MATRIX *a, const MATRIX *b, MATRIX *out)
{
    s16 x = b->t[0], y = b->t[1], z = b->t[2];
    s32 t[3];
    int i;

    /* Keep a's rotation before writing out == a, just as the GTE does. */
    for (i = 0; i < 3; i++)
        t[i] = a->t[i] + dot12(a->m[i], x, y, z);
    rotate_product(a, b, out);
    for (i = 0; i < 3; i++)
        out->t[i] = t[i];
    return out;
}

/* 8001337C: Matrix_ScaleByVector. GPF takes the signed low 16 bits of each
 * scale word. Here stores come from MAC, so high result bits are discarded
 * and the pad/translation bytes are preserved. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 45 words, 80 bytes shorter;
 * reads as PsyQ library or hand-written assembly, not as output of this compiler. */
MATRIX *Matrix_ScaleByVector(MATRIX *m, const s32 *scale)
{
    int i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            m->m[i][j] = ((s32)m->m[i][j] * (s16)scale[j]) >> 12;
    return m;
}

/* 8001F110: Matrix_ScaleColumns, Likely, hand-written. The same scaling once more: column j times scale[j], the same
 * result as Matrix_ScaleByVector. Model_DrawTreeTypedEntry (model_draw.c) and ten places in overlays call this one. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 45 words, 80 bytes shorter;
 * hand-written assembly: GTE instructions, and a register order no C compiler makes. */
MATRIX *Matrix_ScaleColumns(MATRIX *m, const s32 *scale)
{
    int i, j;

    for (j = 0; j < 3; j++)
        for (i = 0; i < 3; i++)
            m->m[i][j] = ((s32)m->m[i][j] * (s16)scale[j]) >> 12;
    return m;
}

/* 8001F1C4: Matrix_ScaleRows, Likely, hand-written. Row i times scale[i]: this stretches the finished picture along the
 * screen's axes, while scaling the columns stretches the model along its own. Its one caller is the ending's TV studio (BUST2.BIN entry 245). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 45 words, 80 bytes shorter;
 * hand-written assembly: as Matrix_ScaleColumns. */
MATRIX *Matrix_ScaleRows(MATRIX *m, const s32 *scale)
{
    int i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            m->m[i][j] = ((s32)m->m[i][j] * (s16)scale[i]) >> 12;
    return m;
}
