/*
 * data.c -- the data of Shorty's overlay, in retail's order: ovl+0x0000 (the module number and a table of square roots) and
 * ovl+0x4658..0x52DC, mostly her button commands. The variables behind it (ovl+0x52DC on) start as 0: shorty.h.
 *
 * The two sides' files differ here in the module number and nowhere else. P2 (character.h) says which one is built.
 */
#include "shorty.h"

const u32 shorty_module = P2 ? 33 : 14;        /* ovl+0x0000 */

#include "../shared/inverse_sqrt.c"

s32 shorty_part_width[PARTS] = {0, 512, 256, 0, 0, -256, -512};    /* ovl+0x4658 */

#include "commands.inc"
