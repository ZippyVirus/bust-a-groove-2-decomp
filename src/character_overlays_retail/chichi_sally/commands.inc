/*
 * commands.inc -- the command lists of Chichi and Sally's moves, and the six tables that name them (data.c includes this file).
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
u16 easy_short_2[] = {LEFT, LEFT, 0};
u16 easy_short_3[] = {DOWN, DOWN, 0};
u16 easy_short_4[] = {UP, UP, 0};
u16 easy_short_5[] = {UP, LEFT, 0};
u16 easy_short_6[] = {DOWN, RIGHT, DOWN, 0};
u16 easy_short_7[] = {RIGHT, UP, 0};
u16 easy_short_8[] = {DOWN, LEFT, 0};
u16 easy_short_9[] = {UP, RIGHT, 0};
u16 easy_short_10[] = {LEFT, RIGHT, LEFT, 0};
u16 easy_short_11[] = {LEFT, RIGHT, DOWN, 0};
u16 easy_short_12[] = {RIGHT, DOWN, UP, 0};
u16 easy_short_13[] = {UP, RIGHT, UP, 0};
u16 easy_short_14[] = {RIGHT, DOWN, LEFT, 0};
u16 easy_short_15[] = {RIGHT, LEFT, LEFT, 0};
u16 easy_short_16[] = {UP, RIGHT, LEFT, 0};
u16 easy_short_17[] = {UP, DOWN, UP, 0};
u16 easy_short_18[] = {DOWN, DOWN, UP, 0};
u16 easy_short_19[] = {DOWN, UP, UP, 0};
u16 easy_short_20[] = {UP, DOWN, LEFT, 0};
u16 easy_short_21[] = {UP, LEFT, DOWN, LEFT, 0};
u16 easy_short_22[] = {UP, RIGHT, RIGHT, DOWN, 0};
u16 easy_short_23[] = {DOWN, LEFT, RIGHT, 0};
u16 easy_short_24[] = {LEFT, RIGHT, UP, 0};
u16 easy_short_25[] = {RIGHT, UP, UP, LEFT, 0};
u16 easy_short_26[] = {RIGHT, RIGHT, UP, DOWN, 0};
u16 easy_short_27[] = {UP, LEFT, RIGHT, 0};
u16 easy_short_28[] = {UP, RIGHT, RIGHT, LEFT, 0};
u16 easy_short_29[] = {LEFT, RIGHT, RIGHT, DOWN, 0};
u16 easy_short_30[] = {UP, DOWN, RIGHT, RIGHT, 0};
u16 easy_short_31[] = {LEFT, LEFT, DOWN, UP, 0};
u16 easy_short_32[] = {UP, LEFT, UP, LEFT, 0};
u16 easy_short_33[] = {UP, RIGHT, DOWN, LEFT, 0};
u16 easy_short_34[] = {UP, RIGHT, LEFT, DOWN, 0};
u16 easy_short_35[] = {UP, DOWN, LEFT, UP, 0};
u16 easy_short_36[] = {RIGHT, UP, LEFT, UP, 0};
u16 easy_short_37[] = {DOWN, UP, DOWN, RIGHT, 0};
u16 easy_short_38[] = {UP, DOWN, DOWN, LEFT, 0};
u16 easy_short_39[] = {DOWN, UP, LEFT, DOWN, 0};
u16 easy_short_40[] = {RIGHT, DOWN, LEFT, LEFT, 0};
u16 easy_short_41[] = {UP, RIGHT, DOWN, LEFT, LEFT, 0};
u16 easy_short_42[] = {UP, RIGHT, LEFT, DOWN, UP, 0};
u16 easy_long_2[] = {LEFT, RIGHT, 0};
u16 easy_long_1[] = {RIGHT, LEFT, 0};
u16 easy_long_0[] = {DOWN, UP, DOWN, 0};
u16 easy_long_13[] = {UP, DOWN, 0};
u16 easy_long_14[] = {LEFT, LEFT, 0};
u16 easy_long_11[] = {DOWN, RIGHT, 0};
u16 easy_long_12[] = {LEFT, UP, 0};
u16 easy_long_9[] = {RIGHT, RIGHT, DOWN, 0};
u16 easy_long_10[] = {RIGHT, RIGHT, LEFT, 0};
u16 easy_long_7[] = {UP, LEFT, LEFT, RIGHT, 0};
u16 easy_long_8[] = {RIGHT, DOWN, DOWN, LEFT, 0};
u16 easy_long_5[] = {UP, RIGHT, UP, RIGHT, 0};
u16 easy_long_6[] = {RIGHT, UP, RIGHT, DOWN, 0};
u16 easy_long_3[] = {UP, DOWN, DOWN, DOWN, 0};
u16 easy_long_4[] = {DOWN, RIGHT, DOWN, LEFT, 0};
u16 easy_long_27[] = {DOWN, 0};
u16 easy_long_28[] = {DOWN, UP, 0};
u16 easy_long_29[] = {LEFT, DOWN, 0};
u16 easy_long_30[] = {RIGHT, DOWN, 0};
u16 easy_long_23[] = {DOWN, DOWN, 0};
u16 easy_long_24[] = {DOWN, UP, LEFT, 0};
u16 easy_long_25[] = {LEFT, UP, RIGHT, 0};
u16 easy_long_26[] = {UP, DOWN, UP, RIGHT, 0};
u16 easy_long_19[] = {DOWN, UP, DOWN, UP, 0};
u16 easy_long_20[] = {RIGHT, LEFT, UP, UP, 0};
u16 easy_long_21[] = {UP, LEFT, LEFT, DOWN, 0};
u16 easy_long_22[] = {LEFT, RIGHT, LEFT, RIGHT, 0};
u16 easy_long_15[] = {UP, RIGHT, RIGHT, 0};
u16 easy_long_16[] = {RIGHT, LEFT, RIGHT, 0};
u16 easy_long_17[] = {RIGHT, LEFT, UP, DOWN, 0};
u16 easy_long_18[] = {UP, RIGHT, LEFT, RIGHT, LEFT, 0};
u16 normal_short_1[] = {CROSS, 0};
u16 normal_short_2[] = {CIRCLE, LEFT, LEFT, 0};
u16 normal_short_3[] = {CROSS, RIGHT, RIGHT, 0};
u16 normal_short_4[] = {CIRCLE, UP, UP, 0};
u16 normal_short_5[] = {CROSS, DOWN, 0};
u16 normal_short_6[] = {CIRCLE, LEFT, DOWN, 0};
u16 normal_short_7[] = {CROSS, DOWN, DOWN, 0};
u16 normal_short_8[] = {CIRCLE, DOWN, DOWN, 0};
u16 normal_short_9[] = {CROSS, RIGHT, UP, 0};
u16 normal_short_10[] = {CIRCLE, UP, RIGHT, 0};
u16 normal_short_11[] = {CROSS, UP, 0};
u16 normal_short_12[] = {CIRCLE, RIGHT, UP, 0};
u16 normal_short_13[] = {CROSS, DOWN, LEFT, LEFT, 0};
u16 normal_short_14[] = {CIRCLE, LEFT, DOWN, DOWN, 0};
u16 normal_short_15[] = {CROSS, DOWN, DOWN, DOWN, 0};
u16 normal_short_16[] = {CIRCLE, DOWN, DOWN, DOWN, 0};
u16 normal_short_17[] = {CROSS, DOWN, RIGHT, 0};
u16 normal_short_18[] = {CIRCLE, RIGHT, LEFT, UP, 0};
u16 normal_short_19[] = {CROSS, RIGHT, UP, LEFT, 0};
u16 normal_short_20[] = {CIRCLE, UP, UP, LEFT, 0};
u16 normal_short_21[] = {CROSS, UP, DOWN, LEFT, 0};
u16 normal_short_22[] = {CIRCLE, LEFT, DOWN, UP, 0};
u16 normal_short_23[] = {CROSS, LEFT, RIGHT, 0};
u16 normal_short_24[] = {CIRCLE, RIGHT, DOWN, UP, 0};
u16 normal_short_25[] = {CROSS, LEFT, UP, DOWN, 0};
u16 normal_short_26[] = {CIRCLE, UP, DOWN, RIGHT, 0};
u16 normal_short_27[] = {CROSS, RIGHT, UP, RIGHT, 0};
u16 normal_short_28[] = {CIRCLE, LEFT, UP, LEFT, UP, 0};
u16 normal_short_29[] = {CROSS, DOWN, UP, RIGHT, RIGHT, 0};
u16 normal_short_30[] = {CIRCLE, LEFT, UP, RIGHT, DOWN, 0};
u16 normal_short_31[] = {CROSS, DOWN, UP, LEFT, 0};
u16 normal_short_32[] = {CIRCLE, UP, LEFT, RIGHT, 0};
u16 normal_short_33[] = {CROSS, DOWN, RIGHT, LEFT, 0};
u16 normal_short_34[] = {CIRCLE, UP, RIGHT, LEFT, UP, 0};
u16 normal_short_35[] = {CROSS, RIGHT, RIGHT, RIGHT, RIGHT, 0};
u16 normal_short_36[] = {CIRCLE, UP, UP, UP, UP, UP, 0};
u16 normal_short_37[] = {CROSS, LEFT, RIGHT, DOWN, 0};
u16 normal_short_38[] = {CIRCLE, RIGHT, RIGHT, DOWN, UP, 0};
u16 normal_short_39[] = {CROSS, DOWN, RIGHT, RIGHT, UP, 0};
u16 normal_short_40[] = {CIRCLE, UP, DOWN, RIGHT, RIGHT, UP, 0};
u16 normal_short_41[] = {CROSS, UP, RIGHT, RIGHT, DOWN, UP, 0};
u16 normal_short_42[] = {CIRCLE, UP, DOWN, UP, RIGHT, RIGHT, DOWN, 0};
u16 normal_long_2[] = {CIRCLE, UP, 0};
u16 normal_long_1[] = {CROSS, DOWN, LEFT, 0};
u16 normal_long_0[] = {CIRCLE, UP, RIGHT, DOWN, 0};
u16 normal_long_13[] = {CROSS, UP, UP, LEFT, 0};
u16 normal_long_14[] = {CIRCLE, DOWN, DOWN, RIGHT, 0};
u16 normal_long_11[] = {CIRCLE, LEFT, RIGHT, LEFT, 0};
u16 normal_long_12[] = {CROSS, LEFT, UP, DOWN, 0};
u16 normal_long_9[] = {CROSS, LEFT, DOWN, RIGHT, 0};
u16 normal_long_10[] = {CIRCLE, UP, UP, UP, DOWN, 0};
u16 normal_long_7[] = {CIRCLE, RIGHT, LEFT, LEFT, UP, 0};
u16 normal_long_8[] = {CROSS, UP, DOWN, DOWN, RIGHT, 0};
u16 normal_long_5[] = {CROSS, DOWN, UP, DOWN, LEFT, 0};
u16 normal_long_6[] = {CIRCLE, LEFT, RIGHT, UP, UP, 0};
u16 normal_long_3[] = {CROSS, LEFT, RIGHT, UP, DOWN, 0};
u16 normal_long_4[] = {CROSS, DOWN, DOWN, UP, LEFT, LEFT, 0};
u16 normal_long_27[] = {CIRCLE, DOWN, 0};
u16 normal_long_28[] = {CROSS, UP, LEFT, 0};
u16 normal_long_29[] = {CIRCLE, DOWN, RIGHT, DOWN, 0};
u16 normal_long_30[] = {CROSS, UP, LEFT, LEFT, 0};
u16 normal_long_23[] = {CIRCLE, UP, LEFT, 0};
u16 normal_long_24[] = {CROSS, RIGHT, RIGHT, UP, 0};
u16 normal_long_25[] = {CIRCLE, UP, DOWN, UP, DOWN, 0};
u16 normal_long_26[] = {CROSS, RIGHT, DOWN, UP, LEFT, 0};
u16 normal_long_19[] = {CIRCLE, RIGHT, LEFT, UP, UP, 0};
u16 normal_long_20[] = {CROSS, UP, DOWN, RIGHT, RIGHT, 0};
u16 normal_long_21[] = {CIRCLE, DOWN, RIGHT, LEFT, RIGHT, DOWN, 0};
u16 normal_long_22[] = {CROSS, UP, DOWN, RIGHT, LEFT, DOWN, 0};
u16 normal_long_15[] = {CIRCLE, RIGHT, RIGHT, UP, DOWN, 0};
u16 normal_long_16[] = {CROSS, UP, LEFT, LEFT, DOWN, LEFT, 0};
u16 normal_long_17[] = {CIRCLE, LEFT, LEFT, LEFT, DOWN, RIGHT, 0};
u16 normal_long_18[] = {CROSS, LEFT, DOWN, LEFT, UP, DOWN, 0};
u16 easy_short_0[] = {0};
u16 mix_short_1[] = {CIRCLE, 0};
u16 mix_short_2[] = {CIRCLE, CIRCLE, 0};
u16 mix_short_3[] = {CROSS, CROSS, CROSS, 0};
u16 mix_short_4[] = {SQUARE, SQUARE, CIRCLE, CIRCLE, 0};
u16 mix_short_5[] = {TRIANGLE, 0};
u16 mix_short_6[] = {TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_7[] = {SQUARE, SQUARE, CROSS, CROSS, 0};
u16 mix_short_8[] = {CIRCLE, CIRCLE, SQUARE, SQUARE, 0};
u16 mix_short_9[] = {TRIANGLE, TRIANGLE, CROSS, CROSS, 0};
u16 mix_short_10[] = {CIRCLE, CIRCLE, CIRCLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_11[] = {SQUARE, SQUARE, 0};
u16 mix_short_12[] = {SQUARE, SQUARE, SQUARE, 0};
u16 mix_short_13[] = {SQUARE, SQUARE, SQUARE, SQUARE, 0};
u16 mix_short_14[] = {SQUARE, SQUARE, SQUARE, SQUARE, SQUARE, 0};
u16 mix_short_15[] = {SQUARE, SQUARE, SQUARE, CIRCLE, CIRCLE, 0};
u16 mix_short_16[] = {SQUARE, SQUARE, CROSS, CROSS, CROSS, 0};
u16 mix_short_17[] = {CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_short_18[] = {CROSS, CROSS, CROSS, CROSS, 0};
u16 mix_short_19[] = {CROSS, CROSS, TRIANGLE, TRIANGLE, 0};
u16 mix_short_20[] = {TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_21[] = {SQUARE, SQUARE, SQUARE, SQUARE, SQUARE, SQUARE, 0};
u16 mix_short_22[] = {SQUARE, SQUARE, SQUARE, SQUARE, SQUARE, SQUARE, SQUARE, 0};
u16 mix_short_23[] = {TRIANGLE, TRIANGLE, 0};
u16 mix_short_24[] = {SQUARE, SQUARE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_25[] = {TRIANGLE, TRIANGLE, CIRCLE, CIRCLE, 0};
u16 mix_short_26[] = {TRIANGLE, TRIANGLE, SQUARE, SQUARE, 0};
u16 mix_short_27[] = {CIRCLE, CIRCLE, SQUARE, SQUARE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_28[] = {CROSS, CROSS, CROSS, SQUARE, SQUARE, SQUARE, 0};
u16 mix_short_29[] = {SQUARE, SQUARE, SQUARE, TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_30[] = {CIRCLE, CIRCLE, CIRCLE, TRIANGLE, TRIANGLE, CIRCLE, CIRCLE, 0};
u16 mix_short_31[] = {CROSS, CROSS, SQUARE, SQUARE, 0};
u16 mix_short_32[] = {CIRCLE, CIRCLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_33[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_short_34[] = {CROSS, CROSS, SQUARE, SQUARE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_35[] = {SQUARE, SQUARE, SQUARE, SQUARE, CIRCLE, CIRCLE, 0};
u16 mix_short_36[] = {TRIANGLE, TRIANGLE, TRIANGLE, CROSS, CROSS, TRIANGLE, TRIANGLE, 0};
u16 mix_short_37[] = {TRIANGLE, TRIANGLE, SQUARE, SQUARE, CIRCLE, CIRCLE, 0};
u16 mix_short_38[] = {TRIANGLE, TRIANGLE, CROSS, CROSS, CIRCLE, CIRCLE, 0};
u16 mix_short_39[] = {TRIANGLE, TRIANGLE, CROSS, CROSS, CROSS, CROSS, CROSS, 0};
u16 mix_short_40[] = {CIRCLE, CIRCLE, CIRCLE, CROSS, CROSS, SQUARE, SQUARE, 0};
u16 mix_short_41[] = {CIRCLE, CIRCLE, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_42[] = {CROSS, CROSS, CROSS, SQUARE, SQUARE, TRIANGLE, TRIANGLE, 0};
u16 mix_long_2[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_long_1[] = {SQUARE, SQUARE, LEFT, LEFT, 0};
u16 mix_long_0[] = {CROSS, CROSS, CROSS, UP, UP, 0};
u16 mix_long_13[] = {CIRCLE, CIRCLE, UP, UP, 0};
u16 mix_long_14[] = {TRIANGLE, TRIANGLE, TRIANGLE, LEFT, LEFT, 0};
u16 mix_long_11[] = {TRIANGLE, TRIANGLE, DOWN, DOWN, 0};
u16 mix_long_12[] = {CROSS, CROSS, RIGHT, RIGHT, 0};
u16 mix_long_9[] = {TRIANGLE, TRIANGLE, UP, UP, 0};
u16 mix_long_10[] = {SQUARE, SQUARE, RIGHT, RIGHT, 0};
u16 mix_long_7[] = {SQUARE, SQUARE, SQUARE, UP, UP, 0};
u16 mix_long_8[] = {CROSS, CROSS, CROSS, DOWN, DOWN, 0};
u16 mix_long_5[] = {CROSS, CROSS, CROSS, LEFT, LEFT, 0};
u16 mix_long_6[] = {SQUARE, SQUARE, UP, UP, UP, 0};
u16 mix_long_3[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, DOWN, DOWN, 0};
u16 mix_long_4[] = {SQUARE, SQUARE, DOWN, DOWN, LEFT, LEFT, 0};
u16 mix_long_27[] = {CROSS, CROSS, 0};
u16 mix_long_28[] = {SQUARE, SQUARE, UP, UP, 0};
u16 mix_long_29[] = {TRIANGLE, TRIANGLE, LEFT, LEFT, 0};
u16 mix_long_30[] = {CIRCLE, CIRCLE, DOWN, DOWN, 0};
u16 mix_long_23[] = {CIRCLE, CIRCLE, LEFT, LEFT, 0};
u16 mix_long_24[] = {CROSS, CROSS, UP, UP, 0};
u16 mix_long_25[] = {TRIANGLE, TRIANGLE, LEFT, LEFT, LEFT, 0};
u16 mix_long_26[] = {SQUARE, SQUARE, UP, UP, DOWN, DOWN, 0};
u16 mix_long_19[] = {CROSS, CROSS, DOWN, DOWN, 0};
u16 mix_long_20[] = {TRIANGLE, TRIANGLE, CROSS, CROSS, CROSS, 0};
u16 mix_long_21[] = {SQUARE, SQUARE, DOWN, DOWN, DOWN, DOWN, 0};
u16 mix_long_22[] = {CROSS, CROSS, UP, UP, UP, 0};
u16 mix_long_15[] = {CROSS, CROSS, CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_long_16[] = {CROSS, CROSS, CROSS, TRIANGLE, TRIANGLE, 0};
u16 mix_long_17[] = {CROSS, CROSS, DOWN, DOWN, CIRCLE, CIRCLE, 0};
u16 mix_long_18[] = {SQUARE, SQUARE, SQUARE, LEFT, LEFT, CROSS, CROSS, 0};

u16 *chichi_sally_easy_short[43] = {  /* ovl+0x3F38 */
    easy_short_0, easy_short_1, easy_short_2, easy_short_3, easy_short_4, easy_short_5, easy_short_6, easy_short_7,
    easy_short_8, easy_short_9, easy_short_10, easy_short_11, easy_short_12, easy_short_13, easy_short_14,
    easy_short_15, easy_short_16, easy_short_17, easy_short_18, easy_short_19, easy_short_20, easy_short_21,
    easy_short_22, easy_short_23, easy_short_24, easy_short_25, easy_short_26, easy_short_27, easy_short_28,
    easy_short_29, easy_short_30, easy_short_31, easy_short_32, easy_short_33, easy_short_34, easy_short_35,
    easy_short_36, easy_short_37, easy_short_38, easy_short_39, easy_short_40, easy_short_41, easy_short_42,
};

u16 *chichi_sally_easy_long[31] = {  /* ovl+0x3FE4 */
    easy_long_0, easy_long_1, easy_long_2, easy_long_3, easy_long_4, easy_long_5, easy_long_6, easy_long_7, easy_long_8,
    easy_long_9, easy_long_10, easy_long_11, easy_long_12, easy_long_13, easy_long_14, easy_long_15, easy_long_16,
    easy_long_17, easy_long_18, easy_long_19, easy_long_20, easy_long_21, easy_long_22, easy_long_23, easy_long_24,
    easy_long_25, easy_long_26, easy_long_27, easy_long_28, easy_long_29, easy_long_30,
};

u16 *chichi_sally_normal_short[43] = {  /* ovl+0x4060 */
    easy_short_0, normal_short_1, normal_short_2, normal_short_3, normal_short_4, normal_short_5, normal_short_6,
    normal_short_7, normal_short_8, normal_short_9, normal_short_10, normal_short_11, normal_short_12, normal_short_13,
    normal_short_14, normal_short_15, normal_short_16, normal_short_17, normal_short_18, normal_short_19,
    normal_short_20, normal_short_21, normal_short_22, normal_short_23, normal_short_24, normal_short_25,
    normal_short_26, normal_short_27, normal_short_28, normal_short_29, normal_short_30, normal_short_31,
    normal_short_32, normal_short_33, normal_short_34, normal_short_35, normal_short_36, normal_short_37,
    normal_short_38, normal_short_39, normal_short_40, normal_short_41, normal_short_42,
};

u16 *chichi_sally_normal_long[31] = {  /* ovl+0x410C */
    normal_long_0, normal_long_1, normal_long_2, normal_long_3, normal_long_4, normal_long_5, normal_long_6,
    normal_long_7, normal_long_8, normal_long_9, normal_long_10, normal_long_11, normal_long_12, normal_long_13,
    normal_long_14, normal_long_15, normal_long_16, normal_long_17, normal_long_18, normal_long_19, normal_long_20,
    normal_long_21, normal_long_22, normal_long_23, normal_long_24, normal_long_25, normal_long_26, normal_long_27,
    normal_long_28, normal_long_29, normal_long_30,
};

u16 *chichi_sally_mix_short[43] = {  /* ovl+0x4188 */
    easy_short_0, mix_short_1, mix_short_2, mix_short_3, mix_short_4, mix_short_5, mix_short_6, mix_short_7,
    mix_short_8, mix_short_9, mix_short_10, mix_short_11, mix_short_12, mix_short_13, mix_short_14, mix_short_15,
    mix_short_16, mix_short_17, mix_short_18, mix_short_19, mix_short_20, mix_short_21, mix_short_22, mix_short_23,
    mix_short_24, mix_short_25, mix_short_26, mix_short_27, mix_short_28, mix_short_29, mix_short_30, mix_short_31,
    mix_short_32, mix_short_33, mix_short_34, mix_short_35, mix_short_36, mix_short_37, mix_short_38, mix_short_39,
    mix_short_40, mix_short_41, mix_short_42,
};

u16 *chichi_sally_mix_long[31] = {  /* ovl+0x4234 */
    mix_long_0, mix_long_1, mix_long_2, mix_long_3, mix_long_4, mix_long_5, mix_long_6, mix_long_7, mix_long_8,
    mix_long_9, mix_long_10, mix_long_11, mix_long_12, mix_long_13, mix_long_14, mix_long_15, mix_long_16, mix_long_17,
    mix_long_18, mix_long_19, mix_long_20, mix_long_21, mix_long_22, mix_long_23, mix_long_24, mix_long_25, mix_long_26,
    mix_long_27, mix_long_28, mix_long_29, mix_long_30,
};
