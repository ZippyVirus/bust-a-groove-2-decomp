/* comet_billboard.c -- BAG2 Comet's stage overlay (stage kind 2, BUST2.BIN entry 233 item 0): its four billboard
 * routines as retail builds them. The size formula: half width = n * 6.4 / otz with n = w * scale (pre-scaled
 * texels), height = h * scale * 8 / otz. The compiler turned "(n << 5) / 5" into a multiply by 0x66666667 (lui/ori
 * pairs at 801DFDC0/D4, 801E082C/30, 801E29A4/A8, 801E2E2C/34). Worked example: w = 32, scale 0x94 = 148, otz
 * 1,024: n = 4,736; 4,736 * 6.4 = 30,310; / 1,024 = 29 px half width. Callers (retail): Base from 801DFCE8
 * (801DFBC8), Turned from 801DDBD4 (801DD9E8) and 801DDCBC (801DDC10), TurnedCam from 801DF274 (801DF084), BaseH
 * from 801DCEC8 (801DCC9C). */
#include "../shorty/shorty_stage.h"

#define BILLBOARD_X(n) (((n) << 5) / 5)
#include "comet_billboard_body.h"
