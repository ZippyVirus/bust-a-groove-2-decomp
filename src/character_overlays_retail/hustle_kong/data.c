/*
 * data.c -- the data of Hustle Kong's overlay, in retail's order: ovl+0x0000 (the module number) and ovl+0x2D20..0x39EC.
 * The variables behind it (ovl+0x39EC on) start as 0: hustle_kong.h.
 *
 * The two sides' files differ here in the module number and in the place of the texture records. P2 (character.h) says
 * which one is built.
 */
#include "hustle_kong.h"

const u32 hustle_kong_module = P2 ? 45 : 26;  /* ovl+0x0000 */

TexRecord *card_tex = g_HustleKongTex[P2];
CardState card_state_fn[9] = {
    HustleKong_StateIdle, HustleKong_StateHold, HustleKong_StateThrow, HustleKong_StateJudge, HustleKong_StateHit,
    HustleKong_StateFall, HustleKong_StateDone, HustleKong_StateCounter, HustleKong_StateMiss,
};

#include "commands.inc"
