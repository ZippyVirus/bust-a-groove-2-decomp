/*
 * data.c -- the data of Strike's overlay, in retail's order: ovl+0x0000 (the module number, in front of overlay.c's own
 * constants) and ovl+0x30CC..0x3E16. The variables behind it (ovl+0x3E18 on) start as 0 and are declared in strike.h.
 *
 * The two sides' files differ here in three places and nowhere else. OVL_BASE, which the tools set, says which one is built.
 */
#include "strike.h"

#define P2 (OVL_BASE == 0x801D3B64u)

extern TexRecord g_StrikeTex[2][3];    /* 8005312C the executable's texture records for character 1, both sides */

const u32 strike_module = P2 ? 29 : 10;        /* ovl+0x0000 */

u16 strike_centre[4] = {256, 120};
s8 strike_sfx_slot[2] = {P2 ? 20 : 19, P2 ? 23 : 22};
TexRecord *strike_tex = g_StrikeTex[P2];
StrikeState strike_state_fn[7] = {
    Strike_AttackIdle, Strike_AttackCrack, Strike_AttackJudge, Strike_AttackShatter, Strike_AttackWait, Strike_AttackEnd,
    Strike_AttackCounter,
};

#include "commands.inc"

u8 strike_row_a_from[2] = {11, 10};
u8 strike_row_b_from[2] = {12, 10};
