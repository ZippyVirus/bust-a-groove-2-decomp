/*
 * data.c -- the data of Capoeira's overlay, in retail's order: ovl+0x0000 (the module number, in front of overlay.c's own
 * constants) and ovl+0x2D60..0x39A4. The variables behind it (ovl+0x39A4 on) start as 0: capoeira.h.
 *
 * The two sides' files differ here in the module number and nowhere else. P2 (character.h) says which one is built.
 */
#include "capoeira.h"

const u32 capoeira_module = P2 ? 38 : 19;      /* ovl+0x0000 */

RECT beam_picture = {0, 0, 128, 128};
s16 beam_palette[14] = {1, 2, 3, 4, 5, 6, 7, 8, 7, 6, 5, 4, 3, 2};
VECTOR ufo_scale = {0x600, 0x600, 0x600, 0};

#include "commands.inc"
