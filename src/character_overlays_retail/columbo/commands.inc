/*
 * commands.inc -- the command lists of Columbo's moves, and the six tables that name them (data.c includes this file).
 *
 * A list is what the player has to enter for one move, LAST button first, closed by 0. The tables have one list for each
 * move: "short" ones for the moves of one bar, "long" ones for the solo's, at three levels (the level names are Likely).
 * The executable's tables 8004EDCC and 8004F00C point at the six.
 */
#define UP       0x1000
#define RIGHT    0x2000
#define DOWN     0x4000
#define LEFT     0x8000
#define TRIANGLE 0x0010
#define CIRCLE   0x0020
#define CROSS    0x0040
#define SQUARE   0x0080

u16 easy_short_1[] = {RIGHT, 0};
u16 easy_short_2[] = {UP, DOWN, 0};
u16 easy_short_3[] = {RIGHT, DOWN, 0};
u16 easy_short_4[] = {DOWN, DOWN, 0};
u16 easy_short_5[] = {LEFT, DOWN, 0};
u16 easy_short_6[] = {DOWN, RIGHT, DOWN, 0};
u16 easy_short_7[] = {UP, RIGHT, 0};
u16 easy_short_8[] = {DOWN, UP, 0};
u16 easy_short_9[] = {LEFT, RIGHT, 0};
u16 easy_short_10[] = {UP, LEFT, LEFT, 0};
u16 easy_short_11[] = {DOWN, RIGHT, RIGHT, 0};
u16 easy_short_12[] = {UP, UP, RIGHT, 0};
u16 easy_short_13[] = {UP, DOWN, LEFT, 0};
u16 easy_short_14[] = {RIGHT, DOWN, RIGHT, 0};
u16 easy_short_15[] = {RIGHT, RIGHT, LEFT, 0};
u16 easy_short_16[] = {LEFT, DOWN, UP, 0};
u16 easy_short_17[] = {LEFT, RIGHT, RIGHT, 0};
u16 easy_short_18[] = {LEFT, DOWN, DOWN, 0};
u16 easy_short_19[] = {DOWN, LEFT, UP, 0};
u16 easy_short_20[] = {RIGHT, LEFT, RIGHT, 0};
u16 easy_short_21[] = {RIGHT, UP, DOWN, 0};
u16 easy_short_22[] = {RIGHT, DOWN, UP, 0};
u16 easy_short_23[] = {RIGHT, DOWN, LEFT, 0};
u16 easy_short_24[] = {UP, DOWN, UP, 0};
u16 easy_short_25[] = {UP, RIGHT, DOWN, 0};
u16 easy_short_26[] = {UP, DOWN, DOWN, RIGHT, 0};
u16 easy_short_27[] = {RIGHT, LEFT, DOWN, 0};
u16 easy_short_28[] = {DOWN, RIGHT, RIGHT, UP, 0};
u16 easy_short_29[] = {RIGHT, DOWN, UP, LEFT, 0};
u16 easy_short_30[] = {DOWN, UP, RIGHT, UP, 0};
u16 easy_short_31[] = {DOWN, DOWN, LEFT, RIGHT, 0};
u16 easy_short_32[] = {LEFT, RIGHT, UP, UP, 0};
u16 easy_short_33[] = {UP, RIGHT, LEFT, DOWN, 0};
u16 easy_short_34[] = {UP, LEFT, UP, RIGHT, 0};
u16 easy_short_35[] = {DOWN, UP, DOWN, RIGHT, 0};
u16 easy_short_36[] = {RIGHT, UP, DOWN, DOWN, 0};
u16 easy_short_37[] = {RIGHT, RIGHT, UP, LEFT, 0};
u16 easy_short_38[] = {LEFT, RIGHT, DOWN, RIGHT, 0};
u16 easy_short_39[] = {UP, LEFT, LEFT, RIGHT, 0};
u16 easy_short_40[] = {RIGHT, LEFT, UP, DOWN, 0};
u16 easy_short_41[] = {RIGHT, DOWN, UP, DOWN, UP, 0};
u16 easy_short_42[] = {LEFT, UP, DOWN, RIGHT, LEFT, 0};
u16 easy_long_2[] = {UP, DOWN, 0};
u16 easy_long_1[] = {RIGHT, LEFT, 0};
u16 easy_long_0[] = {LEFT, RIGHT, DOWN, 0};
u16 easy_long_13[] = {RIGHT, UP, 0};
u16 easy_long_14[] = {UP, LEFT, 0};
u16 easy_long_11[] = {LEFT, LEFT, 0};
u16 easy_long_12[] = {RIGHT, RIGHT, 0};
u16 easy_long_9[] = {RIGHT, RIGHT, DOWN, 0};
u16 easy_long_10[] = {DOWN, LEFT, LEFT, 0};
u16 easy_long_7[] = {LEFT, LEFT, LEFT, 0};
u16 easy_long_8[] = {RIGHT, RIGHT, RIGHT, 0};
u16 easy_long_5[] = {DOWN, RIGHT, LEFT, 0};
u16 easy_long_6[] = {RIGHT, LEFT, UP, 0};
u16 easy_long_3[] = {DOWN, UP, DOWN, 0};
u16 easy_long_4[] = {RIGHT, UP, LEFT, 0};
u16 easy_long_27[] = {LEFT, DOWN, 0};
u16 easy_long_28[] = {RIGHT, DOWN, 0};
u16 easy_long_29[] = {LEFT, UP, 0};
u16 easy_long_30[] = {DOWN, RIGHT, 0};
u16 easy_long_23[] = {UP, DOWN, DOWN, 0};
u16 easy_long_24[] = {LEFT, DOWN, LEFT, 0};
u16 easy_long_25[] = {UP, LEFT, RIGHT, 0};
u16 easy_long_26[] = {UP, LEFT, DOWN, 0};
u16 easy_long_19[] = {RIGHT, UP, UP, LEFT, 0};
u16 easy_long_20[] = {LEFT, RIGHT, LEFT, DOWN, 0};
u16 easy_long_21[] = {UP, RIGHT, LEFT, LEFT, 0};
u16 easy_long_22[] = {UP, DOWN, UP, UP, 0};
u16 easy_long_15[] = {RIGHT, UP, LEFT, UP, 0};
u16 easy_long_16[] = {UP, DOWN, LEFT, DOWN, 0};
u16 easy_long_17[] = {RIGHT, UP, UP, DOWN, 0};
u16 easy_long_18[] = {DOWN, UP, DOWN, UP, LEFT, 0};
u16 normal_short_1[] = {CROSS, 0};
u16 normal_short_2[] = {CIRCLE, LEFT, RIGHT, 0};
u16 normal_short_3[] = {CIRCLE, UP, DOWN, 0};
u16 normal_short_4[] = {CIRCLE, UP, RIGHT, RIGHT, 0};
u16 normal_short_5[] = {CIRCLE, RIGHT, 0};
u16 normal_short_6[] = {CROSS, DOWN, DOWN, 0};
u16 normal_short_7[] = {CIRCLE, RIGHT, LEFT, 0};
u16 normal_short_8[] = {CROSS, UP, RIGHT, RIGHT, 0};
u16 normal_short_9[] = {CIRCLE, LEFT, UP, DOWN, 0};
u16 normal_short_10[] = {CROSS, DOWN, DOWN, DOWN, 0};
u16 normal_short_11[] = {CIRCLE, UP, RIGHT, 0};
u16 normal_short_12[] = {CIRCLE, DOWN, DOWN, 0};
u16 normal_short_13[] = {CIRCLE, UP, LEFT, LEFT, 0};
u16 normal_short_14[] = {CIRCLE, DOWN, DOWN, DOWN, 0};
u16 normal_short_15[] = {CIRCLE, UP, UP, RIGHT, 0};
u16 normal_short_16[] = {CROSS, DOWN, RIGHT, DOWN, RIGHT, 0};
u16 normal_short_17[] = {CROSS, DOWN, LEFT, 0};
u16 normal_short_18[] = {CIRCLE, RIGHT, UP, 0};
u16 normal_short_19[] = {CROSS, UP, DOWN, DOWN, 0};
u16 normal_short_20[] = {CROSS, RIGHT, RIGHT, UP, 0};
u16 normal_short_21[] = {CROSS, LEFT, DOWN, DOWN, LEFT, 0};
u16 normal_short_22[] = {CIRCLE, UP, DOWN, LEFT, LEFT, 0};
u16 normal_short_23[] = {CROSS, LEFT, RIGHT, DOWN, 0};
u16 normal_short_24[] = {CIRCLE, DOWN, UP, DOWN, 0};
u16 normal_short_25[] = {CROSS, UP, LEFT, UP, 0};
u16 normal_short_26[] = {CIRCLE, DOWN, DOWN, RIGHT, DOWN, 0};
u16 normal_short_27[] = {CIRCLE, RIGHT, UP, UP, LEFT, 0};
u16 normal_short_28[] = {CROSS, RIGHT, RIGHT, RIGHT, UP, 0};
u16 normal_short_29[] = {CIRCLE, LEFT, LEFT, LEFT, UP, 0};
u16 normal_short_30[] = {CROSS, UP, UP, UP, DOWN, DOWN, 0};
u16 normal_short_31[] = {CIRCLE, LEFT, LEFT, RIGHT, 0};
u16 normal_short_32[] = {CIRCLE, UP, UP, RIGHT, DOWN, 0};
u16 normal_short_33[] = {CIRCLE, LEFT, LEFT, UP, LEFT, 0};
u16 normal_short_34[] = {CIRCLE, RIGHT, RIGHT, DOWN, LEFT, 0};
u16 normal_short_35[] = {CROSS, RIGHT, LEFT, DOWN, DOWN, DOWN, 0};
u16 normal_short_36[] = {CIRCLE, RIGHT, RIGHT, LEFT, LEFT, UP, 0};
u16 normal_short_37[] = {CROSS, DOWN, RIGHT, UP, LEFT, 0};
u16 normal_short_38[] = {CIRCLE, DOWN, RIGHT, LEFT, RIGHT, LEFT, 0};
u16 normal_short_39[] = {CIRCLE, LEFT, LEFT, LEFT, LEFT, DOWN, 0};
u16 normal_short_40[] = {CROSS, DOWN, LEFT, UP, DOWN, DOWN, 0};
u16 normal_short_41[] = {CROSS, UP, DOWN, UP, DOWN, UP, 0};
u16 normal_short_42[] = {CROSS, RIGHT, UP, DOWN, UP, DOWN, 0};
u16 normal_long_2[] = {CROSS, 0};
u16 normal_long_1[] = {CROSS, RIGHT, 0};
u16 normal_long_0[] = {CROSS, UP, RIGHT, 0};
u16 normal_long_13[] = {CROSS, RIGHT, RIGHT, RIGHT, 0};
u16 normal_long_14[] = {CROSS, RIGHT, DOWN, RIGHT, 0};
u16 normal_long_11[] = {CIRCLE, UP, UP, UP, 0};
u16 normal_long_12[] = {CIRCLE, RIGHT, LEFT, UP, 0};
u16 normal_long_9[] = {CROSS, UP, LEFT, DOWN, 0};
u16 normal_long_10[] = {CROSS, UP, UP, RIGHT, 0};
u16 normal_long_7[] = {CIRCLE, LEFT, DOWN, RIGHT, 0};
u16 normal_long_8[] = {CIRCLE, RIGHT, RIGHT, UP, 0};
u16 normal_long_5[] = {CROSS, RIGHT, LEFT, DOWN, RIGHT, 0};
u16 normal_long_6[] = {CROSS, RIGHT, DOWN, LEFT, UP, 0};
u16 normal_long_3[] = {CIRCLE, LEFT, DOWN, LEFT, DOWN, 0};
u16 normal_long_4[] = {CIRCLE, LEFT, DOWN, DOWN, LEFT, 0};
u16 normal_long_27[] = {CROSS, DOWN, UP, DOWN, 0};
u16 normal_long_28[] = {CIRCLE, LEFT, LEFT, 0};
u16 normal_long_29[] = {CROSS, DOWN, 0};
u16 normal_long_30[] = {CROSS, RIGHT, DOWN, RIGHT, DOWN, RIGHT, 0};
u16 normal_long_23[] = {CIRCLE, RIGHT, DOWN, 0};
u16 normal_long_24[] = {CROSS, UP, UP, 0};
u16 normal_long_25[] = {CROSS, LEFT, 0};
u16 normal_long_26[] = {CROSS, UP, LEFT, UP, LEFT, UP, 0};
u16 normal_long_19[] = {CIRCLE, LEFT, UP, LEFT, 0};
u16 normal_long_20[] = {CROSS, RIGHT, LEFT, RIGHT, 0};
u16 normal_long_21[] = {CIRCLE, DOWN, 0};
u16 normal_long_22[] = {CIRCLE, LEFT, RIGHT, LEFT, RIGHT, LEFT, 0};
u16 normal_long_15[] = {CROSS, RIGHT, LEFT, 0};
u16 normal_long_16[] = {CIRCLE, LEFT, 0};
u16 normal_long_17[] = {CROSS, DOWN, RIGHT, LEFT, RIGHT, LEFT, 0};
u16 normal_long_18[] = {CIRCLE, DOWN, UP, DOWN, UP, DOWN, 0};
u16 easy_short_0[] = {0};
u16 mix_short_1[] = {CIRCLE, 0};
u16 mix_short_2[] = {SQUARE, DOWN, 0};
u16 mix_short_3[] = {TRIANGLE, DOWN, DOWN, 0};
u16 mix_short_4[] = {SQUARE, LEFT, UP, 0};
u16 mix_short_5[] = {CROSS, 0};
u16 mix_short_6[] = {TRIANGLE, UP, 0};
u16 mix_short_7[] = {CROSS, RIGHT, UP, 0};
u16 mix_short_8[] = {SQUARE, TRIANGLE, UP, UP, 0};
u16 mix_short_9[] = {CIRCLE, SQUARE, RIGHT, RIGHT, 0};
u16 mix_short_10[] = {TRIANGLE, CROSS, RIGHT, LEFT, 0};
u16 mix_short_11[] = {CROSS, UP, 0};
u16 mix_short_12[] = {SQUARE, LEFT, LEFT, 0};
u16 mix_short_13[] = {SQUARE, SQUARE, UP, LEFT, 0};
u16 mix_short_14[] = {TRIANGLE, CIRCLE, UP, DOWN, 0};
u16 mix_short_15[] = {SQUARE, CIRCLE, CIRCLE, LEFT, UP, 0};
u16 mix_short_16[] = {TRIANGLE, SQUARE, SQUARE, TRIANGLE, RIGHT, RIGHT, 0};
u16 mix_short_17[] = {CIRCLE, DOWN, DOWN, 0};
u16 mix_short_18[] = {TRIANGLE, DOWN, UP, 0};
u16 mix_short_19[] = {TRIANGLE, SQUARE, RIGHT, RIGHT, 0};
u16 mix_short_20[] = {CROSS, SQUARE, DOWN, LEFT, 0};
u16 mix_short_21[] = {TRIANGLE, CROSS, CROSS, UP, LEFT, 0};
u16 mix_short_22[] = {CIRCLE, CIRCLE, SQUARE, SQUARE, UP, LEFT, 0};
u16 mix_short_23[] = {CIRCLE, CIRCLE, DOWN, UP, 0};
u16 mix_short_24[] = {TRIANGLE, SQUARE, UP, LEFT, 0};
u16 mix_short_25[] = {SQUARE, CIRCLE, RIGHT, LEFT, 0};
u16 mix_short_26[] = {CIRCLE, TRIANGLE, LEFT, RIGHT, 0};
u16 mix_short_27[] = {TRIANGLE, CIRCLE, CIRCLE, UP, DOWN, 0};
u16 mix_short_28[] = {TRIANGLE, CIRCLE, CIRCLE, SQUARE, RIGHT, RIGHT, 0};
u16 mix_short_29[] = {TRIANGLE, CIRCLE, TRIANGLE, CIRCLE, UP, LEFT, 0};
u16 mix_short_30[] = {TRIANGLE, SQUARE, TRIANGLE, SQUARE, DOWN, RIGHT, 0};
u16 mix_short_31[] = {SQUARE, CIRCLE, DOWN, LEFT, 0};
u16 mix_short_32[] = {CROSS, TRIANGLE, LEFT, RIGHT, 0};
u16 mix_short_33[] = {TRIANGLE, TRIANGLE, CROSS, LEFT, RIGHT, 0};
u16 mix_short_34[] = {TRIANGLE, CROSS, CROSS, CIRCLE, RIGHT, UP, 0};
u16 mix_short_35[] = {CIRCLE, CIRCLE, TRIANGLE, SQUARE, RIGHT, RIGHT, 0};
u16 mix_short_36[] = {CIRCLE, TRIANGLE, CIRCLE, TRIANGLE, LEFT, UP, 0};
u16 mix_short_37[] = {SQUARE, CROSS, SQUARE, DOWN, UP, 0};
u16 mix_short_38[] = {CROSS, SQUARE, SQUARE, CIRCLE, RIGHT, LEFT, 0};
u16 mix_short_39[] = {SQUARE, TRIANGLE, SQUARE, TRIANGLE, LEFT, UP, 0};
u16 mix_short_40[] = {SQUARE, CROSS, SQUARE, CROSS, UP, RIGHT, 0};
u16 mix_short_41[] = {CROSS, CROSS, TRIANGLE, TRIANGLE, DOWN, LEFT, 0};
u16 mix_short_42[] = {SQUARE, CIRCLE, SQUARE, CIRCLE, DOWN, RIGHT, 0};
u16 mix_long_2[] = {SQUARE, RIGHT, SQUARE, 0};
u16 mix_long_1[] = {TRIANGLE, LEFT, TRIANGLE, 0};
u16 mix_long_0[] = {CIRCLE, LEFT, CIRCLE, LEFT, 0};
u16 mix_long_13[] = {SQUARE, CROSS, SQUARE, 0};
u16 mix_long_14[] = {CIRCLE, UP, CIRCLE, 0};
u16 mix_long_11[] = {TRIANGLE, DOWN, TRIANGLE, 0};
u16 mix_long_12[] = {SQUARE, LEFT, SQUARE, 0};
u16 mix_long_9[] = {CROSS, UP, CROSS, UP, 0};
u16 mix_long_10[] = {CIRCLE, RIGHT, CIRCLE, RIGHT, 0};
u16 mix_long_7[] = {SQUARE, DOWN, SQUARE, DOWN, 0};
u16 mix_long_8[] = {CROSS, TRIANGLE, CROSS, TRIANGLE, 0};
u16 mix_long_5[] = {TRIANGLE, UP, TRIANGLE, UP, TRIANGLE, 0};
u16 mix_long_6[] = {CROSS, LEFT, CROSS, LEFT, CROSS, 0};
u16 mix_long_3[] = {CROSS, CIRCLE, CROSS, CIRCLE, CROSS, CIRCLE, 0};
u16 mix_long_4[] = {CIRCLE, CROSS, CIRCLE, CROSS, CIRCLE, CROSS, 0};
u16 mix_long_27[] = {CIRCLE, DOWN, CIRCLE, 0};
u16 mix_long_28[] = {CROSS, LEFT, CROSS, 0};
u16 mix_long_29[] = {TRIANGLE, DOWN, TRIANGLE, DOWN, 0};
u16 mix_long_30[] = {TRIANGLE, SQUARE, TRIANGLE, SQUARE, 0};
u16 mix_long_23[] = {SQUARE, DOWN, SQUARE, 0};
u16 mix_long_24[] = {SQUARE, TRIANGLE, SQUARE, TRIANGLE, 0};
u16 mix_long_25[] = {CROSS, DOWN, CROSS, DOWN, CROSS, 0};
u16 mix_long_26[] = {SQUARE, LEFT, SQUARE, LEFT, SQUARE, 0};
u16 mix_long_19[] = {TRIANGLE, CIRCLE, TRIANGLE, CIRCLE, 0};
u16 mix_long_20[] = {SQUARE, UP, SQUARE, UP, SQUARE, 0};
u16 mix_long_21[] = {CIRCLE, RIGHT, CIRCLE, RIGHT, CIRCLE, RIGHT, 0};
u16 mix_long_22[] = {CROSS, UP, CROSS, UP, CROSS, UP, CROSS, 0};
u16 mix_long_15[] = {CIRCLE, UP, CIRCLE, UP, CIRCLE, 0};
u16 mix_long_16[] = {SQUARE, RIGHT, SQUARE, RIGHT, SQUARE, 0};
u16 mix_long_17[] = {TRIANGLE, UP, TRIANGLE, UP, TRIANGLE, UP, 0};
u16 mix_long_18[] = {SQUARE, LEFT, SQUARE, LEFT, SQUARE, LEFT, SQUARE, 0};

u16 *columbo_easy_short[43] = {  /* ovl+0x20D0 */
    easy_short_0, easy_short_1, easy_short_2, easy_short_3, easy_short_4, easy_short_5, easy_short_6, easy_short_7,
    easy_short_8, easy_short_9, easy_short_10, easy_short_11, easy_short_12, easy_short_13, easy_short_14,
    easy_short_15, easy_short_16, easy_short_17, easy_short_18, easy_short_19, easy_short_20, easy_short_21,
    easy_short_22, easy_short_23, easy_short_24, easy_short_25, easy_short_26, easy_short_27, easy_short_28,
    easy_short_29, easy_short_30, easy_short_31, easy_short_32, easy_short_33, easy_short_34, easy_short_35,
    easy_short_36, easy_short_37, easy_short_38, easy_short_39, easy_short_40, easy_short_41, easy_short_42,
};

u16 *columbo_easy_long[31] = {  /* ovl+0x217C */
    easy_long_0, easy_long_1, easy_long_2, easy_long_3, easy_long_4, easy_long_5, easy_long_6, easy_long_7,
    easy_long_8, easy_long_9, easy_long_10, easy_long_11, easy_long_12, easy_long_13, easy_long_14, easy_long_15,
    easy_long_16, easy_long_17, easy_long_18, easy_long_19, easy_long_20, easy_long_21, easy_long_22, easy_long_23,
    easy_long_24, easy_long_25, easy_long_26, easy_long_27, easy_long_28, easy_long_29, easy_long_30,
};

u16 *columbo_normal_short[43] = {  /* ovl+0x21F8 */
    easy_short_0, normal_short_1, normal_short_2, normal_short_3, normal_short_4, normal_short_5, normal_short_6,
    normal_short_7, normal_short_8, normal_short_9, normal_short_10, normal_short_11, normal_short_12,
    normal_short_13, normal_short_14, normal_short_15, normal_short_16, normal_short_17, normal_short_18,
    normal_short_19, normal_short_20, normal_short_21, normal_short_22, normal_short_23, normal_short_24,
    normal_short_25, normal_short_26, normal_short_27, normal_short_28, normal_short_29, normal_short_30,
    normal_short_31, normal_short_32, normal_short_33, normal_short_34, normal_short_35, normal_short_36,
    normal_short_37, normal_short_38, normal_short_39, normal_short_40, normal_short_41, normal_short_42,
};

u16 *columbo_normal_long[31] = {  /* ovl+0x22A4 */
    normal_long_0, normal_long_1, normal_long_2, normal_long_3, normal_long_4, normal_long_5, normal_long_6,
    normal_long_7, normal_long_8, normal_long_9, normal_long_10, normal_long_11, normal_long_12, normal_long_13,
    normal_long_14, normal_long_15, normal_long_16, normal_long_17, normal_long_18, normal_long_19, normal_long_20,
    normal_long_21, normal_long_22, normal_long_23, normal_long_24, normal_long_25, normal_long_26, normal_long_27,
    normal_long_28, normal_long_29, normal_long_30,
};

u16 *columbo_mix_short[43] = {  /* ovl+0x2320 */
    easy_short_0, mix_short_1, mix_short_2, mix_short_3, mix_short_4, mix_short_5, mix_short_6, mix_short_7,
    mix_short_8, mix_short_9, mix_short_10, mix_short_11, mix_short_12, mix_short_13, mix_short_14, mix_short_15,
    mix_short_16, mix_short_17, mix_short_18, mix_short_19, mix_short_20, mix_short_21, mix_short_22, mix_short_23,
    mix_short_24, mix_short_25, mix_short_26, mix_short_27, mix_short_28, mix_short_29, mix_short_30, mix_short_31,
    mix_short_32, mix_short_33, mix_short_34, mix_short_35, mix_short_36, mix_short_37, mix_short_38, mix_short_39,
    mix_short_40, mix_short_41, mix_short_42,
};

u16 *columbo_mix_long[31] = {  /* ovl+0x23CC */
    mix_long_0, mix_long_1, mix_long_2, mix_long_3, mix_long_4, mix_long_5, mix_long_6, mix_long_7, mix_long_8,
    mix_long_9, mix_long_10, mix_long_11, mix_long_12, mix_long_13, mix_long_14, mix_long_15, mix_long_16,
    mix_long_17, mix_long_18, mix_long_19, mix_long_20, mix_long_21, mix_long_22, mix_long_23, mix_long_24,
    mix_long_25, mix_long_26, mix_long_27, mix_long_28, mix_long_29, mix_long_30,
};
