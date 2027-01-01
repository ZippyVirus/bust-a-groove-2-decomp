/*
 * data.c -- the data of Chichi and Sally's overlay, in retail's order: ovl+0x0000 (the module number, in front of
 * overlay.c's own constants) and ovl+0x3558..0x42B0. The variables behind it (ovl+0x42B0 on) start as 0: chichi_sally.h.
 *
 * The two sides' files differ here in the module number and nowhere else. P2 (character.h) says which one is built.
 */
#include "chichi_sally.h"

const u32 chichi_sally_module = P2 ? 42 : 23;  /* ovl+0x0000 */

RECT beam_picture = {0, 0, 128, 128};
s16 beam_palette[14] = {1, 2, 3, 4, 5, 6, 7, 8, 7, 6, 5, 4, 3, 2};
VECTOR ufo_scale = {0x600, 0x600, 0x600, 0};
SVECTOR light_place[2] = {{0, 27800, 2400}, {0, 29200, 1200}};

#include "commands.inc"
