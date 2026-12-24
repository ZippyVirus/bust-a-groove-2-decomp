/* Tsutomu_GetActors: Tsutomu's overlay, ovl+0x41C (P1 801CC92C) / ovl+0x14 (P2 801D3B78), USA BAG2. DECOMPILED
 * 2026-11-27 from the retail bytes, every instruction (31 words; costume 1 and 2 copies are identical, the P2 copy
 * is a smaller build: code 0x408 lower, data 0x1CD8 lower relative to its base). Only caller:
 * Tsutomu_AttackCamera_Start (ovl+0x564 / P2 ovl+0x15C, tsutomu_0564.c), out = &g_TsutomuActors. Retail: out = {
 * g_DancerObjects[side][0..1], g_DancerObjects[side ^ 1][0..1] } of chr (chr[5] = side), re-reading the side byte
 * for every store (u8 may alias out). The attack start and the reframe (tsutomu_0564.c, tsutomu_0A34.c) read it
 * instead of Tsutomu_Framing[victim id]. */

typedef unsigned char u8;
typedef short s16;

typedef struct {                       /* g_TsutomuActors (P1 801D2284, P2 801D7C00) */
    u8 *self, *self2;                  /* +0 / +4: Tsutomu and his companion slot */
    u8 *victim, *victim2;              /* +8 / +C: the opponent and its companion */
} TsutomuActors;

extern u8 *g_DancerObjects[2][2];      /* 80060E30 [side][0 = dancer, 1 = companion] */

void Tsutomu_GetActors(u8 *chr, TsutomuActors *out)
{
    out->self = g_DancerObjects[chr[5]][0];
    out->self2 = g_DancerObjects[chr[5]][1];
    out->victim = g_DancerObjects[chr[5] ^ 1][0];
    out->victim2 = g_DancerObjects[chr[5] ^ 1][1];
}
