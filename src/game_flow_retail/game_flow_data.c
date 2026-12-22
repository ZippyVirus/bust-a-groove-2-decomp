/* Retail USA Game Flow (BUST2.BIN entry 4): the overlay's data tables (8009E920..8009EDFB) and its own BSS
 * (8009EDFC..8009F3BC) as C. Converted 2026-11-26 from the retail bytes (user rule: game bytes may be committed).
 *
 * Layout contract: the build links this file's .data at 8009E920 and its .bss right after it, in definition order
 * (compiled with -fno-toplevel-reorder). Every table is word aligned and every BSS record 16-byte aligned, as in
 * retail; the bytes between objects are zero alignment padding. The built overlay is byte-identical to the build that
 * linked the split's data, so every address below is the retail address. Names, types and evidence: game_flow.c's
 * declarations, decomp/game_flow/retail_symbols.csv and decomp/game_flow/annotations.json. */
#include "common.h"
#include "game_flow_types.h"

/* The overlay's own variables: CC1PSX places them in the order it first sees them, so they are declared here in
 * address order before game_flow.h (which declares g_ScoreCounter). */
extern s16 g_ResultBannerTimer;
extern ScorePanelFx g_ScorePanelFx[2];
extern AttackStockAnim g_AttackStockAnim[2];

#include "game_flow.h"

#define ALIGNED __attribute__((aligned(4)))
#ifndef NULL
#define NULL ((void *)0)
#endif

/* code the handler tables point to (pinned at their retail addresses) */
void HudPopup_JitterGlyph(PopupGlyph *g, s32 type, s32 index);
void HudPopup_JitterNone(PopupGlyph *g, s32 type, s32 index);
void LampMeter_Update(void);
void LampMeter_UpdateMatchFinale(void);

/* ---- data tables (8009E920..8009EDFB) ---- */

/* 8009E920: lamp fly-off direction per lamp: 1 or 0xFF (read unsigned) */
u8 LampFlyoffDir[6] ALIGNED = { 1, 255, 1, 255, 1, 255 };

/* 8009E928: lamp-match finale delays per side, column and row */
u8 LampFinaleDelay[2][3][3] ALIGNED = {
    {
        { 1, 6, 7 },
        { 2, 5, 8 },
        { 3, 4, 9 },
    },
    {
        { 3, 4, 9 },
        { 2, 5, 8 },
        { 1, 6, 7 },
    },
};

/* 8009E93C: letters per pop-up word type 0..5 */
u8 PopupGlyphCount[6] ALIGNED = { 6, 6, 6, 5, 8, 8 };

/* 8009E944: word type 0 letters */
PopupGlyphDef PopupGlyphDefs[6] ALIGNED = {
    { .u = 176, .v = 102, .w = 23, .h = 22, .clut_row = 4 },
    { .u = 168, .v = 128, .w = 16, .h = 14, .clut_row = 4 },
    { .u = 186, .v = 128, .w = 15, .h = 17, .clut_row = 4 },
    { .u = 204, .v = 128, .w = 14, .h = 16, .clut_row = 4 },
    { .u = 220, .v = 128, .w = 16, .h = 15, .clut_row = 4 },
    { .u = 186, .v = 128, .w = 15, .h = 17, .clut_row = 4 },
};

/* 8009E968 */
PopupGlyphDef PopupGlyphs_Type1[6] ALIGNED = {
    { .u = 202, .v = 102, .w = 24, .h = 22, .clut_row = 4 },
    { .u = 168, .v = 128, .w = 16, .h = 14, .clut_row = 4 },
    { .u = 186, .v = 128, .w = 15, .h = 17, .clut_row = 4 },
    { .u = 204, .v = 128, .w = 14, .h = 16, .clut_row = 4 },
    { .u = 220, .v = 128, .w = 16, .h = 15, .clut_row = 4 },
    { .u = 186, .v = 128, .w = 15, .h = 17, .clut_row = 4 },
};

/* 8009E98C */
PopupGlyphDef PopupGlyphs_Type2[6] ALIGNED = {
    { .u = 228, .v = 102, .w = 24, .h = 25, .clut_row = 4 },
    { .u = 168, .v = 128, .w = 16, .h = 14, .clut_row = 4 },
    { .u = 186, .v = 128, .w = 15, .h = 17, .clut_row = 4 },
    { .u = 204, .v = 128, .w = 14, .h = 16, .clut_row = 4 },
    { .u = 220, .v = 128, .w = 16, .h = 15, .clut_row = 4 },
    { .u = 186, .v = 128, .w = 15, .h = 17, .clut_row = 4 },
};

/* 8009E9B0 */
PopupGlyphDef PopupGlyphs_Type3[5] ALIGNED = {
    { .u = 0, .v = 0, .w = 24, .h = 24, .clut_row = 0 },
    { .u = 24, .v = 0, .w = 22, .h = 24, .clut_row = 0 },
    { .u = 24, .v = 0, .w = 22, .h = 24, .clut_row = 0 },
    { .u = 46, .v = 0, .w = 22, .h = 24, .clut_row = 0 },
    { .u = 68, .v = 0, .w = 24, .h = 24, .clut_row = 0 },
};

/* 8009E9D0 */
PopupGlyphDef PopupGlyphs_Type4[8] ALIGNED = {
    { .u = 114, .v = 24, .w = 30, .h = 21, .clut_row = 1 },
    { .u = 146, .v = 24, .w = 25, .h = 25, .clut_row = 1 },
    { .u = 172, .v = 24, .w = 20, .h = 25, .clut_row = 1 },
    { .u = 194, .v = 24, .w = 23, .h = 31, .clut_row = 1 },
    { .u = 194, .v = 24, .w = 23, .h = 31, .clut_row = 1 },
    { .u = 172, .v = 24, .w = 20, .h = 25, .clut_row = 1 },
    { .u = 220, .v = 24, .w = 36, .h = 27, .clut_row = 1 },
    { .u = 80, .v = 88, .w = 22, .h = 24, .clut_row = 1 },
};

/* 8009EA00 */
PopupGlyphDef PopupGlyphs_Type5[8] ALIGNED = {
    { .u = 104, .v = 56, .w = 28, .h = 29, .clut_row = 2 },
    { .u = 134, .v = 56, .w = 34, .h = 26, .clut_row = 2 },
    { .u = 170, .v = 56, .w = 26, .h = 27, .clut_row = 2 },
    { .u = 170, .v = 56, .w = 26, .h = 27, .clut_row = 2 },
    { .u = 198, .v = 56, .w = 27, .h = 30, .clut_row = 2 },
    { .u = 170, .v = 56, .w = 26, .h = 27, .clut_row = 2 },
    { .u = 228, .v = 56, .w = 26, .h = 29, .clut_row = 2 },
    { .u = 228, .v = 56, .w = 26, .h = 29, .clut_row = 2 },
};

/* 8009EA30: letter table per word type */
PopupGlyphDef *PopupGlyphTables[6] ALIGNED = {
    PopupGlyphDefs, PopupGlyphs_Type1,
    PopupGlyphs_Type2, PopupGlyphs_Type3,
    PopupGlyphs_Type4, PopupGlyphs_Type5,
};

/* 8009EA48: word width per type */
s16 PopupWordWidth[6] ALIGNED = { 99, 100, 100, 114, 199, 219 };

/* 8009EA54 */
s8 PopupSpacing_Type0to2[8] ALIGNED = { 0, 0, 0, 0, 0, 0, 0, 0 };

/* 8009EA5C */
s8 PopupSpacing_Type3[8] ALIGNED = { 0, -1, -1, -2, 0, 0, 0, 0 };

/* 8009EA64 */
s8 PopupSpacing_Type4[8] ALIGNED = { 0, -1, -1, -4, -4, -2, -4, -3 };

/* 8009EA6C */
s8 PopupSpacing_Type5[8] ALIGNED = { 0, -2, -4, -3, -3, -4, -3, -13 };

/* 8009EA74: letter spacing table per word type */
s8 *PopupSpacing[6] ALIGNED = {
    PopupSpacing_Type0to2, PopupSpacing_Type0to2,
    PopupSpacing_Type0to2, PopupSpacing_Type3,
    PopupSpacing_Type4, PopupSpacing_Type5,
};

/* 8009EA8C */
s8 PopupSpacingSum[8] ALIGNED = { 0, 0, 0, -4, -19, -32, 0, 0 };

/* 8009EA94: letter state after the swing per word type (3 = straight to finished) */
u8 PopupNextState[6] ALIGNED = { 0, 0, 0, 3, 3, 3 };

/* 8009EA9C: jitter handlers */
void (*PopupJitterFns[2])(PopupGlyph *g, s32 type, s32 index) ALIGNED = { HudPopup_JitterGlyph, HudPopup_JitterNone };

/* 8009EAA4 */
u8 HudWord_Delays_A[8] ALIGNED = { 0, 12, 24, 12, 8, 0, 0, 0 };

/* 8009EAAC */
u8 HudWord_Delays_B[8] ALIGNED = { 0, 12, 24, 12, 0, 0, 0, 0 };

/* 8009EAB4 */
u8 HudWord_Delays_C[8] ALIGNED = { 0, 8, 16, 24, 24, 16, 8, 0 };

/* 8009EABC: letter delay table per word type */
u8 *HudWord_LetterDelays[6] ALIGNED = {
    HudWord_Delays_A, HudWord_Delays_A,
    HudWord_Delays_A, HudWord_Delays_B,
    HudWord_Delays_C, HudWord_Delays_C,
};

/* 8009EAD4 */
PopupGlyphDef JitterWord_Glyphs[9] ALIGNED = {
    { .u = 0, .v = 48, .w = 26, .h = 32, .clut_row = 3 },
    { .u = 26, .v = 48, .w = 23, .h = 32, .clut_row = 3 },
    { .u = 49, .v = 48, .w = 31, .h = 32, .clut_row = 3 },
    { .u = 26, .v = 48, .w = 23, .h = 32, .clut_row = 3 },
    { .u = 80, .v = 48, .w = 23, .h = 32, .clut_row = 3 },
    { .u = 0, .v = 80, .w = 28, .h = 32, .clut_row = 3 },
    { .u = 28, .v = 80, .w = 19, .h = 32, .clut_row = 3 },
    { .u = 47, .v = 80, .w = 28, .h = 32, .clut_row = 3 },
    { .u = 26, .v = 48, .w = 23, .h = 32, .clut_row = 3 },
};

/* 8009EB0C */
s8 JitterWord_XAdjust[12] ALIGNED = {
    0, 0, 0, -3, 0, 16, -3, 0,
    0, 0, 0, 0,
};

/* 8009EB18: g_LampMeter.finale selects: update, match finale */
void (*LampMeter_Handlers[2])(void) ALIGNED = { LampMeter_Update, LampMeter_UpdateMatchFinale };

/* 8009EB20: name label sprite per side and character */
NameLabelRecord NameLabel_Records[2][18] ALIGNED = {
    {
        { .u = 56, .v = 168, .w = 62, .h = 7, .sprite = 1 },
        { .u = 56, .v = 80, .w = 80, .h = 7, .sprite = 1 },
        { .u = 0, .v = 124, .w = 79, .h = 7, .sprite = 1 },
        { .u = 0, .v = 208, .w = 110, .h = 7, .sprite = 1 },
        { .u = 104, .v = 248, .w = 72, .h = 7, .sprite = 1 },
        { .u = 0, .v = 116, .w = 91, .h = 7, .sprite = 1 },
        { .u = 64, .v = 248, .w = 92, .h = 7, .sprite = 1 },
        { .u = 72, .v = 0, .w = 89, .h = 7, .sprite = 1 },
        { .u = 72, .v = 0, .w = 53, .h = 7, .sprite = 2 },
        { .u = 32, .v = 112, .w = 45, .h = 7, .sprite = 1 },
        { .u = 128, .v = 64, .w = 114, .h = 7, .sprite = 1 },
        { .u = 0, .v = 0, .w = 132, .h = 7, .sprite = 2 },
        { .u = 0, .v = 124, .w = 112, .h = 7, .sprite = 1 },
        { .u = 0, .v = 120, .w = 120, .h = 7, .sprite = 1 },
        { .u = 0, .v = 128, .w = 160, .h = 7, .sprite = 1 },
        { .u = 160, .v = 64, .w = 64, .h = 7, .sprite = 1 },
        { .u = 116, .v = 216, .w = 93, .h = 7, .sprite = 1 },
        { .u = 56, .v = 56, .w = 84, .h = 7, .sprite = 0 },
    },
    {
        { .u = 56, .v = 168, .w = 62, .h = 7, .sprite = 1 },
        { .u = 96, .v = 64, .w = 80, .h = 7, .sprite = 1 },
        { .u = 0, .v = 160, .w = 79, .h = 7, .sprite = 1 },
        { .u = 0, .v = 208, .w = 110, .h = 7, .sprite = 1 },
        { .u = 104, .v = 248, .w = 72, .h = 7, .sprite = 1 },
        { .u = 0, .v = 116, .w = 91, .h = 7, .sprite = 1 },
        { .u = 64, .v = 248, .w = 92, .h = 7, .sprite = 1 },
        { .u = 64, .v = 96, .w = 89, .h = 7, .sprite = 1 },
        { .u = 0, .v = 64, .w = 53, .h = 7, .sprite = 2 },
        { .u = 32, .v = 112, .w = 45, .h = 7, .sprite = 1 },
        { .u = 128, .v = 64, .w = 114, .h = 7, .sprite = 1 },
        { .u = 0, .v = 0, .w = 132, .h = 7, .sprite = 2 },
        { .u = 0, .v = 124, .w = 112, .h = 7, .sprite = 1 },
        { .u = 0, .v = 120, .w = 120, .h = 7, .sprite = 1 },
        { .u = 0, .v = 128, .w = 160, .h = 7, .sprite = 1 },
        { .u = 160, .v = 64, .w = 64, .h = 7, .sprite = 1 },
        { .u = 116, .v = 216, .w = 93, .h = 7, .sprite = 1 },
        { .u = 56, .v = 56, .w = 84, .h = 7, .sprite = 0 },
    },
};

/* 8009EBF8 */
u16 NameLabel_AnchorX[2] ALIGNED = { 0x30, 0x1D0 };

/* 8009EBFC */
u8 NameLabel_ClutRowByMode[4] ALIGNED = { 5, 12, 7, 0 };

/* 8009EC00 */
Rgb4 ScoreColor_Left[5] ALIGNED = {
    { .r = 0, .g = 127, .b = 127, .pad = 0 },
    { .r = 0, .g = 127, .b = 0, .pad = 0 },
    { .r = 127, .g = 127, .b = 0, .pad = 0 },
    { .r = 127, .g = 0, .b = 0, .pad = 0 },
    { .r = 127, .g = 0, .b = 0, .pad = 0 },
};

/* 8009EC14 */
Rgb4 ScoreColor_Right[5] ALIGNED = {
    { .r = 0, .g = 0, .b = 127, .pad = 0 },
    { .r = 0, .g = 127, .b = 127, .pad = 0 },
    { .r = 0, .g = 127, .b = 0, .pad = 0 },
    { .r = 127, .g = 127, .b = 0, .pad = 0 },
    { .r = 127, .g = 0, .b = 0, .pad = 0 },
};

/* 8009EC28 */
u8 StockIdle_PaletteBase[4] ALIGNED = { 15, 4, 0, 0 };

/* 8009EC2C */
u8 StockIdle_PaletteCycle[8] ALIGNED = { 0, 1, 2, 3, 2, 1, 0, 0 };

/* 8009EC34 */
u8 StockIdle_FrameCount[4] ALIGNED = { 1, 6, 6, 0 };

/* 8009EC38: attack-stock icon U by stock count */
u8 Stock_U[3] ALIGNED = { 54, 28, 0 };

/* 8009EC3C */
u8 StockLose_PaletteBase[4] ALIGNED = { 11, 8, 0, 0 };

/* 8009EC40 */
u8 StockLose_Steps[4] ALIGNED = { 4, 3, 0, 0 };

/* 8009EC44 */
Rgb4 ButtonGlowColor[8] ALIGNED = {
    { .r = 255, .g = 82, .b = 49, .pad = 0 },
    { .r = 98, .g = 148, .b = 255, .pad = 0 },
    { .r = 0, .g = 189, .b = 82, .pad = 0 },
    { .r = 246, .g = 0, .b = 197, .pad = 0 },
    { .r = 180, .g = 180, .b = 0, .pad = 0 },
    { .r = 180, .g = 180, .b = 0, .pad = 0 },
    { .r = 180, .g = 180, .b = 0, .pad = 0 },
    { .r = 180, .g = 180, .b = 0, .pad = 0 },
};

/* 8009EC64 */
s16 ButtonPopup_X[2] ALIGNED = { 214, 470 };

/* 8009EC68: Font_DrawText palette of the unselected / selected entry */
u8 RetryMenu_Palette[2] ALIGNED = { 11, 12 };

/* 8009EC6C: same values as RetryMenu_Palette; no reader in Game Flow */
u8 D_8009EC6C[2] ALIGNED = { 11, 12 };

/* 8009EC70 */
u8 Route_SecretCharacterByRoute[4] ALIGNED = { 16, 13, 15, 17 };

/* 8009EC74 */
s8 Retail_SecretOf[12] ALIGNED = {
    -1, -1, 13, -1, 16, 12, -1, 15,
    17, -1, 14, -1,
};

/* 8009EC80 */
RouteBranch Route_BranchTable[3] ALIGNED = {
    { .node = 2, .next_a = 3, .next_b = 8, .record_index = 0, .record_a = 0, .record_b = 1, .pad_6 = {0, 0} },
    { .node = 4, .next_a = 5, .next_b = 10, .record_index = 1, .record_a = 0, .record_b = 1, .pad_6 = {0, 0} },
    { .node = 9, .next_a = 10, .next_b = 13, .record_index = 1, .record_a = 1, .record_b = 2, .pad_6 = {0, 0} },
};

/* 8009EC98: both-turn next command: [last result * 2 + (last_perfect ^ 1)], results 0..42 */
u8 Cmd_BothTurnPairTable[86] ALIGNED = {
    0, 0, 2, 2, 7, 3, 4, 4,
    0, 0, 6, 6, 13, 7, 8, 8,
    15, 9, 10, 10, 0, 0, 12, 12,
    19, 13, 14, 14, 21, 15, 16, 16,
    0, 0, 18, 18, 25, 19, 20, 20,
    27, 21, 22, 22, 0, 0, 24, 24,
    31, 25, 26, 26, 33, 27, 28, 28,
    35, 29, 30, 30, 0, 0, 32, 32,
    37, 33, 34, 34, 39, 35, 36, 36,
    0, 0, 38, 38, 41, 39, 40, 40,
    0, 0, 42, 42, 0, 0,
};

/* 8009ECF0: next part of a multi-bar special, by special id - 0x32 */
u8 Cmd_OwnTurnNextSpecial[31] ALIGNED = {
    0, 0, 0, 54, 0, 56, 0, 58,
    0, 60, 0, 62, 0, 64, 0, 66,
    67, 68, 0, 70, 71, 72, 0, 74,
    75, 76, 0, 78, 79, 80, 0,
};

/* 8009ED10 */
u8 TimingGauge_ColorTimeMarker[4] ALIGNED = { 255, 128, 255, 255 };

/* 8009ED14 */
u8 TimingGauge_ColorInputMarker[4] ALIGNED = { 255, 255, 255, 255 };

/* 8009ED18 */
u8 TimingGauge_ColorWindow[4] ALIGNED = { 10, 160, 20, 255 };

/* 8009ED1C */
u8 TimingGauge_ColorWindowFlash[4] ALIGNED = { 160, 10, 20, 255 };

/* 8009ED20 */
u8 TimingGauge_ColorBase[4] ALIGNED = { 64, 112, 0, 0 };

/* 8009ED24 */
u8 MatchEnd_WinnerPoseFlags[8] ALIGNED = { 1, 0, 0, 1, 0, 0, 0, 0 };

/* 8009ED2C: CPU press beat positions: (len - 1) per variant */
u16 CpuTiming_Len2[3] ALIGNED = { 0x100, 0x200, 0x300 };

/* 8009ED34 */
u16 CpuTiming_Len3[8] ALIGNED = { 0x100, 0x200, 0x200, 0x300, 0x100, 0x300, 0x100, 0x180 };

/* 8009ED44 */
u16 CpuTiming_Len4[3] ALIGNED = { 0x100, 0x200, 0x300 };

/* 8009ED4C */
u16 CpuTiming_Len5[12] ALIGNED = {
    0x100, 0x180, 0x200, 0x300, 0x100, 0x200, 0x280, 0x300,
    0x100, 0x200, 0x300, 0x380,
};

/* 8009ED64 */
u16 CpuTiming_Len6[15] ALIGNED = {
    0x100, 0x180, 0x200, 0x280, 0x300, 0x100, 0x180, 0x200,
    0x300, 0x380, 0x100, 0x200, 0x280, 0x300, 0x380,
};

/* 8009ED84 */
u16 CpuTiming_Len7[6] ALIGNED = { 0x100, 0x180, 0x200, 0x280, 0x300, 0x380 };

/* 8009ED90: timing variants per command length 2..7 */
u8 CpuTiming_VariantsByLen[6] ALIGNED = { 3, 4, 1, 3, 3, 1 };

/* 8009ED98 */
u16 Voice_BigMoveB[3] ALIGNED = { 0x103, 0x104, 0x105 };

/* 8009EDA0 */
u16 Voice_BigMoveA_Group1[4] ALIGNED = { 0x10C, 0x10D, 0x10E, 0x111 };

/* 8009EDA8 */
u16 Voice_BigMoveA_Other[3] ALIGNED = { 0x10D, 0x10E, 0x111 };

/* 8009EDB0 */
u32 Hype_Threshold[2] ALIGNED = { 0x2904, 0x5208 };

/* 8009EDB8: special id -> bars and clip; bars 0 ends */
SpecialClipEntry SpecialClipMap[14] ALIGNED = {
    { .cmd = 50, .bars = 1, .clip = 50, .pad = 0 },
    { .cmd = 51, .bars = 1, .clip = 51, .pad = 0 },
    { .cmd = 52, .bars = 1, .clip = 52, .pad = 0 },
    { .cmd = 53, .bars = 2, .clip = 60, .pad = 0 },
    { .cmd = 55, .bars = 2, .clip = 61, .pad = 0 },
    { .cmd = 57, .bars = 2, .clip = 62, .pad = 0 },
    { .cmd = 59, .bars = 2, .clip = 63, .pad = 0 },
    { .cmd = 61, .bars = 2, .clip = 64, .pad = 0 },
    { .cmd = 63, .bars = 2, .clip = 65, .pad = 0 },
    { .cmd = 65, .bars = 4, .clip = 70, .pad = 0 },
    { .cmd = 69, .bars = 4, .clip = 71, .pad = 0 },
    { .cmd = 73, .bars = 4, .clip = 72, .pad = 0 },
    { .cmd = 77, .bars = 4, .clip = 73, .pad = 0 },
    { .cmd = 0, .bars = 0, .clip = 0, .pad = 0 },
};

/* 8009EDF0 */
u16 ReadyGo_SfxTime[2] ALIGNED = { 0x78, 0xB4 };

/* 8009EDF4 */
u16 ReadyGo_SfxId[2] ALIGNED = { 0x4001, 0x4002 };

/* 8009EDF8 */
s16 Practice_HudColumnX[2] ALIGNED = { 328, 42 };

/* ---- the overlay's own BSS (8009EDFC..8009F3BC; Dbi_Install clears it with the rest of the arena) ---- */

#define RECORD __attribute__((aligned(16)))
s16 g_ResultBannerTimer RECORD;               /* 8009EE00: frames of match step 5 */
ScorePanelFx g_ScorePanelFx[2] RECORD;        /* 8009EE10 */
AttackStockAnim g_AttackStockAnim[2] RECORD;  /* 8009EE40 */
ScoreCounter g_ScoreCounter[2] RECORD;        /* 8009EE50 */
ButtonPopup g_ButtonPopup[2] RECORD;          /* 8009EE70 */
LampMeter g_LampMeter RECORD;                 /* 8009EE80 */
HudPopupSide g_HudPopups[2] RECORD;           /* 8009EF70 .. 8009F3BC */
