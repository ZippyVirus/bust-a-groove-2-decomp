/*
 * commands.inc -- the command lists of Sushi Boy's moves, and the six tables that name them (data.c includes this file).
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
u16 easy_short_2[] = {UP, UP, 0};
u16 easy_short_3[] = {DOWN, DOWN, 0};
u16 easy_short_4[] = {RIGHT, RIGHT, UP, 0};
u16 easy_short_5[] = {DOWN, UP, 0};
u16 easy_short_6[] = {UP, DOWN, DOWN, 0};
u16 easy_short_7[] = {UP, UP, UP, 0};
u16 easy_short_8[] = {LEFT, LEFT, LEFT, 0};
u16 easy_short_9[] = {UP, RIGHT, RIGHT, 0};
u16 easy_short_10[] = {UP, UP, LEFT, 0};
u16 easy_short_11[] = {RIGHT, LEFT, LEFT, 0};
u16 easy_short_12[] = {DOWN, DOWN, RIGHT, 0};
u16 easy_short_13[] = {LEFT, LEFT, UP, 0};
u16 easy_short_14[] = {UP, LEFT, LEFT, 0};
u16 easy_short_15[] = {LEFT, DOWN, DOWN, 0};
u16 easy_short_16[] = {DOWN, LEFT, LEFT, 0};
u16 easy_short_17[] = {DOWN, RIGHT, RIGHT, 0};
u16 easy_short_18[] = {UP, UP, DOWN, 0};
u16 easy_short_19[] = {RIGHT, RIGHT, LEFT, 0};
u16 easy_short_20[] = {DOWN, DOWN, UP, 0};
u16 easy_short_21[] = {UP, DOWN, UP, 0};
u16 easy_short_22[] = {RIGHT, LEFT, UP, 0};
u16 easy_short_23[] = {LEFT, UP, UP, 0};
u16 easy_short_24[] = {LEFT, LEFT, RIGHT, 0};
u16 easy_short_25[] = {RIGHT, RIGHT, RIGHT, UP, 0};
u16 easy_short_26[] = {LEFT, LEFT, LEFT, DOWN, 0};
u16 easy_short_27[] = {RIGHT, DOWN, DOWN, 0};
u16 easy_short_28[] = {DOWN, DOWN, LEFT, 0};
u16 easy_short_29[] = {LEFT, DOWN, LEFT, 0};
u16 easy_short_30[] = {UP, UP, UP, RIGHT, 0};
u16 easy_short_31[] = {DOWN, DOWN, DOWN, RIGHT, 0};
u16 easy_short_32[] = {UP, UP, UP, LEFT, 0};
u16 easy_short_33[] = {RIGHT, RIGHT, LEFT, LEFT, 0};
u16 easy_short_34[] = {UP, UP, DOWN, DOWN, 0};
u16 easy_short_35[] = {UP, UP, RIGHT, LEFT, 0};
u16 easy_short_36[] = {DOWN, DOWN, RIGHT, DOWN, 0};
u16 easy_short_37[] = {LEFT, LEFT, RIGHT, RIGHT, 0};
u16 easy_short_38[] = {DOWN, DOWN, LEFT, LEFT, 0};
u16 easy_short_39[] = {RIGHT, RIGHT, UP, UP, 0};
u16 easy_short_40[] = {LEFT, LEFT, DOWN, DOWN, 0};
u16 easy_short_41[] = {DOWN, DOWN, DOWN, UP, UP, 0};
u16 easy_short_42[] = {RIGHT, RIGHT, RIGHT, DOWN, DOWN, 0};
u16 easy_long_2[] = {RIGHT, RIGHT, 0};
u16 easy_long_1[] = {DOWN, DOWN, DOWN, 0};
u16 easy_long_0[] = {LEFT, LEFT, UP, UP, 0};
u16 easy_long_13[] = {RIGHT, RIGHT, RIGHT, 0};
u16 easy_long_14[] = {DOWN, RIGHT, LEFT, 0};
u16 easy_long_11[] = {UP, UP, LEFT, LEFT, 0};
u16 easy_long_12[] = {DOWN, LEFT, DOWN, 0};
u16 easy_long_9[] = {UP, DOWN, UP, 0};
u16 easy_long_10[] = {DOWN, DOWN, RIGHT, DOWN, 0};
u16 easy_long_7[] = {LEFT, RIGHT, LEFT, 0};
u16 easy_long_8[] = {RIGHT, DOWN, RIGHT, 0};
u16 easy_long_5[] = {LEFT, LEFT, LEFT, UP, 0};
u16 easy_long_6[] = {DOWN, DOWN, DOWN, UP, 0};
u16 easy_long_3[] = {UP, UP, RIGHT, RIGHT, 0};
u16 easy_long_4[] = {DOWN, LEFT, LEFT, LEFT, 0};
u16 easy_long_27[] = {RIGHT, 0};
u16 easy_long_28[] = {LEFT, LEFT, 0};
u16 easy_long_29[] = {UP, DOWN, RIGHT, 0};
u16 easy_long_30[] = {RIGHT, UP, RIGHT, 0};
u16 easy_long_23[] = {LEFT, UP, LEFT, 0};
u16 easy_long_24[] = {DOWN, UP, DOWN, 0};
u16 easy_long_25[] = {RIGHT, LEFT, RIGHT, 0};
u16 easy_long_26[] = {DOWN, RIGHT, DOWN, 0};
u16 easy_long_19[] = {UP, LEFT, UP, 0};
u16 easy_long_20[] = {DOWN, DOWN, UP, DOWN, 0};
u16 easy_long_21[] = {LEFT, LEFT, UP, LEFT, 0};
u16 easy_long_22[] = {RIGHT, RIGHT, LEFT, RIGHT, 0};
u16 easy_long_15[] = {LEFT, LEFT, LEFT, RIGHT, 0};
u16 easy_long_16[] = {UP, UP, UP, DOWN, 0};
u16 easy_long_17[] = {DOWN, DOWN, DOWN, LEFT, 0};
u16 easy_long_18[] = {LEFT, RIGHT, RIGHT, RIGHT, LEFT, 0};
u16 normal_short_1[] = {CROSS, 0};
u16 normal_short_2[] = {CIRCLE, 0};
u16 normal_short_3[] = {CROSS, DOWN, 0};
u16 normal_short_4[] = {CIRCLE, RIGHT, 0};
u16 normal_short_5[] = {CIRCLE, LEFT, 0};
u16 normal_short_6[] = {CROSS, UP, 0};
u16 normal_short_7[] = {CROSS, DOWN, DOWN, 0};
u16 normal_short_8[] = {CIRCLE, RIGHT, RIGHT, 0};
u16 normal_short_9[] = {CROSS, UP, UP, 0};
u16 normal_short_10[] = {CIRCLE, LEFT, LEFT, 0};
u16 normal_short_11[] = {CROSS, DOWN, LEFT, 0};
u16 normal_short_12[] = {CIRCLE, RIGHT, UP, 0};
u16 normal_short_13[] = {CIRCLE, UP, DOWN, 0};
u16 normal_short_14[] = {CROSS, LEFT, RIGHT, 0};
u16 normal_short_15[] = {CIRCLE, UP, LEFT, 0};
u16 normal_short_16[] = {CROSS, DOWN, RIGHT, 0};
u16 normal_short_17[] = {CROSS, UP, UP, UP, 0};
u16 normal_short_18[] = {CIRCLE, DOWN, DOWN, DOWN, 0};
u16 normal_short_19[] = {CROSS, DOWN, LEFT, LEFT, 0};
u16 normal_short_20[] = {CIRCLE, UP, RIGHT, RIGHT, 0};
u16 normal_short_21[] = {CROSS, LEFT, RIGHT, LEFT, 0};
u16 normal_short_22[] = {CIRCLE, UP, DOWN, UP, 0};
u16 normal_short_23[] = {CIRCLE, RIGHT, RIGHT, RIGHT, 0};
u16 normal_short_24[] = {CROSS, LEFT, LEFT, LEFT, 0};
u16 normal_short_25[] = {CIRCLE, LEFT, LEFT, DOWN, 0};
u16 normal_short_26[] = {CROSS, RIGHT, RIGHT, UP, 0};
u16 normal_short_27[] = {CROSS, RIGHT, DOWN, RIGHT, 0};
u16 normal_short_28[] = {CIRCLE, UP, LEFT, UP, 0};
u16 normal_short_29[] = {CROSS, DOWN, UP, RIGHT, 0};
u16 normal_short_30[] = {CIRCLE, RIGHT, LEFT, DOWN, 0};
u16 normal_short_31[] = {CROSS, LEFT, DOWN, UP, 0};
u16 normal_short_32[] = {CIRCLE, LEFT, RIGHT, UP, 0};
u16 normal_short_33[] = {CIRCLE, LEFT, LEFT, LEFT, RIGHT, 0};
u16 normal_short_34[] = {CROSS, DOWN, DOWN, DOWN, LEFT, 0};
u16 normal_short_35[] = {CIRCLE, UP, UP, DOWN, DOWN, 0};
u16 normal_short_36[] = {CROSS, RIGHT, RIGHT, UP, UP, 0};
u16 normal_short_37[] = {CROSS, LEFT, LEFT, UP, UP, 0};
u16 normal_short_38[] = {CIRCLE, RIGHT, RIGHT, DOWN, DOWN, 0};
u16 normal_short_39[] = {CROSS, UP, UP, DOWN, UP, 0};
u16 normal_short_40[] = {CIRCLE, DOWN, LEFT, LEFT, LEFT, 0};
u16 normal_short_41[] = {CROSS, LEFT, LEFT, DOWN, DOWN, RIGHT, 0};
u16 normal_short_42[] = {CIRCLE, DOWN, UP, RIGHT, RIGHT, LEFT, LEFT, 0};
u16 normal_long_2[] = {CIRCLE, 0};
u16 normal_long_1[] = {CROSS, LEFT, 0};
u16 normal_long_0[] = {CIRCLE, RIGHT, DOWN, 0};
u16 normal_long_13[] = {CROSS, DOWN, 0};
u16 normal_long_14[] = {CIRCLE, UP, DOWN, 0};
u16 normal_long_11[] = {CIRCLE, RIGHT, 0};
u16 normal_long_12[] = {CIRCLE, DOWN, DOWN, 0};
u16 normal_long_9[] = {CROSS, DOWN, RIGHT, 0};
u16 normal_long_10[] = {CROSS, LEFT, DOWN, 0};
u16 normal_long_7[] = {CIRCLE, UP, UP, 0};
u16 normal_long_8[] = {CIRCLE, LEFT, UP, 0};
u16 normal_long_5[] = {CROSS, DOWN, LEFT, 0};
u16 normal_long_6[] = {CIRCLE, UP, UP, UP, 0};
u16 normal_long_3[] = {CIRCLE, DOWN, DOWN, UP, 0};
u16 normal_long_4[] = {CROSS, DOWN, DOWN, LEFT, LEFT, 0};
u16 normal_long_27[] = {CROSS, 0};
u16 normal_long_28[] = {CROSS, UP, 0};
u16 normal_long_29[] = {CROSS, RIGHT, 0};
u16 normal_long_30[] = {CROSS, LEFT, LEFT, 0};
u16 normal_long_23[] = {CIRCLE, DOWN, 0};
u16 normal_long_24[] = {CROSS, DOWN, DOWN, 0};
u16 normal_long_25[] = {CROSS, UP, DOWN, 0};
u16 normal_long_26[] = {CROSS, LEFT, UP, 0};
u16 normal_long_19[] = {CIRCLE, RIGHT, RIGHT, 0};
u16 normal_long_20[] = {CIRCLE, RIGHT, UP, 0};
u16 normal_long_21[] = {CROSS, RIGHT, RIGHT, RIGHT, 0};
u16 normal_long_22[] = {CROSS, RIGHT, UP, RIGHT, 0};
u16 normal_long_15[] = {CROSS, LEFT, LEFT, LEFT, 0};
u16 normal_long_16[] = {CIRCLE, RIGHT, RIGHT, DOWN, 0};
u16 normal_long_17[] = {CROSS, UP, UP, RIGHT, 0};
u16 normal_long_18[] = {CIRCLE, UP, LEFT, UP, LEFT, 0};
u16 easy_short_0[] = {0};
u16 mix_short_1[] = {CIRCLE, CIRCLE, 0};
u16 mix_short_2[] = {SQUARE, SQUARE, SQUARE, 0};
u16 mix_short_3[] = {TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_4[] = {CROSS, CROSS, CROSS, 0};
u16 mix_short_5[] = {CROSS, CROSS, 0};
u16 mix_short_6[] = {CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_short_7[] = {CROSS, CROSS, CROSS, CROSS, 0};
u16 mix_short_8[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_short_9[] = {CROSS, CIRCLE, 0};
u16 mix_short_10[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_short_11[] = {TRIANGLE, TRIANGLE, 0};
u16 mix_short_12[] = {CIRCLE, CIRCLE, CIRCLE, CROSS, 0};
u16 mix_short_13[] = {SQUARE, SQUARE, SQUARE, TRIANGLE, 0};
u16 mix_short_14[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, CROSS, 0};
u16 mix_short_15[] = {TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_16[] = {CROSS, CROSS, CROSS, CROSS, CROSS, CROSS, 0};
u16 mix_short_17[] = {SQUARE, SQUARE, 0};
u16 mix_short_18[] = {SQUARE, SQUARE, SQUARE, SQUARE, 0};
u16 mix_short_19[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_short_20[] = {TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_21[] = {SQUARE, SQUARE, SQUARE, SQUARE, SQUARE, SQUARE, 0};
u16 mix_short_22[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_short_23[] = {TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_24[] = {CROSS, CROSS, CROSS, CROSS, CROSS, 0};
u16 mix_short_25[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, CROSS, 0};
u16 mix_short_26[] = {CROSS, CROSS, CROSS, CROSS, CROSS, SQUARE, 0};
u16 mix_short_27[] = {SQUARE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_short_28[] = {CROSS, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, CROSS, 0};
u16 mix_short_29[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, SQUARE, 0};
u16 mix_short_30[] = {CROSS, CROSS, CROSS, CROSS, CROSS, CROSS, TRIANGLE, 0};
u16 mix_short_31[] = {CROSS, CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_short_32[] = {CIRCLE, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_33[] = {SQUARE, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, SQUARE, 0};
u16 mix_short_34[] = {SQUARE, CROSS, CROSS, CROSS, CROSS, CIRCLE, 0};
u16 mix_short_35[] = {CROSS, CROSS, CROSS, CROSS, CROSS, CROSS, SQUARE, 0};
u16 mix_short_36[] = {CIRCLE, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_37[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, CROSS, CIRCLE, 0};
u16 mix_short_38[] = {TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, SQUARE, TRIANGLE, 0};
u16 mix_short_39[] = {CIRCLE, CROSS, CROSS, CROSS, CROSS, CROSS, CROSS, 0};
u16 mix_short_40[] = {SQUARE, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, SQUARE, 0};
u16 mix_short_41[] = {CIRCLE, CROSS, CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_short_42[] = {TRIANGLE, SQUARE, CROSS, CROSS, CROSS, CROSS, CROSS, 0};
u16 mix_long_2[] = {CIRCLE, CIRCLE, DOWN, DOWN, 0};
u16 mix_long_1[] = {CROSS, CROSS, RIGHT, RIGHT, RIGHT, 0};
u16 mix_long_0[] = {TRIANGLE, TRIANGLE, RIGHT, RIGHT, RIGHT, RIGHT, 0};
u16 mix_long_13[] = {CIRCLE, RIGHT, 0};
u16 mix_long_14[] = {CIRCLE, RIGHT, RIGHT, 0};
u16 mix_long_11[] = {CROSS, LEFT, 0};
u16 mix_long_12[] = {CROSS, LEFT, LEFT, 0};
u16 mix_long_9[] = {TRIANGLE, LEFT, 0};
u16 mix_long_10[] = {TRIANGLE, LEFT, LEFT, 0};
u16 mix_long_7[] = {SQUARE, LEFT, LEFT, LEFT, 0};
u16 mix_long_8[] = {SQUARE, SQUARE, LEFT, LEFT, LEFT, 0};
u16 mix_long_5[] = {CIRCLE, RIGHT, RIGHT, RIGHT, RIGHT, 0};
u16 mix_long_6[] = {TRIANGLE, UP, UP, UP, UP, 0};
u16 mix_long_3[] = {SQUARE, SQUARE, LEFT, LEFT, LEFT, LEFT, 0};
u16 mix_long_4[] = {TRIANGLE, TRIANGLE, UP, UP, UP, UP, 0};
u16 mix_long_27[] = {CIRCLE, 0};
u16 mix_long_28[] = {CIRCLE, UP, UP, UP, 0};
u16 mix_long_29[] = {CIRCLE, DOWN, DOWN, DOWN, 0};
u16 mix_long_30[] = {CIRCLE, LEFT, LEFT, LEFT, 0};
u16 mix_long_23[] = {CROSS, UP, UP, 0};
u16 mix_long_24[] = {CROSS, UP, UP, UP, 0};
u16 mix_long_25[] = {CROSS, DOWN, DOWN, DOWN, 0};
u16 mix_long_26[] = {CROSS, LEFT, LEFT, LEFT, 0};
u16 mix_long_19[] = {TRIANGLE, TRIANGLE, UP, 0};
u16 mix_long_20[] = {TRIANGLE, TRIANGLE, UP, UP, UP, 0};
u16 mix_long_21[] = {TRIANGLE, TRIANGLE, DOWN, DOWN, DOWN, 0};
u16 mix_long_22[] = {TRIANGLE, TRIANGLE, LEFT, LEFT, LEFT, 0};
u16 mix_long_15[] = {CIRCLE, LEFT, LEFT, LEFT, LEFT, LEFT, 0};
u16 mix_long_16[] = {TRIANGLE, RIGHT, RIGHT, RIGHT, RIGHT, RIGHT, 0};
u16 mix_long_17[] = {CROSS, DOWN, DOWN, DOWN, DOWN, DOWN, 0};
u16 mix_long_18[] = {SQUARE, SQUARE, UP, UP, UP, UP, UP, 0};

u16 *sushi_boy_easy_short[43] = {  /* ovl+0x5020 */
    easy_short_0, easy_short_1, easy_short_2, easy_short_3, easy_short_4, easy_short_5, easy_short_6, easy_short_7,
    easy_short_8, easy_short_9, easy_short_10, easy_short_11, easy_short_12, easy_short_13, easy_short_14,
    easy_short_15, easy_short_16, easy_short_17, easy_short_18, easy_short_19, easy_short_20, easy_short_21,
    easy_short_22, easy_short_23, easy_short_24, easy_short_25, easy_short_26, easy_short_27, easy_short_28,
    easy_short_29, easy_short_30, easy_short_31, easy_short_32, easy_short_33, easy_short_34, easy_short_35,
    easy_short_36, easy_short_37, easy_short_38, easy_short_39, easy_short_40, easy_short_41, easy_short_42,
};

u16 *sushi_boy_easy_long[31] = {  /* ovl+0x50CC */
    easy_long_0, easy_long_1, easy_long_2, easy_long_3, easy_long_4, easy_long_5, easy_long_6, easy_long_7,
    easy_long_8, easy_long_9, easy_long_10, easy_long_11, easy_long_12, easy_long_13, easy_long_14, easy_long_15,
    easy_long_16, easy_long_17, easy_long_18, easy_long_19, easy_long_20, easy_long_21, easy_long_22, easy_long_23,
    easy_long_24, easy_long_25, easy_long_26, easy_long_27, easy_long_28, easy_long_29, easy_long_30,
};

u16 *sushi_boy_normal_short[43] = {  /* ovl+0x5148 */
    easy_short_0, normal_short_1, normal_short_2, normal_short_3, normal_short_4, normal_short_5, normal_short_6,
    normal_short_7, normal_short_8, normal_short_9, normal_short_10, normal_short_11, normal_short_12, normal_short_13,
    normal_short_14, normal_short_15, normal_short_16, normal_short_17, normal_short_18, normal_short_19,
    normal_short_20, normal_short_21, normal_short_22, normal_short_23, normal_short_24, normal_short_25,
    normal_short_26, normal_short_27, normal_short_28, normal_short_29, normal_short_30, normal_short_31,
    normal_short_32, normal_short_33, normal_short_34, normal_short_35, normal_short_36, normal_short_37,
    normal_short_38, normal_short_39, normal_short_40, normal_short_41, normal_short_42,
};

u16 *sushi_boy_normal_long[31] = {  /* ovl+0x51F4 */
    normal_long_0, normal_long_1, normal_long_2, normal_long_3, normal_long_4, normal_long_5, normal_long_6,
    normal_long_7, normal_long_8, normal_long_9, normal_long_10, normal_long_11, normal_long_12, normal_long_13,
    normal_long_14, normal_long_15, normal_long_16, normal_long_17, normal_long_18, normal_long_19, normal_long_20,
    normal_long_21, normal_long_22, normal_long_23, normal_long_24, normal_long_25, normal_long_26, normal_long_27,
    normal_long_28, normal_long_29, normal_long_30,
};

u16 *sushi_boy_mix_short[43] = {  /* ovl+0x5270 */
    easy_short_0, mix_short_1, mix_short_2, mix_short_3, mix_short_4, mix_short_5, mix_short_6, mix_short_7,
    mix_short_8, mix_short_9, mix_short_10, mix_short_11, mix_short_12, mix_short_13, mix_short_14, mix_short_15,
    mix_short_16, mix_short_17, mix_short_18, mix_short_19, mix_short_20, mix_short_21, mix_short_22, mix_short_23,
    mix_short_24, mix_short_25, mix_short_26, mix_short_27, mix_short_28, mix_short_29, mix_short_30, mix_short_31,
    mix_short_32, mix_short_33, mix_short_34, mix_short_35, mix_short_36, mix_short_37, mix_short_38, mix_short_39,
    mix_short_40, mix_short_41, mix_short_42,
};

u16 *sushi_boy_mix_long[31] = {  /* ovl+0x531C */
    mix_long_0, mix_long_1, mix_long_2, mix_long_3, mix_long_4, mix_long_5, mix_long_6, mix_long_7, mix_long_8,
    mix_long_9, mix_long_10, mix_long_11, mix_long_12, mix_long_13, mix_long_14, mix_long_15, mix_long_16, mix_long_17,
    mix_long_18, mix_long_19, mix_long_20, mix_long_21, mix_long_22, mix_long_23, mix_long_24, mix_long_25,
    mix_long_26, mix_long_27, mix_long_28, mix_long_29, mix_long_30,
};
