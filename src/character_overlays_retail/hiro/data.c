/*
 * data.c -- the data of Hiro's overlay, in retail's order: ovl+0x0000 (the module number) and ovl+0x4378..0x50B8. The
 * variables behind it (ovl+0x50B8 on) start as 0: hiro.h.
 *
 * The two sides' files differ here in the module number and in the place of the texture records. P2 (character.h) says
 * which one is built.
 */
#include "hiro.h"

const u32 hiro_module = P2 ? 36 : 17;  /* ovl+0x0000 */

#include "commands.inc"

VECTOR hiro_head_prop_at = {0, 6400, 0};
SVECTOR hiro_smoke_from = {-120, 80, 4800};
SVECTOR hiro_smoke_from_2 = {-120, 80, 4800};
TexRecord *card_tex = g_HiroTex[P2];
CardState card_state_fn[9] = {
    Hiro_StateIdle, Hiro_StateHold, Hiro_StateThrow, Hiro_StateJudge, Hiro_StateHit,
    Hiro_StateFall, Hiro_StateDone, Hiro_StateCounter, Hiro_StateMiss,
};
