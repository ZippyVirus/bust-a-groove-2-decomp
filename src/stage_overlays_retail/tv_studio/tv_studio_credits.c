/*
 * tv_studio_credits.c -- the staff roll of the ending TV studio (stage 12, BUST2.BIN entry 245 item 0, 801DB1B8).
 * Retail reconstruction, 2026-12-30; byte-exact since 2027-01-01 (CC1PSX 2.95.2 -O2 -G0, tools/overlay_score.py). Also run
 * against the untouched retail bytes by tools/tv_studio_credits_diff.py.
 *
 *   801DB260..801DBF5C  the text of the lines, last line first
 *   801DBF5C..801DC018  jump table of the pair spacing switch, '+' to 'Y'
 *   801E08C4..801E0EAC  Stage12_DrawCredits
 *   801E83F8..801E85D8  g_CreditGlyphs, 96 cells
 *   801E85D8..801E8EA8  g_CreditLines, 187 lines and an end record
 *
 * Stage12_CreditsUpdate 801E0EC8 calls it every frame with left = 0x44 and scroll = 240 - time / 2, time in vsyncs. The
 * roll stops at time 0x24A0 for 480 vsyncs (PRESENTED BY and the logo stand still) and then goes on to 0x25CC.
 *
 * A character is drawn in one of three ways: a picture (0xB1 and up), a letter inside a run, or the last letter of a run,
 * which also brings the DR_TPAGE for the run. Retail has the drawing code three times, so it is written three times here.
 */
#include "tv_studio_credits.h"

s32 Stage12_DrawCredits(const CreditLine *line, s32 left, s32 scroll)           /* 801E08C4 */
{
    while (line->text) {
        s32 x = line->x + left;
        s32 y = line->y + scroll;

        if ((u32)(y + 0x80) < 0x200) {                          /* else well off the screen */
            const u8 *s = line->text;
            s32 style = line->style;
            u8 c, next;

            while ((c = *s++) != 0) {
                s32 step = 10;                                  /* a picture, a space, a character without a glyph */

                if (IS_PICTURE(c)) {
                    DR_TPAGE *mode = NEXT_PRIM(DR_TPAGE);
                    SPRT *p = NEXT_PRIM(SPRT);
                    s32 i = c - FIRST_PICTURE;
                    SpriteRecord *rec = &g_CreditSprites[i + 1];
                    s32 tpage;

                    SetSprt(p);
                    tpage = rec->tpage;
                    if (g_CreditPictures[i].semi) {
                        SetSemiTrans(p, 1);
                        tpage |= (g_CreditPictures[i].semi - 1) << 5;
                    }
                    setRGB0(p, 0x80, 0x80, 0x80);
                    setXY0(p, x + g_CreditPictures[i].dx, y + g_CreditPictures[i].dy);
                    setUV0(p, rec->u, rec->v);
                    p->clut = rec->clut + style * 0x40;
                    setWH(p, rec->w, rec->h);
                    SetDrawTPage(mode, 1, 1, tpage);
                    addPrim(g_CreditsOt + 3, p);
                    addPrim(g_CreditsOt + 3, mode);
                } else if (GLYPH(c).w) {
                    s32 width, tuck;

                    next = *s;
                    if (next && !IS_PICTURE(next) && GLYPH(next).w) {           /* the run goes on */
                        SPRT *p = NEXT_PRIM(SPRT);

                        SetSprt(p);
                        SetSemiTrans(p, 1);
                        setRGB0(p, 0x80, 0x80, 0x80);
                        setXY0(p, x, y);
                        setUV0(p, FONT.u + GLYPH(c).u, FONT.v + GLYPH(c).v);
                        p->clut = FONT.clut + style * 0x40;
                        setWH(p, GLYPH(c).w, GLYPH(c).h);
                        addPrim(g_CreditsOt + 3, p);
                    } else {                                                    /* its last letter */
                        DR_TPAGE *mode = NEXT_PRIM(DR_TPAGE);
                        SPRT *p = NEXT_PRIM(SPRT);
                        s32 tpage;

                        SetSprt(p);
                        tpage = FONT.tpage;
                        SetSemiTrans(p, 1);
                        tpage |= 0x20;                                          /* blend mode 1: add */
                        setRGB0(p, 0x80, 0x80, 0x80);
                        setXY0(p, x, y);
                        setUV0(p, FONT.u + GLYPH(c).u, FONT.v + GLYPH(c).v);
                        p->clut = FONT.clut + style * 0x40;
                        setWH(p, GLYPH(c).w, GLYPH(c).h);
                        SetDrawTPage(mode, 1, 1, tpage);
                        addPrim(g_CreditsOt + 3, p);
                        addPrim(g_CreditsOt + 3, mode);
                    }
                    width = GLYPH(c).w;
                    tuck = GLYPH(c).kern - 2;
                    step = width - tuck;
                    next = *s;
                    if (next) {
                        if (next == '+') step += 4;
                        switch (c) {                            /* pairs that would look too far apart */
                        case '+':
                            step += 4;
                            break;
                        case 'A':
                            if (next == 'V' || next == 'W' || next == 'T' || next == 'C' || next == 'G' || next == 'Y')
                                step -= 2;
                            break;
                        case 'Y':
                            if (next == 'A') step -= 2;
                            if (next == 'O') step -= 1;
                            break;
                        case 'W':
                            if (next == 'A') step -= 2;
                            break;
                        case 'V':
                            if (next == 'A') step -= 2;
                            break;
                        case 'T':
                            if (next == 'A') step -= 2;
                            break;
                        case 'R':
                            if (next == 'Y') step -= 2;
                            break;
                        }
                    }
                }
                x += step;
            }
        }
        line++;
    }
    return 0;
}
