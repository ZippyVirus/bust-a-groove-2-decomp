/*
 * sqrt_table.c -- ovl+0x0064: the table that VecNormalize (../shared/matrix_normal.c) looks up. Linked behind overlay.c, whose own
 * constants (ovl+0x0004..0x0064) stand in front of it.
 *
 * It is a file of its own because its place matters: for a vector of length 0, or one so long that the sum of its squares needs
 * more than 31 bits, VecNormalize reads outside the table, and so whatever stands beside it.
 */
#include "kelly.h"

#include "../shared/inverse_sqrt.c"
