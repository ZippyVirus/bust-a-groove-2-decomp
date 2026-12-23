/* Title and Options overlay (BUST2.BIN row 2, 8008F6C0): the high score table and name entry, 8008FF38..800924A7.
 * Retail reconstruction (2026-12-23). State 0x1D shows the table, state 0x1F enters a record; both load archive row 10
 * and work on a copy of the save block, which name entry writes back when the name is finished. Textures, data layout
 * and checks: decomp/title/coverage.md. */
#include "common.h"
#include "title.h"

/* 8008FF38
 * NONMATCHING: 28 of 33 words, same size. Retail sets up the arguments of Archive_GetChild in another order. */
void Ranking_LoadAssets(void)
{
    void *bank;
    void **out = &bank;
    do {
        Archive_LoadEntry(10, g_RankingArchive);
    } while (!Archive_Valid(g_RankingArchive));
    Archive_GetChild(g_RankingArchive, 0, out);
    g_RankingBank = Sound_OpenBank(bank, 0);
    Tim_UploadTable(g_RankingSprites, g_RankingArchive, 1);
}

/* 8008FFBC */
void Ranking_Close(void)
{
    Sound_Reset();
    Sfx_StopAll();
    Sound_SetReverbDepth(0, 0);
    Sound_CloseBank(g_RankingBank);
    g_UnknownE6B4 = 1;
}

/* 80090008 */
void Ranking_Update(void)
{
    Frame_Begin();
    Frame_End();
    if ((g_Pad[0].pressed & 0x800) || (g_Pad[1].pressed & 0x800))
        g_RankingPhase = 4;
    switch (g_RankingPhase) {
    case 0:
        g_RankingSlide = 0x140;
        g_RankingBounce = 0;
        g_RankingPhase++;
    case 1:
        Ranking_SlideIn(0);
        break;
    case 2:
        Ranking_SlideBounce(0);
        g_RankingHold = 480;
        break;
    case 3:
        g_RankingHold -= g_FrameStep;
        if (g_RankingHold <= 0) {
            g_RankingPhase++;
        } else {
            g_RankingSlide = 0;
            Ranking_DrawHeading(0x6B, 0x17, 0, 0);
            Ranking_DrawTable(99, 0, 0);
        }
        break;
    case 4:
        Ranking_Close();
        g_FlowPhase = 0;
        g_FlowStep = 0;
        g_FlowSubStep = 0;
        g_GlobalState = 4;
        break;
    }
}

/* 80090180 */
void Ranking_Init(void)
{
    Sound_SetMix(3, 0x7F, 0x7F);
    g_UnknownE6CC = 0;
    Sound_SetMix(3, 0x7F, 0x7F);
    Display_Reset();
    Display_SetSize(0x200, 0xF0);
    Ranking_LoadAssets();
    Sound_SetReverbDepth(0x28, 0x28);
    g_RankingPhase = 0;
    g_RankingStep = 0;
    g_EntryDone = 0;
    g_EntryFade = 0;
    g_OptionsSave = g_Save;
    g_FlowPhase = 0;
    g_FlowStep = 0;
    g_GlobalState = 0x1D;
}

/* 8009026C
 * NONMATCHING: 108 of 112 words, same size. The two saved registers that hold the upper halves of g_FlowPhase and
 * g_GlobalState are swapped. */
void NameEntry_Update(void)
{
    Frame_Begin();
    Frame_End();
    switch (g_RankingPhase) {
    case 0:
        g_EntryRank = NameEntry_InsertRecord();
        if (g_EntryRank == -1) {
            g_RankingPhase = 4;
            break;
        }
        g_RankingSlide = 0x140;
        g_RankingBounce = 0;
        g_RankingPhase++;
    case 1:
        Ranking_SlideIn(1);
        break;
    case 2:
        Ranking_SlideBounce(1);
        break;
    case 3:
        NameEntry_Step();
        break;
    case 4:
        g_RankingHold -= g_FrameStep;
        if (g_RankingHold <= 0) {
            if (g_EntryDone == 2)
                g_Save = g_OptionsSave;
            Ranking_Close();
            g_FlowPhase = 0;
            g_GlobalState = 0x20;
            g_NextScreen = 6;
        } else {
            g_RankingSlide = 0;
            Ranking_DrawHeading(0x6B, 0x17, 0, 0);
            Ranking_DrawTable(99, 0, 1);
        }
        break;
    }
}

/* 8009042C */
void NameEntry_Init(void)
{
    Sound_SetMix(3, 0x7F, 0x7F);
    g_UnknownE6CC = 0;
    Sound_SetMix(3, 0x7F, 0x7F);
    Display_Reset();
    Display_SetSize(0x200, 0xF0);
    Ranking_LoadAssets();
    Sound_SetReverbDepth(0x28, 0x28);
    g_RankingPhase = 0;
    g_RankingStep = 0;
    g_EntryDone = 0;
    g_EntryFade = 0;
    g_EntryRepeat[0] = 0;
    g_EntryRepeat[1] = 0;
    g_OptionsSave = g_Save;
    g_FlowPhase = 0;
    g_FlowStep = 0;
    g_GlobalState = 0x1F;
}

/* 80090528 */
void Ranking_SlideIn(s8 sound)
{
    Ranking_SlideStep(0x140, 0x6B, sound);
    Ranking_DrawHeading(g_RankingSlide, 0x17, g_RankingBounce, 0);
}

/* 80090570 */
void Ranking_SlideStep(s16 from, s16 to, s8 sound)
{
    switch (g_RankingStep) {
    case 0:
        g_RankingBounce = 0;
        g_RankingSlide = from;
        g_RankingTimer = 0;
        g_RankingStep++;
        break;
    case 1:
        g_RankingSlide -= g_RankingTimer++ >> 2;
        if (g_RankingSlide <= to) {
            g_RankingSlide = to;
            g_RankingStep++;
            if (to == 0x6B && sound)
                Sfx_Play(0x202, -1, -1, -1);
        }
        break;
    case 2:
        g_RankingBounce = -20;
        g_RankingTimer = 0;
        g_RankingStep++;
        if (to == 0 && sound)
            Sfx_Play(0x203, -1, -1, -1);
        break;
    case 3:
        switch (g_RankingTimer) {
        case 0:
            g_RankingBounce += 6;
            if (g_RankingBounce > 10)
                g_RankingTimer++;
            break;
        case 1:
            g_RankingBounce -= 4;
            if (g_RankingBounce < -7)
                g_RankingTimer++;
            break;
        case 2:
            g_RankingBounce += 3;
            if (g_RankingBounce > 5)
                g_RankingTimer++;
            break;
        case 3:
            g_RankingBounce -= 2;
            if (g_RankingBounce < 3)
                g_RankingTimer++;
            break;
        case 4:
            if (g_RankingBounce++ >= 0) {
                g_RankingBounce = 0;
                g_RankingStep++;
            }
            break;
        }
        break;
    case 4:
        g_RankingStep = 0;
        g_RankingPhase++;
        break;
    }
}

/* One sprite and its draw-mode packet from g_PrimNext, linked so that the mode runs first. A macro: retail repeats it. */
#define SPRITE_BEGIN(n)                                      \
        SPRT *s = (SPRT *)g_PrimNext;                        \
        DR_TPAGE *mode = (DR_TPAGE *)s;                      \
        u16 tpage;                                           \
        s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));            \
        g_PrimNext = (u8 *)(s + 1);                          \
        SetSprt(s);                                          \
        tpage = (n).tpage;
#define SPRITE_END(ot)                                       \
        SetDrawTPage(mode, 1, 1, tpage);                     \
        ADD_PRIM(ot, s);                                     \
        ADD_PRIM(ot, mode);
#define SPRITE_ADD(ot, n, r, px, py, pu, pv, pc, pw, ph)     \
    {                                                        \
        SPRITE_BEGIN(n)                                      \
        s->r0 = (r);                                         \
        s->g0 = (r);                                         \
        s->b0 = (r);                                         \
        s->x0 = (px);                                        \
        s->y0 = (py);                                        \
        s->u0 = (pu);                                        \
        s->v0 = (pv);                                        \
        s->clut = (pc);                                      \
        s->w = (pw);                                         \
        s->h = (ph);                                         \
        SPRITE_END(ot)                                       \
    }

/* 800907D8 */
void Ranking_DrawHeading(s16 x, s16 y, s16 back_x, s16 back_y)
{
    TimSprite *back;

    SPRITE_ADD(g_OrderingTableTop, g_RankingSprites[3], 0x80, x, y, 0, 0x78, g_RankingSprites[3].clut + 0x100, 0x7F, 0x15);
    SPRITE_ADD(g_OrderingTableTop, g_RankingSprites[3], 0x80, x + 0x83, y - 1, 0, 0x8E, g_RankingSprites[3].clut + 0x100, 0xA5, 0x1B);
    back = g_RankingSprites;
    SPRITE_ADD(g_OrderingTable, *back, 0x40, back_x, back_y, back->u, back->v, back->clut, back->w, back->h);
    back++;
    SPRITE_ADD(g_OrderingTable, *back, 0x40, back_x + 0x100, back_y, back->u, back->v, back->clut, back->w, back->h);
}

/* 80090BE4 */
void Ranking_SlideBounce(s8 sound)
{
    Ranking_SlideStep(0xB0, 0, sound);
    Ranking_DrawTable(99, 0, sound);
    Ranking_DrawHeading(0x6B, 0x17, 0, g_RankingBounce);
}

/* 80090C40
 * NONMATCHING: 40 bytes too long. Retail keeps the row's brightness in s4 and y on the stack; this build does the reverse. */
void Ranking_DrawTable(s32 selected, s8 cursor, s8 working)
{
    s32 i;
    u8 name[5];

    for (i = 0; i < 6; i++) {
        s32 y;
        s16 w;
        u8 u, v;
        u8 light = 0x80;

        if (selected == i) {
            s32 glow;
            if (g_EntryDone == 1) {
                g_EntryFade += g_FrameStep * 0x40;
                if (g_EntryFade >= 0x800) {
                    g_EntryDone = 2;
                    g_EntryFade = 0x800;
                }
                glow = g_SinTable[g_EntryFade & 0xFFF] * 0xAF >> 12;
            } else {
                glow = g_SinTable[g_RankingTimer * 20 & 0xFFF] * 0x50 / 0x1000;
                if (glow < 0)
                    glow = -glow;
            }
            light = glow + 0x50;
            name[3] = cursor;
        } else {
            name[3] = 0;
        }
        y = g_RankingSlide + 0x42;
        y += i * 0x14;
        if (i >= 4) {
            w = 0x1A;
            SPRITE_ADD(g_OrderingTableTop, g_RankingSprites[3], light, 0x41, y, 0x1A, 0x30, g_RankingSprites[3].clut, 0x2A, 0xF);
        } else {
            w = 0x44;
        }
        u = 0;
        if (i >= 5) {
            v = 0x50;
            if (i == 5) {
                u = 0x20;
                v = 0x40;
            }
        } else {
            v = i << 4;
        }
        SPRITE_ADD(g_OrderingTableTop, g_RankingSprites[3], light, 0x28, y, u, v, g_RankingSprites[3].clut, w, 0xF);
        {
            s32 character;
            s16 clut_sprite, tpage_sprite;
            u8 row;
            if (working)
                character = g_OptionsSave.ranking[i].character;
            else
                character = g_Save.ranking[i].character;
            clut_sprite = tpage_sprite = g_RankingFaces[character].sprite;
            row = g_RankingFaces[character].clut_row;
            u = g_RankingFaces[character].u + g_RankingSprites[clut_sprite].u;
            v = g_RankingFaces[character].v + g_RankingSprites[clut_sprite].v;
            if (g_OptionsSave.ranking[i].mode == 1) {
                if (character == 0 || character == 2)
                    row += 2;
                else
                    clut_sprite = tpage_sprite = 4;
            }
            if (g_OptionsSave.ranking[i].mode == 2) {
                if (character == 0 || character == 2) {
                    row += 4;
                } else {
                    clut_sprite = 5;
                    tpage_sprite = 2;
                }
            }
            if (g_EntryDone == 1)
                SPRITE_ADD(g_OrderingTableTop, g_RankingSprites[tpage_sprite], light, 0x7E, y - 2, u, v,
                            g_RankingSprites[clut_sprite].clut + (row << 6), 0x22, 0x13)
            else
                SPRITE_ADD(g_OrderingTableTop, g_RankingSprites[tpage_sprite], 0x80, 0x7E, y - 2, u, v,
                            g_RankingSprites[clut_sprite].clut + (row << 6), 0x22, 0x13)
        }
        if (working) {
            name[0] = g_OptionsSave.ranking[i].name[0];
            name[1] = g_OptionsSave.ranking[i].name[1];
            name[2] = g_OptionsSave.ranking[i].name[2];
        } else {
            name[0] = g_Save.ranking[i].name[0];
            name[1] = g_Save.ranking[i].name[1];
            name[2] = g_Save.ranking[i].name[2];
        }
        name[4] = 0;
        if (g_EntryDone == 1)
            Ranking_DrawText(light, light, light, 0xAC, y + 2, 0, 1, 0, name);
        else
            Ranking_DrawText(0x80, 0x80, 0x80, 0xAC, y + 2, 0, 1, 0, name);
        Ranking_DrawNumber(light, light, light, 0x122, y + 2, 0, 1, 0,
                           working ? g_OptionsSave.ranking[i].score : g_Save.ranking[i].score);
    }
    SPRITE_ADD(g_OrderingTableTop, g_RankingSprites[3], 0x80, 0x142, g_RankingSlide + 0xBE, 0x48, 0, g_RankingSprites[3].clut + 0x40,
               0xA8, 0x24);
}

/* 8009150C */
void NameEntry_Step(void)
{
    s8 cursor = 0;
    switch (g_RankingStep) {
    case 0:
        g_EntryColumn = 0;
        g_EntryLetter = 0;
        g_RankingStep++;
        break;
    case 1:
        NameEntry_PickLetter();
        break;
    case 2:
        NameEntry_PickEnd((u8 *)&cursor);
        break;
    case 3:
        if (g_EntryDone == 2) {
            g_RankingPhase = 4;
            g_RankingHold = 120;
            g_RankingStep = 0;
        }
        break;
    }
    g_RankingTimer++;
    Ranking_DrawTable(g_EntryRank, cursor, 1);
    Ranking_DrawHeading(0x6B, 0x17, 0, g_RankingBounce);
}

/* 80091610 */
s32 NameEntry_InsertRecord(void)
{
    s32 rank = -1;
    s32 i;

    for (i = 0; i < 6; i++) {
        if (g_OptionsSave.ranking[i].score < g_TotalScore) {
            rank = i;
            break;
        }
    }
    if (rank == -1)
        return -1;
    for (i = 4; i >= rank; i--)
        g_OptionsSave.ranking[i + 1] = g_OptionsSave.ranking[i];
    g_OptionsSave.ranking[rank].mode = g_PlayerCommandMode[g_ActiveSide];
    g_OptionsSave.ranking[rank].score = g_TotalScore;
    g_OptionsSave.ranking[rank].character = g_PlayerCharacter[g_ActiveSide];
    for (i = 0; i < 6u; i++)
        g_OptionsSave.ranking[rank].name[i] = ' ';
    return rank;
}

/* Left and Right step through the letters: once when pressed, then every 11th frame while held. */
#define LETTER_KEYS(before, after)                                        \
    {                                                        \
        u16 left = g_Pad[g_ActiveSide].pressed & 0x8000;     \
        u16 right = g_Pad[g_ActiveSide].pressed & 0x2000;    \
        u16 left_held = g_Pad[g_ActiveSide].held & 0x8000;   \
        u16 right_held = g_Pad[g_ActiveSide].held & 0x2000;  \
        if (right) {                                         \
            before(g_EntryRepeat[0] = 0;)                    \
            g_EntryLetter++;                                 \
            Sfx_Play(0x200, -1, -1, -1);                     \
            after(g_EntryRepeat[0] = 0;)                     \
        } else if (right_held) {                             \
            if (++g_EntryRepeat[0] > 10) {                   \
                g_EntryLetter++;                             \
                Sfx_Play(0x200, -1, -1, -1);                 \
                g_EntryRepeat[0] = 0;                        \
            }                                                \
        }                                                    \
        if (left) {                                          \
            before(g_EntryRepeat[1] = 0;)                    \
            g_EntryLetter--;                                 \
            Sfx_Play(0x200, -1, -1, -1);                     \
            after(g_EntryRepeat[1] = 0;)                     \
        } else if (left_held) {                              \
            if (++g_EntryRepeat[1] > 10) {                   \
                g_EntryLetter--;                             \
                Sfx_Play(0x200, -1, -1, -1);                 \
                g_EntryRepeat[1] = 0;                        \
            }                                                \
        }                                                    \
    }

#define YES(x) x
#define NO(x)

/* 80091750 */
void NameEntry_PickLetter(void)
{
    LETTER_KEYS(YES, NO);
    if (g_EntryLetter > 30)
        g_EntryLetter = 0;
    if (g_EntryLetter < 0)
        g_EntryLetter = 30;
    g_OptionsSave.ranking[g_EntryRank].name[g_EntryColumn] = NameEntry_LetterAt(g_EntryLetter);
    if (g_Pad[g_ActiveSide].pressed & 0x40) {
        Sfx_Play(0x201, -1, -1, -1);
        if (g_EntryLetter == 30) {
            g_EntryDone = 1;
            g_OptionsSave.ranking[g_EntryRank].name[g_EntryColumn] = ' ';
            g_RankingStep += 2;
            return;
        }
        g_EntryBlink = 0;
        if (g_EntryLetter == 29) {
            g_OptionsSave.ranking[g_EntryRank].name[g_EntryColumn] = ' ';
            if (--g_EntryColumn < 0)
                g_EntryColumn = 0;
            g_EntryLetter = NameEntry_IndexOf(g_OptionsSave.ranking[g_EntryRank].name[g_EntryColumn]);
            return;
        }
        if (++g_EntryColumn >= 3) {
            g_EntryLetter = 30;
            g_RankingStep++;
        }
    }
    if (g_Pad[g_ActiveSide].pressed & 0x10) {
        g_OptionsSave.ranking[g_EntryRank].name[g_EntryColumn] = ' ';
        if (--g_EntryColumn < 0)
            g_EntryColumn = 0;
        g_EntryLetter = NameEntry_IndexOf(g_OptionsSave.ranking[g_EntryRank].name[g_EntryColumn]);
    }
    if (g_EntryBlink < 30) {
        SPRITE_BEGIN(g_RankingSprites[3])
        SetSemiTrans(s, 1);
        s->r0 = 0x80;
        s->g0 = 0x80;
        s->b0 = 0x80;
        s->x0 = g_EntryColumn * 0x1B + 0xAB;
        s->y0 = g_EntryRank * 0x14 + 0x42;
        s->u0 = 0xE0;
        s->v0 = 0x78;
        s->clut = g_RankingSprites[3].clut + 0x80;
        s->w = 0x1C;
        s->h = 0x10;
        SPRITE_END(g_OrderingTableTop)
    }
    if (++g_EntryBlink > 60)
        g_EntryBlink = 0;
}

/* 80091C78 */
void NameEntry_PickEnd(u8 *cursor)
{
    LETTER_KEYS(NO, YES);
    if (g_EntryLetter > 30)
        g_EntryLetter = 29;
    if (g_EntryLetter < 29)
        g_EntryLetter = 30;
    if (g_EntryLetter == 29)
        *cursor = 'a';
    else
        *cursor = 'e';
    if (g_Pad[g_ActiveSide].pressed & 0x40) {
        Sfx_Play(0x201, -1, -1, -1);
        if (g_EntryLetter == 30) {
            g_RankingStep++;
            g_EntryDone = 1;
        } else if (g_EntryLetter == 29) {
            g_EntryColumn = 2;
            g_RankingStep--;
        }
    }
}

/* 80091ED4 */
u8 NameEntry_LetterAt(u8 index)
{
    if (index < 26)
        return index + 'A';
    return NameEntry_Symbols[index - 26];
}

/* 80091F04 */
u8 NameEntry_IndexOf(u8 letter)
{
    s32 i;
    u8 index = letter - 'A';
    if (index < 26)
        return index;
    for (i = 0; i < 5; i++) {
        if (NameEntry_Symbols[i] == letter)
            return i + 26;
    }
    return 0;
}

/* 80091F60
 * NONMATCHING: 152 of 163 words, same size. s4 and s5 are swapped, with a small difference in instruction order. */
s32 Ranking_DrawText(u8 r, u8 g, u8 b, s16 x, s16 y, s32 unused, s32 blend, s32 unused2, const u8 *text)
{
    s32 pen = 0;
    s32 length = strlen(text);
    s32 i;
    for (i = 0; i < length; i++, text++) {
        u8 u, v;
        if (*text == ' ')
            continue;
        if (*text == 'a' || *text == 'e') {
            if (*text == 'a') {
                u = 0x2E;
                v = 0x4F;
            } else {
                u = 0x48;
                v = 0x69;
            }
        } else {
            u32 glyph = *text - 'A';
            u = glyph % 7 * 0x1A + 0x48;
            v = glyph / 7 * 0xD + 0x28;
        }
        {
            DR_TPAGE *mode = (DR_TPAGE *)g_PrimNext;
            SPRT *s = (SPRT *)(mode + 1);
            s32 tpage;
            g_PrimNext = (u8 *)(s + 1);
            SetSprt(s);
            tpage = g_RankingSprites[3].tpage;
            if (blend) {
                SetSemiTrans(s, 1);
                tpage |= (blend - 1) << 5;
            }
            s->r0 = r;
            s->g0 = g;
            s->b0 = b;
            s->x0 = x + pen;
            s->y0 = y;
            s->v0 = v;
            s->u0 = u;
            s->clut = g_RankingSprites[3].clut + 0x80;
            s->w = 0x1A;
            s->h = 0xC;
            SetDrawTPage(mode, 1, 1, tpage);
            ADD_PRIM(g_OrderingTableTop, s);
            ADD_PRIM(g_OrderingTableTop, mode);
            pen += 0x1B;
        }
    }
    return pen;
}

/* 800921EC
 * NONMATCHING: 171 of 175 words, same size. One argument load is scheduled elsewhere. */
void Ranking_DrawNumber(u8 r, u8 g, u8 b, s16 x, s16 y, s32 unused, s32 blend, s32 unused2, s32 value)
{
    s32 started = 0;
    s32 pen = 0;
    s32 unit;
    for (unit = 1000000; unit > 0; unit /= 10) {
        s32 digit = value / unit;
        value %= unit;
        if (digit != 0 || started || unit == 1) {
            u8 u, v;
            DR_TPAGE *mode = (DR_TPAGE *)g_PrimNext;
            SPRT *s = (SPRT *)(mode + 1);
            s32 tpage;
            started = 1;
            g_PrimNext = (u8 *)(s + 1);
            g_DigitU = u = digit % 5 * 0x1A + 0x64;
            g_DigitV = v = digit / 5 * 0xE + 0x5E;
            SetSprt(s);
            tpage = g_RankingSprites[3].tpage;
            if (blend) {
                SetSemiTrans(s, 1);
                tpage |= (blend - 1) << 5;
            }
            s->r0 = r;
            s->g0 = g;
            s->b0 = b;
            s->x0 = x + pen;
            s->y0 = y;
            s->u0 = u;
            s->v0 = v;
            s->clut = g_RankingSprites[3].clut + 0xC0;
            s->w = 0x1A;
            s->h = 0xC;
            SetDrawTPage(mode, 1, 1, tpage);
            ADD_PRIM(g_OrderingTableTop, s);
            ADD_PRIM(g_OrderingTableTop, mode);
        }
        pen += 0x1B;
    }
}
