/*
 * data.c -- the data of McLoad's overlay, in retail's order: ovl+0x0000 (the module number) and ovl+0x2E0C..0x3B94. The
 * variables behind it (ovl+0x3B94 on) start as 0: mcload.h.
 *
 * The two sides' files differ here in the module number only. P2 (character.h) says which one is built.
 */
#include "mcload.h"

const u32 mcload_module = P2 ? 44 : 25;  /* ovl+0x0000 */

Cell ring_cell[4] = {{0, 0, 48, 28}, {48, 0, 48, 28}, {96, 0, 48, 28}, {144, 0, 48, 28}};
Cell spark_cell[4] = {{64, 56, 36, 36}, {64, 0, 56, 56}, {120, 64, 64, 64}, {184, 64, 48, 28}};
Cell sparkle_cell[4] = {{0, 28, 32, 28}, {32, 28, 32, 28}, {64, 28, 32, 28}, {96, 28, 32, 28}};
s16 mcload_sfx[3] = {0x2009, 0x200A, 0x200B};

#include "commands.inc"
