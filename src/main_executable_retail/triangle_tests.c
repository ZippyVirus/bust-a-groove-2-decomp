/*
 * triangle_tests.c -- a point against a triangle, a line against a triangle's plane (Main Executable 800187B0, 80018998).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/triangle_tests.py, randomized states). That is behaviour only; the byte-match
 * score is in decomp/main_executable/byte_match.csv.
 *
 * Nothing in the executable calls these two; the overlays can.
 *
 * Point in triangle: for each edge, the cross product of (point - corner) and (next corner - corner) points up or down,
 * depending on the side of the edge the point is on. The point is inside when all three products point the same way.
 * Example: triangle (0,0,0) (100,0,0) (0,0,100), point (10,0,10): all three point along -y, so it is inside.
 *
 * Line and plane: n = (b - a) x (c - a) stands at a right angle to the plane, and the line p0 + t (p1 - p0) meets it at
 * t = n.(a - p0) / n.(p1 - p0).
 */

typedef int            s32;
typedef unsigned int   u32;

typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { s32 num, den, unk_8[2]; } Ratio;

void OuterProduct0(VECTOR *a, VECTOR *b, VECTOR *out);  /* 80047B4C  libgte */
void Vec_ScaleToShort(VECTOR *in, VECTOR *out);         /* 80035CFC */
s32  Gte_Dot(VECTOR *a, VECTOR *b);                     /* 80035C48 */
void Ratio_ScaleToShort(Ratio *in, Ratio *out);         /* 80035D68  both numbers shifted down to 15 bits (name Speculative) */

#define VEC_SUB(out, a, b)                                                                                      \
    (out).vx = (a)->vx - (b)->vx;                                                                               \
    (out).vy = (a)->vy - (b)->vy;                                                                               \
    (out).vz = (a)->vz - (b)->vz

/* the normal of edge a -> b and the point p, shortened so that a product of two fits 32 bits */
#define EDGE_NORMAL(a, b, p, normal)                                                                            \
    VEC_SUB(u, p, a);                                                                                           \
    VEC_SUB(v, b, a);                                                                                           \
    OuterProduct0(&u, &v, &n);                                                                                  \
    Vec_ScaleToShort(&n, &normal)

/* ------------------------------------------------------------------------ */
/* 800187B0  Triangle_ContainsPoint                      Confirmed           */
s32 Triangle_ContainsPoint(VECTOR *a, VECTOR *b, VECTOR *c, VECTOR *p)
{
    VECTOR u, v, n, n0, n1, n2;

    EDGE_NORMAL(a, b, p, n0);
    EDGE_NORMAL(b, c, p, n1);
    if (Gte_Dot(&n0, &n1) <= 0)
        return 0;
    EDGE_NORMAL(c, a, p, n2);
    return Gte_Dot(&n0, &n2) > 0;
}

/* ------------------------------------------------------------------------ */
/* 80018998  Segment_HitPlane                            Confirmed           */
/* The point where the line p0 -> p1 meets the plane of a, b, c. Returns 1,
 * with *out incomplete, when the line runs along the plane or a coordinate
 * does not fit 16 bits; 0 when the hit is valid.                            */
s32 Segment_HitPlane(VECTOR *p0, VECTOR *p1, VECTOR *a, VECTOR *b, VECTOR *c, VECTOR *out)
{
    VECTOR u, v, n;
    Ratio t, s;

    VEC_SUB(u, b, a);
    VEC_SUB(v, c, a);
    OuterProduct0(&u, &v, &n);
    t.den = n.vx * (p1->vx - p0->vx) + n.vy * (p1->vy - p0->vy) + n.vz * (p1->vz - p0->vz);
    t.num = (a->vx - p0->vx) * n.vx + (a->vy - p0->vy) * n.vy + (a->vz - p0->vz) * n.vz;
    Ratio_ScaleToShort(&t, &s);
    if (s.den == 0)
        return 1;
    out->vx = p0->vx + s.num * (p1->vx - p0->vx) / s.den;
    if (out->vx < -0x8000 || out->vx > 0x7FFF)
        return 1;
    out->vy = p0->vy + s.num * (p1->vy - p0->vy) / s.den;
    if (out->vy < -0x8000 || out->vy > 0x7FFF)
        return 1;
    out->vz = p0->vz + s.num * (p1->vz - p0->vz) / s.den;
    return out->vz < -0x8000 || out->vz > 0x7FFF;
}
