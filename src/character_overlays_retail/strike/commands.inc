/*
 * commands.inc -- the command lists of Strike's moves, and the six tables that name them (data.c includes this file).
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

u16 easy_short_1[] = {LEFT, 0};
u16 easy_short_2[] = {LEFT, UP, 0};
u16 easy_short_3[] = {LEFT, DOWN, 0};
u16 easy_short_4[] = {LEFT, LEFT, 0};
u16 easy_short_5[] = {UP, UP, 0};
u16 easy_short_6[] = {DOWN, LEFT, 0};
u16 easy_short_7[] = {RIGHT, LEFT, 0};
u16 easy_short_8[] = {UP, DOWN, 0};
u16 easy_short_9[] = {DOWN, DOWN, 0};
u16 easy_short_10[] = {UP, UP, RIGHT, 0};
u16 easy_short_11[] = {RIGHT, DOWN, 0};
u16 easy_short_12[] = {UP, LEFT, LEFT, 0};
u16 easy_short_13[] = {RIGHT, LEFT, UP, 0};
u16 easy_short_14[] = {DOWN, UP, DOWN, 0};
u16 easy_short_15[] = {RIGHT, UP, 0};
u16 easy_short_16[] = {UP, LEFT, UP, 0};
u16 easy_short_17[] = {LEFT, RIGHT, 0};
u16 easy_short_18[] = {RIGHT, DOWN, UP, 0};
u16 easy_short_19[] = {RIGHT, UP, DOWN, 0};
u16 easy_short_20[] = {UP, DOWN, LEFT, 0};
u16 easy_short_21[] = {UP, RIGHT, LEFT, 0};
u16 easy_short_22[] = {UP, DOWN, RIGHT, 0};
u16 easy_short_23[] = {UP, UP, UP, 0};
u16 easy_short_24[] = {UP, UP, RIGHT, LEFT, 0};
u16 easy_short_25[] = {RIGHT, UP, UP, LEFT, 0};
u16 easy_short_26[] = {RIGHT, DOWN, DOWN, LEFT, 0};
u16 easy_short_27[] = {UP, LEFT, LEFT, LEFT, 0};
u16 easy_short_28[] = {DOWN, RIGHT, RIGHT, RIGHT, 0};
u16 easy_short_29[] = {UP, UP, LEFT, LEFT, 0};
u16 easy_short_30[] = {RIGHT, RIGHT, DOWN, DOWN, 0};
u16 easy_short_31[] = {RIGHT, RIGHT, DOWN, UP, 0};
u16 easy_short_32[] = {UP, RIGHT, DOWN, DOWN, 0};
u16 easy_short_33[] = {DOWN, RIGHT, UP, UP, 0};
u16 easy_short_34[] = {LEFT, LEFT, DOWN, UP, 0};
u16 easy_short_35[] = {RIGHT, UP, LEFT, LEFT, 0};
u16 easy_short_36[] = {UP, UP, LEFT, DOWN, 0};
u16 easy_short_37[] = {RIGHT, LEFT, UP, DOWN, 0};
u16 easy_short_38[] = {UP, LEFT, RIGHT, UP, 0};
u16 easy_short_39[] = {RIGHT, RIGHT, DOWN, LEFT, 0};
u16 easy_short_40[] = {UP, DOWN, LEFT, UP, UP, 0};
u16 easy_short_41[] = {UP, DOWN, UP, DOWN, UP, 0};
u16 easy_short_42[] = {UP, LEFT, RIGHT, RIGHT, LEFT, RIGHT, 0};
u16 easy_long_2[] = {RIGHT, LEFT, LEFT, 0};
u16 easy_long_1[] = {UP, RIGHT, RIGHT, 0};
u16 easy_long_0[] = {RIGHT, DOWN, DOWN, LEFT, 0};
u16 easy_long_13[] = {RIGHT, RIGHT, 0};
u16 easy_long_14[] = {LEFT, UP, 0};
u16 easy_long_11[] = {UP, LEFT, UP, 0};
u16 easy_long_12[] = {UP, DOWN, RIGHT, 0};
u16 easy_long_9[] = {RIGHT, LEFT, UP, UP, 0};
u16 easy_long_10[] = {UP, UP, LEFT, DOWN, 0};
u16 easy_long_7[] = {UP, LEFT, UP, DOWN, 0};
u16 easy_long_8[] = {RIGHT, UP, RIGHT, UP, 0};
u16 easy_long_5[] = {UP, DOWN, LEFT, LEFT, 0};
u16 easy_long_6[] = {UP, UP, RIGHT, RIGHT, 0};
u16 easy_long_3[] = {DOWN, RIGHT, RIGHT, LEFT, LEFT, 0};
u16 easy_long_4[] = {UP, DOWN, DOWN, RIGHT, RIGHT, 0};
u16 easy_long_27[] = {RIGHT, 0};
u16 easy_long_28[] = {DOWN, RIGHT, 0};
u16 easy_long_29[] = {UP, DOWN, 0};
u16 easy_long_30[] = {UP, UP, DOWN, 0};
u16 easy_long_23[] = {LEFT, DOWN, 0};
u16 easy_long_24[] = {UP, UP, LEFT, 0};
u16 easy_long_25[] = {RIGHT, UP, UP, 0};
u16 easy_long_26[] = {UP, UP, UP, DOWN, 0};
u16 easy_long_19[] = {UP, LEFT, LEFT, 0};
u16 easy_long_20[] = {RIGHT, LEFT, UP, 0};
u16 easy_long_21[] = {UP, DOWN, UP, 0};
u16 easy_long_22[] = {RIGHT, DOWN, LEFT, 0};
u16 easy_long_15[] = {LEFT, LEFT, UP, 0};
u16 easy_long_16[] = {DOWN, RIGHT, RIGHT, 0};
u16 easy_long_17[] = {RIGHT, UP, DOWN, UP, 0};
u16 easy_long_18[] = {UP, UP, UP, DOWN, LEFT, 0};
u16 normal_short_1[] = {CIRCLE, 0};
u16 normal_short_2[] = {CIRCLE, DOWN, DOWN, 0};
u16 normal_short_3[] = {CIRCLE, RIGHT, LEFT, 0};
u16 normal_short_4[] = {CIRCLE, LEFT, RIGHT, 0};
u16 normal_short_5[] = {CIRCLE, RIGHT, UP, 0};
u16 normal_short_6[] = {CROSS, DOWN, LEFT, 0};
u16 normal_short_7[] = {CROSS, DOWN, DOWN, UP, 0};
u16 normal_short_8[] = {CROSS, UP, RIGHT, LEFT, 0};
u16 normal_short_9[] = {CIRCLE, LEFT, RIGHT, LEFT, 0};
u16 normal_short_10[] = {CIRCLE, UP, LEFT, DOWN, 0};
u16 normal_short_11[] = {CROSS, LEFT, DOWN, DOWN, 0};
u16 normal_short_12[] = {CIRCLE, UP, RIGHT, LEFT, 0};
u16 normal_short_13[] = {CROSS, RIGHT, DOWN, DOWN, 0};
u16 normal_short_14[] = {CIRCLE, UP, RIGHT, DOWN, 0};
u16 normal_short_15[] = {CIRCLE, UP, DOWN, DOWN, 0};
u16 normal_short_16[] = {CIRCLE, RIGHT, UP, LEFT, DOWN, 0};
u16 normal_short_17[] = {CIRCLE, DOWN, UP, UP, 0};
u16 normal_short_18[] = {CROSS, LEFT, RIGHT, RIGHT, 0};
u16 normal_short_19[] = {CROSS, RIGHT, DOWN, RIGHT, 0};
u16 normal_short_20[] = {CROSS, RIGHT, DOWN, LEFT, UP, 0};
u16 normal_short_21[] = {CIRCLE, UP, UP, UP, UP, 0};
u16 normal_short_22[] = {CROSS, LEFT, UP, UP, RIGHT, 0};
u16 normal_short_23[] = {CROSS, UP, LEFT, UP, 0};
u16 normal_short_24[] = {CIRCLE, LEFT, UP, RIGHT, 0};
u16 normal_short_25[] = {CROSS, DOWN, DOWN, LEFT, UP, 0};
u16 normal_short_26[] = {CIRCLE, LEFT, UP, UP, UP, 0};
u16 normal_short_27[] = {CIRCLE, RIGHT, LEFT, RIGHT, LEFT, 0};
u16 normal_short_28[] = {CROSS, DOWN, UP, DOWN, UP, 0};
u16 normal_short_29[] = {CIRCLE, UP, RIGHT, DOWN, UP, 0};
u16 normal_short_30[] = {CIRCLE, DOWN, UP, RIGHT, LEFT, 0};
u16 normal_short_31[] = {CIRCLE, RIGHT, RIGHT, RIGHT, LEFT, 0};
u16 normal_short_32[] = {CROSS, DOWN, DOWN, LEFT, RIGHT, 0};
u16 normal_short_33[] = {CROSS, RIGHT, UP, LEFT, UP, 0};
u16 normal_short_34[] = {CIRCLE, RIGHT, DOWN, LEFT, UP, 0};
u16 normal_short_35[] = {CROSS, UP, DOWN, LEFT, UP, 0};
u16 normal_short_36[] = {CIRCLE, DOWN, DOWN, LEFT, RIGHT, 0};
u16 normal_short_37[] = {CIRCLE, RIGHT, LEFT, UP, UP, 0};
u16 normal_short_38[] = {CROSS, RIGHT, UP, RIGHT, UP, 0};
u16 normal_short_39[] = {CIRCLE, LEFT, DOWN, UP, DOWN, UP, 0};
u16 normal_short_40[] = {CIRCLE, DOWN, LEFT, DOWN, LEFT, 0};
u16 normal_short_41[] = {CROSS, LEFT, RIGHT, LEFT, UP, UP, 0};
u16 normal_short_42[] = {CIRCLE, UP, DOWN, DOWN, DOWN, UP, 0};
u16 normal_long_2[] = {CIRCLE, DOWN, DOWN, 0};
u16 normal_long_1[] = {CIRCLE, UP, RIGHT, LEFT, 0};
u16 normal_long_0[] = {CIRCLE, RIGHT, LEFT, LEFT, 0};
u16 normal_long_13[] = {CROSS, RIGHT, LEFT, 0};
u16 normal_long_14[] = {CIRCLE, DOWN, UP, RIGHT, 0};
u16 normal_long_11[] = {CIRCLE, DOWN, UP, 0};
u16 normal_long_12[] = {CIRCLE, LEFT, RIGHT, LEFT, 0};
u16 normal_long_9[] = {CROSS, DOWN, RIGHT, LEFT, 0};
u16 normal_long_10[] = {CIRCLE, UP, LEFT, RIGHT, 0};
u16 normal_long_7[] = {CROSS, UP, DOWN, UP, 0};
u16 normal_long_8[] = {CIRCLE, LEFT, LEFT, LEFT, 0};
u16 normal_long_5[] = {CROSS, DOWN, UP, DOWN, 0};
u16 normal_long_6[] = {CIRCLE, UP, UP, DOWN, LEFT, 0};
u16 normal_long_3[] = {CIRCLE, UP, RIGHT, DOWN, UP, 0};
u16 normal_long_4[] = {CIRCLE, DOWN, LEFT, RIGHT, LEFT, 0};
u16 normal_long_27[] = {CROSS, LEFT, DOWN, UP, 0};
u16 normal_long_28[] = {CIRCLE, LEFT, RIGHT, DOWN, 0};
u16 normal_long_29[] = {CIRCLE, UP, DOWN, DOWN, 0};
u16 normal_long_30[] = {CIRCLE, LEFT, RIGHT, RIGHT, RIGHT, 0};
u16 normal_long_23[] = {CIRCLE, DOWN, UP, DOWN, 0};
u16 normal_long_24[] = {CROSS, UP, RIGHT, LEFT, 0};
u16 normal_long_25[] = {CIRCLE, UP, UP, DOWN, DOWN, 0};
u16 normal_long_26[] = {CROSS, DOWN, DOWN, RIGHT, LEFT, 0};
u16 normal_long_19[] = {CIRCLE, DOWN, UP, UP, 0};
u16 normal_long_20[] = {CROSS, RIGHT, LEFT, RIGHT, LEFT, 0};
u16 normal_long_21[] = {CIRCLE, RIGHT, UP, LEFT, DOWN, 0};
u16 normal_long_22[] = {CIRCLE, DOWN, UP, DOWN, UP, 0};
u16 normal_long_15[] = {CROSS, DOWN, UP, LEFT, 0};
u16 normal_long_16[] = {CIRCLE, LEFT, LEFT, UP, LEFT, 0};
u16 normal_long_17[] = {CROSS, LEFT, UP, RIGHT, DOWN, 0};
u16 normal_long_18[] = {CIRCLE, LEFT, RIGHT, LEFT, UP, UP, 0};
u16 easy_short_0[] = {0};
u16 mix_short_1[] = {CIRCLE, 0};
u16 mix_short_2[] = {CROSS, UP, 0};
u16 mix_short_3[] = {CIRCLE, LEFT, 0};
u16 mix_short_4[] = {SQUARE, UP, 0};
u16 mix_short_5[] = {SQUARE, LEFT, 0};
u16 mix_short_6[] = {TRIANGLE, RIGHT, 0};
u16 mix_short_7[] = {CIRCLE, UP, CIRCLE, UP, 0};
u16 mix_short_8[] = {CROSS, LEFT, CROSS, LEFT, 0};
u16 mix_short_9[] = {CIRCLE, DOWN, CIRCLE, DOWN, 0};
u16 mix_short_10[] = {TRIANGLE, RIGHT, TRIANGLE, RIGHT, 0};
u16 mix_short_11[] = {TRIANGLE, UP, TRIANGLE, UP, 0};
u16 mix_short_12[] = {SQUARE, DOWN, SQUARE, UP, 0};
u16 mix_short_13[] = {TRIANGLE, LEFT, TRIANGLE, LEFT, 0};
u16 mix_short_14[] = {CIRCLE, RIGHT, CIRCLE, LEFT, 0};
u16 mix_short_15[] = {CIRCLE, DOWN, CIRCLE, UP, 0};
u16 mix_short_16[] = {CROSS, UP, CROSS, DOWN, 0};
u16 mix_short_17[] = {SQUARE, UP, TRIANGLE, LEFT, 0};
u16 mix_short_18[] = {CROSS, LEFT, CIRCLE, LEFT, 0};
u16 mix_short_19[] = {SQUARE, RIGHT, SQUARE, LEFT, 0};
u16 mix_short_20[] = {CIRCLE, UP, CIRCLE, LEFT, 0};
u16 mix_short_21[] = {CROSS, LEFT, CROSS, RIGHT, 0};
u16 mix_short_22[] = {CIRCLE, LEFT, CIRCLE, RIGHT, 0};
u16 mix_short_23[] = {SQUARE, LEFT, CROSS, DOWN, 0};
u16 mix_short_24[] = {CROSS, RIGHT, TRIANGLE, LEFT, 0};
u16 mix_short_25[] = {CROSS, DOWN, CROSS, DOWN, CROSS, DOWN, 0};
u16 mix_short_26[] = {CROSS, DOWN, CIRCLE, DOWN, CIRCLE, DOWN, 0};
u16 mix_short_27[] = {CIRCLE, RIGHT, CROSS, UP, 0};
u16 mix_short_28[] = {CIRCLE, RIGHT, SQUARE, LEFT, 0};
u16 mix_short_29[] = {CIRCLE, LEFT, SQUARE, DOWN, 0};
u16 mix_short_30[] = {SQUARE, RIGHT, TRIANGLE, DOWN, 0};
u16 mix_short_31[] = {CROSS, LEFT, CROSS, RIGHT, CROSS, LEFT, 0};
u16 mix_short_32[] = {CIRCLE, DOWN, CIRCLE, RIGHT, CIRCLE, UP, 0};
u16 mix_short_33[] = {CIRCLE, UP, CIRCLE, DOWN, CIRCLE, UP, 0};
u16 mix_short_34[] = {CROSS, UP, CROSS, DOWN, CROSS, DOWN, 0};
u16 mix_short_35[] = {CROSS, DOWN, TRIANGLE, LEFT, 0};
u16 mix_short_36[] = {CIRCLE, UP, CIRCLE, UP, CIRCLE, UP, 0};
u16 mix_short_37[] = {CROSS, UP, CROSS, DOWN, CIRCLE, LEFT, 0};
u16 mix_short_38[] = {TRIANGLE, LEFT, CROSS, RIGHT, SQUARE, DOWN, 0};
u16 mix_short_39[] = {CROSS, LEFT, SQUARE, LEFT, TRIANGLE, LEFT, 0};
u16 mix_short_40[] = {CROSS, LEFT, SQUARE, RIGHT, TRIANGLE, UP, 0};
u16 mix_short_41[] = {CIRCLE, DOWN, TRIANGLE, LEFT, CIRCLE, RIGHT, 0};
u16 mix_short_42[] = {CIRCLE, RIGHT, SQUARE, UP, TRIANGLE, RIGHT, 0};
u16 mix_long_2[] = {CIRCLE, UP, 0};
u16 mix_long_1[] = {CIRCLE, UP, CROSS, DOWN, 0};
u16 mix_long_0[] = {CROSS, RIGHT, SQUARE, LEFT, 0};
u16 mix_long_13[] = {CROSS, DOWN, 0};
u16 mix_long_14[] = {CIRCLE, RIGHT, CIRCLE, LEFT, 0};
u16 mix_long_11[] = {CROSS, RIGHT, CROSS, RIGHT, 0};
u16 mix_long_12[] = {CROSS, UP, CIRCLE, UP, 0};
u16 mix_long_9[] = {CIRCLE, RIGHT, CIRCLE, DOWN, 0};
u16 mix_long_10[] = {CROSS, RIGHT, SQUARE, UP, 0};
u16 mix_long_7[] = {CIRCLE, UP, CIRCLE, DOWN, 0};
u16 mix_long_8[] = {TRIANGLE, LEFT, CROSS, RIGHT, 0};
u16 mix_long_5[] = {TRIANGLE, UP, CROSS, LEFT, 0};
u16 mix_long_6[] = {SQUARE, DOWN, SQUARE, DOWN, SQUARE, DOWN, 0};
u16 mix_long_3[] = {SQUARE, DOWN, CIRCLE, RIGHT, 0};
u16 mix_long_4[] = {CROSS, UP, CROSS, RIGHT, CROSS, LEFT, 0};
u16 mix_long_27[] = {CIRCLE, DOWN, 0};
u16 mix_long_28[] = {TRIANGLE, DOWN, 0};
u16 mix_long_29[] = {CIRCLE, UP, CIRCLE, UP, 0};
u16 mix_long_30[] = {CROSS, DOWN, CROSS, DOWN, 0};
u16 mix_long_23[] = {SQUARE, RIGHT, 0};
u16 mix_long_24[] = {CROSS, LEFT, CIRCLE, UP, 0};
u16 mix_long_25[] = {CIRCLE, UP, CROSS, LEFT, 0};
u16 mix_long_26[] = {TRIANGLE, DOWN, SQUARE, RIGHT, 0};
u16 mix_long_19[] = {SQUARE, LEFT, SQUARE, LEFT, 0};
u16 mix_long_20[] = {CIRCLE, RIGHT, SQUARE, LEFT, 0};
u16 mix_long_21[] = {SQUARE, UP, CROSS, LEFT, 0};
u16 mix_long_22[] = {CROSS, DOWN, CROSS, UP, CROSS, DOWN, 0};
u16 mix_long_15[] = {TRIANGLE, RIGHT, CROSS, RIGHT, 0};
u16 mix_long_16[] = {CIRCLE, UP, CIRCLE, UP, CIRCLE, UP, 0};
u16 mix_long_17[] = {SQUARE, DOWN, CIRCLE, UP, CIRCLE, UP, 0};
u16 mix_long_18[] = {CIRCLE, LEFT, CIRCLE, RIGHT, CIRCLE, LEFT, 0};

u16 *strike_easy_short[43] = {  /* ovl+0x3A98 */
    easy_short_0, easy_short_1, easy_short_2, easy_short_3, easy_short_4, easy_short_5, easy_short_6, easy_short_7,
    easy_short_8, easy_short_9, easy_short_10, easy_short_11, easy_short_12, easy_short_13, easy_short_14,
    easy_short_15, easy_short_16, easy_short_17, easy_short_18, easy_short_19, easy_short_20, easy_short_21,
    easy_short_22, easy_short_23, easy_short_24, easy_short_25, easy_short_26, easy_short_27, easy_short_28,
    easy_short_29, easy_short_30, easy_short_31, easy_short_32, easy_short_33, easy_short_34, easy_short_35,
    easy_short_36, easy_short_37, easy_short_38, easy_short_39, easy_short_40, easy_short_41, easy_short_42,
};

u16 *strike_easy_long[31] = {  /* ovl+0x3B44 */
    easy_long_0, easy_long_1, easy_long_2, easy_long_3, easy_long_4, easy_long_5, easy_long_6, easy_long_7,
    easy_long_8, easy_long_9, easy_long_10, easy_long_11, easy_long_12, easy_long_13, easy_long_14, easy_long_15,
    easy_long_16, easy_long_17, easy_long_18, easy_long_19, easy_long_20, easy_long_21, easy_long_22, easy_long_23,
    easy_long_24, easy_long_25, easy_long_26, easy_long_27, easy_long_28, easy_long_29, easy_long_30,
};

u16 *strike_normal_short[43] = {  /* ovl+0x3BC0 */
    easy_short_0, normal_short_1, normal_short_2, normal_short_3, normal_short_4, normal_short_5, normal_short_6,
    normal_short_7, normal_short_8, normal_short_9, normal_short_10, normal_short_11, normal_short_12,
    normal_short_13, normal_short_14, normal_short_15, normal_short_16, normal_short_17, normal_short_18,
    normal_short_19, normal_short_20, normal_short_21, normal_short_22, normal_short_23, normal_short_24,
    normal_short_25, normal_short_26, normal_short_27, normal_short_28, normal_short_29, normal_short_30,
    normal_short_31, normal_short_32, normal_short_33, normal_short_34, normal_short_35, normal_short_36,
    normal_short_37, normal_short_38, normal_short_39, normal_short_40, normal_short_41, normal_short_42,
};

u16 *strike_normal_long[31] = {  /* ovl+0x3C6C */
    normal_long_0, normal_long_1, normal_long_2, normal_long_3, normal_long_4, normal_long_5, normal_long_6,
    normal_long_7, normal_long_8, normal_long_9, normal_long_10, normal_long_11, normal_long_12, normal_long_13,
    normal_long_14, normal_long_15, normal_long_16, normal_long_17, normal_long_18, normal_long_19, normal_long_20,
    normal_long_21, normal_long_22, normal_long_23, normal_long_24, normal_long_25, normal_long_26, normal_long_27,
    normal_long_28, normal_long_29, normal_long_30,
};

u16 *strike_mix_short[43] = {  /* ovl+0x3CE8 */
    easy_short_0, mix_short_1, mix_short_2, mix_short_3, mix_short_4, mix_short_5, mix_short_6, mix_short_7,
    mix_short_8, mix_short_9, mix_short_10, mix_short_11, mix_short_12, mix_short_13, mix_short_14, mix_short_15,
    mix_short_16, mix_short_17, mix_short_18, mix_short_19, mix_short_20, mix_short_21, mix_short_22, mix_short_23,
    mix_short_24, mix_short_25, mix_short_26, mix_short_27, mix_short_28, mix_short_29, mix_short_30, mix_short_31,
    mix_short_32, mix_short_33, mix_short_34, mix_short_35, mix_short_36, mix_short_37, mix_short_38, mix_short_39,
    mix_short_40, mix_short_41, mix_short_42,
};

u16 *strike_mix_long[31] = {  /* ovl+0x3D94 */
    mix_long_0, mix_long_1, mix_long_2, mix_long_3, mix_long_4, mix_long_5, mix_long_6, mix_long_7, mix_long_8,
    mix_long_9, mix_long_10, mix_long_11, mix_long_12, mix_long_13, mix_long_14, mix_long_15, mix_long_16,
    mix_long_17, mix_long_18, mix_long_19, mix_long_20, mix_long_21, mix_long_22, mix_long_23, mix_long_24,
    mix_long_25, mix_long_26, mix_long_27, mix_long_28, mix_long_29, mix_long_30,
};
