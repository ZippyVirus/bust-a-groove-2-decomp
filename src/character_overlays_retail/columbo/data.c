/*
 * data.c -- the data of Columbo's overlay, in retail's order: ovl+0x0000 (the module number) and ovl+0x1784..0x2448,
 * which is nothing but his button commands. The variables behind it (ovl+0x2448 on) start as 0: columbo.h.
 *
 * The two sides' files differ here in the module number and nowhere else. P2 (character.h) says which one is built.
 */
#include "columbo.h"

const u32 columbo_module = P2 ? 40 : 21;       /* ovl+0x0000 */

#include "commands.inc"
