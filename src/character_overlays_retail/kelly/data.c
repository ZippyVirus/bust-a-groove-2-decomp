/*
 * data.c -- the data of Kelly's overlay, in retail's order: ovl+0x0000 (the module number) and ovl+0x54F0..0x61EC. The variables
 * behind it (ovl+0x61EC on) start as 0: kelly.h. The constants at ovl+0x0004..0x01E4 come with the routines that read them.
 *
 * The two sides' files differ here in the module number only. P2 (character.h) says which one is built.
 */
#include "kelly.h"

const u32 kelly_module = P2 ? 32 : 13;   /* ovl+0x0000 */

Cell ring_cell[4] = {{0, 0, 48, 28}, {48, 0, 48, 28}, {96, 0, 48, 28}, {144, 0, 48, 28}};
Cell spark_cell[4] = {{64, 56, 36, 36}, {64, 0, 56, 56}, {120, 64, 64, 64}, {184, 64, 48, 28}};
Cell sparkle_cell = {0, 28, 48, 48};
s16 kelly_sfx[3] = {0x140B, 0x140C, 0x140D};
SVECTOR ribbon_start_b = {0, -4800, -4000};
SVECTOR ribbon_start_a = {-800, -8800, -11200};
SVECTOR ribbon_edge_b = {0, -4800, -4000};
SVECTOR ribbon_edge_a = {0, -9600, -12800};

#include "commands.inc"
