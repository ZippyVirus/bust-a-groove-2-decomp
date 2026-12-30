/*
 * tv_studio_credits.c -- the staff roll of the ending TV studio (stage 12, BUST2.BIN entry 245 item 0, 801DB1B8).
 * Retail reconstruction, 2026-12-30. Run against the untouched retail bytes by
 * tools/tv_studio_credits_diff.py.
 * NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 378 words, 452 bytes shorter (1,060 against 1,512). The C is written for
 * behaviour, with one shared path for letters and pictures; no attempt at identical bytes has been made yet.
 *
 *   801DB260..801DBF5C  the text of the lines, last line first
 *   801DBF5C..          jump table of the pair spacing switch
 *   801E08C4..801E0EAC  Stage12_DrawCredits
 *   801E83F8..801E85D8  g_CreditGlyphs, 96 cells
 *   801E85D8..801E8EA8  g_CreditLines, 187 lines and an end record
 *
 * Stage12_CreditsUpdate 801E0EC8 calls it every frame with x = 0x44 and scroll = 240 - time / 2, time in vsyncs. The
 * roll stops at time 0x24A0 for 480 vsyncs (PRESENTED BY and the logo stand still) and then goes on to 0x25CC.
 */
#include "tv_studio_credits.h"

typedef struct { s16 x; u16 y; s16 style, pad; const u8 *text; } CreditLine;    /* style: palette rows below the font's */

s32 Stage12_DrawCredits(const CreditLine *line, s32 left, s32 scroll)           /* 801E08C4 */
{
    static const u8 plain[3] = { 0x80, 0x80, 0x80 };

    for (; line->text; line++) {
        const u8 *s = line->text;
        s32 x = line->x + left, y = line->y + scroll;

        if ((u32)(y + 0x80) >= 0x200) continue;                 /* well off the screen */
        for (; *s; s++) x += credits_char(x, y, s[0], s[1], line->style, plain);
    }
    return 0;
}