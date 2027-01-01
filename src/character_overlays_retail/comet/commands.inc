/*
 * commands.inc -- the command lists of Comet's moves, and the six tables that name them (data.c includes this file).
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

u16 easy_short_1[] = {UP, 0};
u16 easy_short_2[] = {UP, DOWN, 0};
u16 easy_short_3[] = {LEFT, LEFT, 0};
u16 easy_short_4[] = {UP, UP, UP, 0};
u16 easy_short_5[] = {UP, UP, 0};
u16 easy_short_6[] = {UP, LEFT, 0};
u16 easy_short_7[] = {UP, RIGHT, 0};
u16 easy_short_8[] = {DOWN, DOWN, 0};
u16 easy_short_9[] = {RIGHT, RIGHT, 0};
u16 easy_short_10[] = {LEFT, LEFT, LEFT, 0};
u16 easy_short_11[] = {RIGHT, DOWN, 0};
u16 easy_short_12[] = {LEFT, DOWN, 0};
u16 easy_short_13[] = {RIGHT, UP, 0};
u16 easy_short_14[] = {DOWN, UP, 0};
u16 easy_short_15[] = {RIGHT, LEFT, 0};
u16 easy_short_16[] = {UP, DOWN, UP, 0};
u16 easy_short_17[] = {DOWN, LEFT, 0};
u16 easy_short_18[] = {DOWN, RIGHT, 0};
u16 easy_short_19[] = {RIGHT, RIGHT, RIGHT, 0};
u16 easy_short_20[] = {UP, DOWN, DOWN, 0};
u16 easy_short_21[] = {DOWN, DOWN, DOWN, 0};
u16 easy_short_22[] = {UP, RIGHT, LEFT, 0};
u16 easy_short_23[] = {LEFT, RIGHT, 0};
u16 easy_short_24[] = {UP, UP, DOWN, 0};
u16 easy_short_25[] = {UP, LEFT, LEFT, 0};
u16 easy_short_26[] = {RIGHT, DOWN, DOWN, 0};
u16 easy_short_27[] = {DOWN, RIGHT, RIGHT, 0};
u16 easy_short_28[] = {RIGHT, RIGHT, UP, 0};
u16 easy_short_29[] = {RIGHT, DOWN, LEFT, 0};
u16 easy_short_30[] = {RIGHT, UP, LEFT, 0};
u16 easy_short_31[] = {UP, UP, UP, UP, 0};
u16 easy_short_32[] = {RIGHT, RIGHT, LEFT, LEFT, 0};
u16 easy_short_33[] = {DOWN, DOWN, DOWN, DOWN, 0};
u16 easy_short_34[] = {UP, UP, UP, LEFT, 0};
u16 easy_short_35[] = {UP, UP, DOWN, DOWN, 0};
u16 easy_short_36[] = {DOWN, DOWN, RIGHT, RIGHT, 0};
u16 easy_short_37[] = {UP, UP, UP, RIGHT, 0};
u16 easy_short_38[] = {LEFT, LEFT, LEFT, DOWN, 0};
u16 easy_short_39[] = {RIGHT, RIGHT, RIGHT, DOWN, 0};
u16 easy_short_40[] = {UP, DOWN, DOWN, LEFT, 0};
u16 easy_short_41[] = {UP, DOWN, RIGHT, RIGHT, 0};
u16 easy_short_42[] = {UP, RIGHT, DOWN, LEFT, 0};
u16 easy_long_2[] = {RIGHT, LEFT, UP, 0};
u16 easy_long_1[] = {DOWN, LEFT, RIGHT, 0};
u16 easy_long_0[] = {DOWN, RIGHT, LEFT, 0};
u16 easy_long_13[] = {LEFT, 0};
u16 easy_long_14[] = {DOWN, UP, UP, 0};
u16 easy_long_11[] = {LEFT, LEFT, LEFT, 0};
u16 easy_long_12[] = {RIGHT, RIGHT, RIGHT, 0};
u16 easy_long_9[] = {UP, DOWN, UP, 0};
u16 easy_long_10[] = {DOWN, UP, DOWN, 0};
u16 easy_long_7[] = {RIGHT, RIGHT, RIGHT, UP, 0};
u16 easy_long_8[] = {LEFT, LEFT, LEFT, UP, 0};
u16 easy_long_5[] = {DOWN, UP, DOWN, UP, 0};
u16 easy_long_6[] = {UP, DOWN, UP, DOWN, 0};
u16 easy_long_3[] = {DOWN, UP, DOWN, LEFT, 0};
u16 easy_long_4[] = {UP, DOWN, RIGHT, DOWN, 0};
u16 easy_long_27[] = {RIGHT, 0};
u16 easy_long_28[] = {UP, DOWN, 0};
u16 easy_long_29[] = {UP, RIGHT, RIGHT, 0};
u16 easy_long_30[] = {LEFT, DOWN, DOWN, 0};
u16 easy_long_23[] = {UP, UP, 0};
u16 easy_long_24[] = {RIGHT, DOWN, 0};
u16 easy_long_25[] = {DOWN, DOWN, 0};
u16 easy_long_26[] = {UP, UP, UP, 0};
u16 easy_long_19[] = {DOWN, UP, 0};
u16 easy_long_20[] = {DOWN, LEFT, 0};
u16 easy_long_21[] = {LEFT, LEFT, UP, 0};
u16 easy_long_22[] = {LEFT, LEFT, UP, DOWN, 0};
u16 easy_long_15[] = {DOWN, DOWN, LEFT, 0};
u16 easy_long_16[] = {UP, RIGHT, UP, UP, 0};
u16 easy_long_17[] = {UP, UP, RIGHT, DOWN, 0};
u16 easy_long_18[] = {UP, RIGHT, LEFT, DOWN, 0};
u16 normal_short_1[] = {CIRCLE, 0};
u16 normal_short_2[] = {CIRCLE, LEFT, UP, 0};
u16 normal_short_3[] = {CROSS, UP, RIGHT, 0};
u16 normal_short_4[] = {CIRCLE, UP, RIGHT, DOWN, 0};
u16 normal_short_5[] = {CROSS, DOWN, 0};
u16 normal_short_6[] = {CIRCLE, DOWN, LEFT, 0};
u16 normal_short_7[] = {CIRCLE, DOWN, RIGHT, 0};
u16 normal_short_8[] = {CROSS, RIGHT, DOWN, LEFT, 0};
u16 normal_short_9[] = {CROSS, DOWN, LEFT, UP, 0};
u16 normal_short_10[] = {CIRCLE, LEFT, UP, RIGHT, 0};
u16 normal_short_11[] = {CIRCLE, UP, RIGHT, 0};
u16 normal_short_12[] = {CROSS, LEFT, RIGHT, DOWN, 0};
u16 normal_short_13[] = {CROSS, RIGHT, DOWN, RIGHT, 0};
u16 normal_short_14[] = {CIRCLE, LEFT, UP, LEFT, 0};
u16 normal_short_15[] = {CIRCLE, LEFT, DOWN, RIGHT, 0};
u16 normal_short_16[] = {CROSS, DOWN, RIGHT, UP, 0};
u16 normal_short_17[] = {CROSS, UP, DOWN, UP, 0};
u16 normal_short_18[] = {CIRCLE, DOWN, RIGHT, DOWN, 0};
u16 normal_short_19[] = {CIRCLE, DOWN, UP, LEFT, 0};
u16 normal_short_20[] = {CROSS, RIGHT, LEFT, UP, 0};
u16 normal_short_21[] = {CROSS, UP, DOWN, UP, DOWN, 0};
u16 normal_short_22[] = {CIRCLE, RIGHT, LEFT, RIGHT, LEFT, 0};
u16 normal_short_23[] = {CIRCLE, UP, RIGHT, LEFT, 0};
u16 normal_short_24[] = {CROSS, DOWN, LEFT, RIGHT, 0};
u16 normal_short_25[] = {CROSS, LEFT, UP, RIGHT, 0};
u16 normal_short_26[] = {CIRCLE, DOWN, LEFT, LEFT, DOWN, 0};
u16 normal_short_27[] = {CIRCLE, RIGHT, DOWN, DOWN, RIGHT, 0};
u16 normal_short_28[] = {CROSS, UP, LEFT, LEFT, UP, 0};
u16 normal_short_29[] = {CROSS, RIGHT, DOWN, RIGHT, DOWN, 0};
u16 normal_short_30[] = {CIRCLE, UP, LEFT, UP, UP, LEFT, 0};
u16 normal_short_31[] = {CIRCLE, RIGHT, DOWN, UP, 0};
u16 normal_short_32[] = {CROSS, LEFT, DOWN, UP, LEFT, 0};
u16 normal_short_33[] = {CROSS, LEFT, UP, UP, RIGHT, 0};
u16 normal_short_34[] = {CIRCLE, UP, RIGHT, RIGHT, DOWN, 0};
u16 normal_short_35[] = {CIRCLE, LEFT, LEFT, DOWN, RIGHT, RIGHT, 0};
u16 normal_short_36[] = {CROSS, DOWN, DOWN, RIGHT, UP, UP, 0};
u16 normal_short_37[] = {CIRCLE, RIGHT, UP, LEFT, DOWN, 0};
u16 normal_short_38[] = {CROSS, UP, LEFT, DOWN, RIGHT, UP, 0};
u16 normal_short_39[] = {CROSS, LEFT, DOWN, RIGHT, UP, RIGHT, 0};
u16 normal_short_40[] = {CIRCLE, DOWN, LEFT, UP, LEFT, DOWN, 0};
u16 normal_short_41[] = {CIRCLE, DOWN, RIGHT, UP, DOWN, LEFT, 0};
u16 normal_short_42[] = {CIRCLE, LEFT, DOWN, LEFT, RIGHT, UP, 0};
u16 normal_long_2[] = {CIRCLE, UP, 0};
u16 normal_long_1[] = {CROSS, LEFT, RIGHT, 0};
u16 normal_long_0[] = {CIRCLE, DOWN, UP, DOWN, 0};
u16 normal_long_13[] = {CIRCLE, RIGHT, RIGHT, 0};
u16 normal_long_14[] = {CROSS, DOWN, UP, 0};
u16 normal_long_11[] = {CROSS, LEFT, LEFT, DOWN, 0};
u16 normal_long_12[] = {CIRCLE, RIGHT, RIGHT, UP, 0};
u16 normal_long_9[] = {CIRCLE, LEFT, RIGHT, LEFT, 0};
u16 normal_long_10[] = {CROSS, DOWN, UP, DOWN, 0};
u16 normal_long_7[] = {CROSS, UP, DOWN, DOWN, UP, 0};
u16 normal_long_8[] = {CIRCLE, RIGHT, LEFT, LEFT, RIGHT, 0};
u16 normal_long_5[] = {CIRCLE, UP, RIGHT, LEFT, DOWN, 0};
u16 normal_long_6[] = {CROSS, LEFT, UP, DOWN, RIGHT, 0};
u16 normal_long_3[] = {CROSS, LEFT, DOWN, RIGHT, DOWN, LEFT, 0};
u16 normal_long_4[] = {CIRCLE, UP, RIGHT, DOWN, RIGHT, UP, 0};
u16 normal_long_27[] = {CROSS, UP, UP, 0};
u16 normal_long_28[] = {CIRCLE, DOWN, DOWN, UP, 0};
u16 normal_long_29[] = {CROSS, RIGHT, RIGHT, LEFT, 0};
u16 normal_long_30[] = {CIRCLE, RIGHT, LEFT, DOWN, 0};
u16 normal_long_23[] = {CIRCLE, DOWN, RIGHT, DOWN, 0};
u16 normal_long_24[] = {CROSS, UP, LEFT, UP, 0};
u16 normal_long_25[] = {CIRCLE, DOWN, UP, RIGHT, 0};
u16 normal_long_26[] = {CROSS, DOWN, LEFT, RIGHT, UP, 0};
u16 normal_long_19[] = {CROSS, RIGHT, UP, LEFT, 0};
u16 normal_long_20[] = {CIRCLE, LEFT, DOWN, RIGHT, 0};
u16 normal_long_21[] = {CROSS, UP, LEFT, RIGHT, UP, 0};
u16 normal_long_22[] = {CIRCLE, DOWN, UP, RIGHT, UP, DOWN, 0};
u16 normal_long_15[] = {CIRCLE, LEFT, DOWN, DOWN, RIGHT, 0};
u16 normal_long_16[] = {CROSS, DOWN, RIGHT, RIGHT, UP, 0};
u16 normal_long_17[] = {CROSS, LEFT, RIGHT, UP, UP, LEFT, 0};
u16 normal_long_18[] = {CIRCLE, DOWN, LEFT, UP, RIGHT, UP, 0};
u16 easy_short_0[] = {0};
u16 mix_short_1[] = {CIRCLE, 0};
u16 mix_short_2[] = {SQUARE, RIGHT, 0};
u16 mix_short_3[] = {TRIANGLE, UP, UP, 0};
u16 mix_short_4[] = {CIRCLE, LEFT, DOWN, 0};
u16 mix_short_5[] = {CROSS, RIGHT, DOWN, 0};
u16 mix_short_6[] = {TRIANGLE, UP, LEFT, 0};
u16 mix_short_7[] = {CIRCLE, LEFT, UP, 0};
u16 mix_short_8[] = {SQUARE, DOWN, RIGHT, 0};
u16 mix_short_9[] = {CROSS, UP, DOWN, 0};
u16 mix_short_10[] = {SQUARE, LEFT, RIGHT, 0};
u16 mix_short_11[] = {CIRCLE, CIRCLE, LEFT, LEFT, 0};
u16 mix_short_12[] = {CROSS, CROSS, RIGHT, RIGHT, 0};
u16 mix_short_13[] = {TRIANGLE, TRIANGLE, DOWN, RIGHT, 0};
u16 mix_short_14[] = {SQUARE, SQUARE, LEFT, DOWN, 0};
u16 mix_short_15[] = {CROSS, CIRCLE, RIGHT, RIGHT, 0};
u16 mix_short_16[] = {CIRCLE, CROSS, DOWN, DOWN, 0};
u16 mix_short_17[] = {TRIANGLE, CROSS, UP, UP, 0};
u16 mix_short_18[] = {SQUARE, CIRCLE, LEFT, LEFT, 0};
u16 mix_short_19[] = {SQUARE, CROSS, LEFT, DOWN, 0};
u16 mix_short_20[] = {CIRCLE, TRIANGLE, UP, LEFT, 0};
u16 mix_short_21[] = {CIRCLE, CIRCLE, RIGHT, UP, UP, 0};
u16 mix_short_22[] = {TRIANGLE, TRIANGLE, DOWN, DOWN, RIGHT, 0};
u16 mix_short_23[] = {CROSS, CROSS, LEFT, DOWN, DOWN, 0};
u16 mix_short_24[] = {SQUARE, SQUARE, RIGHT, DOWN, LEFT, 0};
u16 mix_short_25[] = {CIRCLE, TRIANGLE, UP, DOWN, DOWN, 0};
u16 mix_short_26[] = {CIRCLE, CIRCLE, CIRCLE, LEFT, LEFT, 0};
u16 mix_short_27[] = {CIRCLE, TRIANGLE, TRIANGLE, DOWN, LEFT, 0};
u16 mix_short_28[] = {SQUARE, CIRCLE, CIRCLE, UP, RIGHT, 0};
u16 mix_short_29[] = {CROSS, CIRCLE, CROSS, LEFT, LEFT, 0};
u16 mix_short_30[] = {TRIANGLE, SQUARE, TRIANGLE, UP, UP, 0};
u16 mix_short_31[] = {CROSS, CROSS, SQUARE, LEFT, UP, 0};
u16 mix_short_32[] = {TRIANGLE, TRIANGLE, CIRCLE, UP, DOWN, 0};
u16 mix_short_33[] = {CIRCLE, UP, CIRCLE, DOWN, DOWN, 0};
u16 mix_short_34[] = {TRIANGLE, UP, TRIANGLE, UP, RIGHT, 0};
u16 mix_short_35[] = {CROSS, UP, TRIANGLE, UP, UP, 0};
u16 mix_short_36[] = {TRIANGLE, CROSS, CIRCLE, DOWN, DOWN, 0};
u16 mix_short_37[] = {CROSS, CROSS, CROSS, LEFT, LEFT, LEFT, 0};
u16 mix_short_38[] = {CIRCLE, SQUARE, SQUARE, LEFT, LEFT, DOWN, 0};
u16 mix_short_39[] = {CROSS, CIRCLE, DOWN, CIRCLE, UP, UP, 0};
u16 mix_short_40[] = {TRIANGLE, CROSS, CIRCLE, DOWN, RIGHT, UP, 0};
u16 mix_short_41[] = {TRIANGLE, DOWN, UP, CIRCLE, CIRCLE, LEFT, LEFT, 0};
u16 mix_short_42[] = {SQUARE, LEFT, CROSS, RIGHT, CIRCLE, UP, RIGHT, 0};
u16 mix_long_2[] = {SQUARE, UP, 0};
u16 mix_long_1[] = {TRIANGLE, LEFT, RIGHT, RIGHT, 0};
u16 mix_long_0[] = {TRIANGLE, CIRCLE, DOWN, DOWN, 0};
u16 mix_long_13[] = {SQUARE, DOWN, RIGHT, 0};
u16 mix_long_14[] = {CIRCLE, DOWN, LEFT, UP, 0};
u16 mix_long_11[] = {CIRCLE, CIRCLE, LEFT, LEFT, 0};
u16 mix_long_12[] = {CROSS, TRIANGLE, DOWN, DOWN, 0};
u16 mix_long_9[] = {TRIANGLE, CROSS, RIGHT, UP, 0};
u16 mix_long_10[] = {CIRCLE, CROSS, CROSS, RIGHT, RIGHT, 0};
u16 mix_long_7[] = {SQUARE, TRIANGLE, TRIANGLE, LEFT, DOWN, 0};
u16 mix_long_8[] = {SQUARE, CROSS, CROSS, RIGHT, UP, LEFT, 0};
u16 mix_long_5[] = {CIRCLE, TRIANGLE, CIRCLE, RIGHT, LEFT, 0};
u16 mix_long_6[] = {SQUARE, SQUARE, CIRCLE, DOWN, LEFT, LEFT, 0};
u16 mix_long_3[] = {CROSS, CIRCLE, UP, CROSS, DOWN, UP, 0};
u16 mix_long_4[] = {SQUARE, CROSS, SQUARE, UP, UP, RIGHT, RIGHT, 0};
u16 mix_long_27[] = {TRIANGLE, LEFT, LEFT, 0};
u16 mix_long_28[] = {SQUARE, DOWN, UP, 0};
u16 mix_long_29[] = {SQUARE, SQUARE, LEFT, LEFT, 0};
u16 mix_long_30[] = {CROSS, CIRCLE, RIGHT, UP, 0};
u16 mix_long_23[] = {TRIANGLE, TRIANGLE, RIGHT, RIGHT, 0};
u16 mix_long_24[] = {SQUARE, TRIANGLE, UP, RIGHT, 0};
u16 mix_long_25[] = {SQUARE, SQUARE, DOWN, DOWN, DOWN, 0};
u16 mix_long_26[] = {CROSS, CIRCLE, DOWN, UP, LEFT, 0};
u16 mix_long_19[] = {SQUARE, RIGHT, UP, UP, UP, 0};
u16 mix_long_20[] = {CROSS, CIRCLE, DOWN, LEFT, LEFT, 0};
u16 mix_long_21[] = {CIRCLE, UP, CIRCLE, RIGHT, RIGHT, 0};
u16 mix_long_22[] = {SQUARE, LEFT, CROSS, DOWN, UP, 0};
u16 mix_long_15[] = {SQUARE, CIRCLE, CIRCLE, DOWN, DOWN, 0};
u16 mix_long_16[] = {CIRCLE, CIRCLE, CROSS, LEFT, DOWN, 0};
u16 mix_long_17[] = {CIRCLE, DOWN, SQUARE, SQUARE, UP, UP, 0};
u16 mix_long_18[] = {SQUARE, CROSS, UP, CROSS, CROSS, DOWN, DOWN, 0};

u16 *comet_easy_short[43] = {  /* ovl+0x5D3C */
    easy_short_0, easy_short_1, easy_short_2, easy_short_3, easy_short_4, easy_short_5, easy_short_6, easy_short_7,
    easy_short_8, easy_short_9, easy_short_10, easy_short_11, easy_short_12, easy_short_13, easy_short_14,
    easy_short_15, easy_short_16, easy_short_17, easy_short_18, easy_short_19, easy_short_20, easy_short_21,
    easy_short_22, easy_short_23, easy_short_24, easy_short_25, easy_short_26, easy_short_27, easy_short_28,
    easy_short_29, easy_short_30, easy_short_31, easy_short_32, easy_short_33, easy_short_34, easy_short_35,
    easy_short_36, easy_short_37, easy_short_38, easy_short_39, easy_short_40, easy_short_41, easy_short_42,
};

u16 *comet_easy_long[31] = {  /* ovl+0x5DE8 */
    easy_long_0, easy_long_1, easy_long_2, easy_long_3, easy_long_4, easy_long_5, easy_long_6, easy_long_7,
    easy_long_8, easy_long_9, easy_long_10, easy_long_11, easy_long_12, easy_long_13, easy_long_14, easy_long_15,
    easy_long_16, easy_long_17, easy_long_18, easy_long_19, easy_long_20, easy_long_21, easy_long_22, easy_long_23,
    easy_long_24, easy_long_25, easy_long_26, easy_long_27, easy_long_28, easy_long_29, easy_long_30,
};

u16 *comet_normal_short[43] = {  /* ovl+0x5E64 */
    easy_short_0, normal_short_1, normal_short_2, normal_short_3, normal_short_4, normal_short_5, normal_short_6,
    normal_short_7, normal_short_8, normal_short_9, normal_short_10, normal_short_11, normal_short_12, normal_short_13,
    normal_short_14, normal_short_15, normal_short_16, normal_short_17, normal_short_18, normal_short_19,
    normal_short_20, normal_short_21, normal_short_22, normal_short_23, normal_short_24, normal_short_25,
    normal_short_26, normal_short_27, normal_short_28, normal_short_29, normal_short_30, normal_short_31,
    normal_short_32, normal_short_33, normal_short_34, normal_short_35, normal_short_36, normal_short_37,
    normal_short_38, normal_short_39, normal_short_40, normal_short_41, normal_short_42,
};

u16 *comet_normal_long[31] = {  /* ovl+0x5F10 */
    normal_long_0, normal_long_1, normal_long_2, normal_long_3, normal_long_4, normal_long_5, normal_long_6,
    normal_long_7, normal_long_8, normal_long_9, normal_long_10, normal_long_11, normal_long_12, normal_long_13,
    normal_long_14, normal_long_15, normal_long_16, normal_long_17, normal_long_18, normal_long_19, normal_long_20,
    normal_long_21, normal_long_22, normal_long_23, normal_long_24, normal_long_25, normal_long_26, normal_long_27,
    normal_long_28, normal_long_29, normal_long_30,
};

u16 *comet_mix_short[43] = {  /* ovl+0x5F8C */
    easy_short_0, mix_short_1, mix_short_2, mix_short_3, mix_short_4, mix_short_5, mix_short_6, mix_short_7,
    mix_short_8, mix_short_9, mix_short_10, mix_short_11, mix_short_12, mix_short_13, mix_short_14, mix_short_15,
    mix_short_16, mix_short_17, mix_short_18, mix_short_19, mix_short_20, mix_short_21, mix_short_22, mix_short_23,
    mix_short_24, mix_short_25, mix_short_26, mix_short_27, mix_short_28, mix_short_29, mix_short_30, mix_short_31,
    mix_short_32, mix_short_33, mix_short_34, mix_short_35, mix_short_36, mix_short_37, mix_short_38, mix_short_39,
    mix_short_40, mix_short_41, mix_short_42,
};

u16 *comet_mix_long[31] = {  /* ovl+0x6038 */
    mix_long_0, mix_long_1, mix_long_2, mix_long_3, mix_long_4, mix_long_5, mix_long_6, mix_long_7, mix_long_8,
    mix_long_9, mix_long_10, mix_long_11, mix_long_12, mix_long_13, mix_long_14, mix_long_15, mix_long_16, mix_long_17,
    mix_long_18, mix_long_19, mix_long_20, mix_long_21, mix_long_22, mix_long_23, mix_long_24, mix_long_25,
    mix_long_26, mix_long_27, mix_long_28, mix_long_29, mix_long_30,
};
