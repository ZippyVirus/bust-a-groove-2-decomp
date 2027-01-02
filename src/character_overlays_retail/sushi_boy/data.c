/*
 * data.c -- the data of Sushi Boy's overlay, in retail's order: ovl+0x0000 (the module number) and ovl+0x4630..0x53A0. The
 * variables behind it (ovl+0x53A0 on) start as 0: sushi_boy.h.
 *
 * The two sides' files differ here in the module number and nowhere else. P2 (character.h) says which one is built.
 */
#include "sushi_boy.h"

const u32 sushi_boy_module = P2 ? 41 : 22;  /* ovl+0x0000 */

SVECTOR sushi_boy_trail_start = {0, 20000, 0};
SVECTOR sushi_boy_glow_place = {0, 20800, 0};

/* the attack's tables, with Comet's numbers */
CageState cage_state_fn[12] = {
    SushiBoy_StateIdle, SushiBoy_StateRise, SushiBoy_StateFly, SushiBoy_StateDrop, SushiBoy_StateJudge,
    SushiBoy_StateMiss, SushiBoy_StateCounter, SushiBoy_StateShrink, SushiBoy_StateHop, SushiBoy_StateHopGlow,
    SushiBoy_StateGrow, SushiBoy_StateRest,
};
SVECTOR cage_rise = {0, -7200, 0};
s8 cage_frame_until[4][3] = {{0, 0, -99}, {5, 1, -99}, {5, 0, -99}, {16, 0, -99}};
u8 cage_cell[4][3][4] = {
    {{56, 0, 56, 56}, {56, 0, 56, 56}, {56, 0, 56, 56}},
    {{24, 64, 64, 56}, {88, 64, 80, 56}, {168, 64, 88, 56}},
    {{168, 32, 64, 32}, {168, 32, 64, 32}, {168, 32, 64, 32}},
    {{112, 0, 56, 64}, {112, 0, 56, 64}, {112, 0, 56, 64}},
};
s32 cage_spread[3] = {0x400, -0x80, 0x400};
s32 sushi_boy_unused = 0;              /* ovl+0x46C0 no routine reads it */
u8 cage_flash_cell[16][4] = {
    {0, 2, 15, 11}, {16, 2, 15, 11}, {31, 2, 16, 12}, {47, 1, 17, 14}, {65, 0, 21, 16}, {90, 2, 27, 19},
    {119, 1, 32, 24}, {152, 2, 40, 28}, {192, 2, 40, 29}, {0, 18, 40, 29}, {40, 18, 40, 29}, {80, 27, 40, 28},
    {120, 34, 40, 29}, {160, 35, 40, 29}, {200, 34, 40, 29}, {0, 47, 39, 25},
};

#include "commands.inc"

u8 sushi_boy_palette_step[8] = {1, 2, 3, 4, 5, 6, 7, 8};
