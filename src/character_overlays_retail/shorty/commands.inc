/*
 * commands.inc -- the command lists of Shorty's moves, and the six tables that name them (data.c includes this file).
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
u16 easy_short_2[] = {RIGHT, RIGHT, 0};
u16 easy_short_3[] = {RIGHT, DOWN, 0};
u16 easy_short_4[] = {UP, UP, 0};
u16 easy_short_5[] = {UP, DOWN, 0};
u16 easy_short_6[] = {LEFT, RIGHT, 0};
u16 easy_short_7[] = {DOWN, DOWN, 0};
u16 easy_short_8[] = {DOWN, UP, 0};
u16 easy_short_9[] = {LEFT, LEFT, 0};
u16 easy_short_10[] = {UP, UP, UP, 0};
u16 easy_short_11[] = {UP, UP, DOWN, 0};
u16 easy_short_12[] = {RIGHT, RIGHT, LEFT, 0};
u16 easy_short_13[] = {UP, DOWN, DOWN, 0};
u16 easy_short_14[] = {DOWN, UP, UP, 0};
u16 easy_short_15[] = {RIGHT, LEFT, LEFT, 0};
u16 easy_short_16[] = {UP, UP, UP, UP, 0};
u16 easy_short_17[] = {DOWN, UP, DOWN, 0};
u16 easy_short_18[] = {DOWN, RIGHT, LEFT, 0};
u16 easy_short_19[] = {UP, UP, DOWN, DOWN, 0};
u16 easy_short_20[] = {DOWN, DOWN, UP, UP, 0};
u16 easy_short_21[] = {RIGHT, RIGHT, LEFT, LEFT, 0};
u16 easy_short_22[] = {UP, UP, UP, UP, UP, 0};
u16 easy_short_23[] = {RIGHT, UP, DOWN, 0};
u16 easy_short_24[] = {UP, DOWN, LEFT, 0};
u16 easy_short_25[] = {UP, UP, DOWN, UP, 0};
u16 easy_short_26[] = {UP, DOWN, UP, UP, 0};
u16 easy_short_27[] = {DOWN, RIGHT, RIGHT, LEFT, 0};
u16 easy_short_28[] = {DOWN, UP, UP, UP, 0};
u16 easy_short_29[] = {UP, DOWN, RIGHT, LEFT, 0};
u16 easy_short_30[] = {DOWN, UP, RIGHT, LEFT, 0};
u16 easy_short_31[] = {DOWN, UP, DOWN, UP, 0};
u16 easy_short_32[] = {UP, DOWN, UP, DOWN, 0};
u16 easy_short_33[] = {UP, UP, RIGHT, LEFT, 0};
u16 easy_short_34[] = {UP, DOWN, DOWN, UP, 0};
u16 easy_short_35[] = {RIGHT, LEFT, UP, DOWN, 0};
u16 easy_short_36[] = {LEFT, RIGHT, DOWN, UP, 0};
u16 easy_short_37[] = {UP, UP, DOWN, LEFT, 0};
u16 easy_short_38[] = {UP, RIGHT, DOWN, UP, 0};
u16 easy_short_39[] = {UP, RIGHT, DOWN, LEFT, 0};
u16 easy_short_40[] = {LEFT, UP, RIGHT, DOWN, 0};
u16 easy_short_41[] = {RIGHT, UP, DOWN, LEFT, 0};
u16 easy_short_42[] = {UP, RIGHT, UP, LEFT, DOWN, 0};
u16 easy_long_2[] = {LEFT, DOWN, 0};
u16 easy_long_1[] = {UP, DOWN, DOWN, 0};
u16 easy_long_0[] = {DOWN, UP, UP, 0};
u16 easy_long_13[] = {RIGHT, DOWN, 0};
u16 easy_long_14[] = {RIGHT, UP, RIGHT, 0};
u16 easy_long_11[] = {RIGHT, DOWN, DOWN, 0};
u16 easy_long_12[] = {LEFT, DOWN, DOWN, 0};
u16 easy_long_9[] = {RIGHT, LEFT, DOWN, 0};
u16 easy_long_10[] = {RIGHT, UP, DOWN, 0};
u16 easy_long_7[] = {DOWN, RIGHT, DOWN, 0};
u16 easy_long_8[] = {LEFT, RIGHT, RIGHT, 0};
u16 easy_long_5[] = {UP, LEFT, DOWN, 0};
u16 easy_long_6[] = {DOWN, DOWN, LEFT, DOWN, 0};
u16 easy_long_3[] = {UP, RIGHT, LEFT, DOWN, 0};
u16 easy_long_4[] = {LEFT, RIGHT, LEFT, DOWN, 0};
u16 easy_long_27[] = {RIGHT, 0};
u16 easy_long_28[] = {RIGHT, UP, 0};
u16 easy_long_29[] = {RIGHT, RIGHT, UP, 0};
u16 easy_long_30[] = {UP, UP, LEFT, 0};
u16 easy_long_23[] = {RIGHT, RIGHT, 0};
u16 easy_long_24[] = {RIGHT, UP, UP, 0};
u16 easy_long_25[] = {UP, UP, RIGHT, RIGHT, 0};
u16 easy_long_26[] = {LEFT, UP, UP, UP, 0};
u16 easy_long_19[] = {RIGHT, RIGHT, RIGHT, 0};
u16 easy_long_20[] = {UP, UP, UP, RIGHT, 0};
u16 easy_long_21[] = {RIGHT, RIGHT, UP, UP, 0};
u16 easy_long_22[] = {DOWN, LEFT, UP, UP, 0};
u16 easy_long_15[] = {RIGHT, RIGHT, RIGHT, RIGHT, 0};
u16 easy_long_16[] = {RIGHT, UP, UP, RIGHT, 0};
u16 easy_long_17[] = {LEFT, UP, UP, RIGHT, 0};
u16 easy_long_18[] = {LEFT, RIGHT, UP, UP, 0};
u16 normal_short_1[] = {CIRCLE, 0};
u16 normal_short_2[] = {CROSS, 0};
u16 normal_short_3[] = {CIRCLE, UP, 0};
u16 normal_short_4[] = {CROSS, DOWN, 0};
u16 normal_short_5[] = {CROSS, RIGHT, 0};
u16 normal_short_6[] = {CIRCLE, LEFT, 0};
u16 normal_short_7[] = {CIRCLE, UP, UP, 0};
u16 normal_short_8[] = {CROSS, DOWN, DOWN, 0};
u16 normal_short_9[] = {CIRCLE, LEFT, LEFT, 0};
u16 normal_short_10[] = {CROSS, RIGHT, RIGHT, 0};
u16 normal_short_11[] = {CIRCLE, UP, RIGHT, 0};
u16 normal_short_12[] = {CROSS, DOWN, LEFT, 0};
u16 normal_short_13[] = {CROSS, LEFT, UP, 0};
u16 normal_short_14[] = {CIRCLE, RIGHT, DOWN, 0};
u16 normal_short_15[] = {CROSS, LEFT, RIGHT, 0};
u16 normal_short_16[] = {CIRCLE, UP, DOWN, 0};
u16 normal_short_17[] = {CIRCLE, LEFT, LEFT, LEFT, 0};
u16 normal_short_18[] = {CROSS, UP, UP, UP, 0};
u16 normal_short_19[] = {CIRCLE, UP, RIGHT, RIGHT, 0};
u16 normal_short_20[] = {CROSS, LEFT, DOWN, DOWN, 0};
u16 normal_short_21[] = {CIRCLE, RIGHT, DOWN, RIGHT, 0};
u16 normal_short_22[] = {CROSS, LEFT, UP, LEFT, 0};
u16 normal_short_23[] = {CROSS, DOWN, DOWN, DOWN, 0};
u16 normal_short_24[] = {CIRCLE, RIGHT, RIGHT, RIGHT, 0};
u16 normal_short_25[] = {CROSS, RIGHT, RIGHT, UP, 0};
u16 normal_short_26[] = {CIRCLE, DOWN, DOWN, LEFT, 0};
u16 normal_short_27[] = {CIRCLE, DOWN, UP, DOWN, 0};
u16 normal_short_28[] = {CROSS, LEFT, RIGHT, LEFT, 0};
u16 normal_short_29[] = {CIRCLE, UP, LEFT, DOWN, 0};
u16 normal_short_30[] = {CROSS, DOWN, RIGHT, UP, 0};
u16 normal_short_31[] = {CIRCLE, RIGHT, UP, LEFT, 0};
u16 normal_short_32[] = {CROSS, RIGHT, DOWN, LEFT, 0};
u16 normal_short_33[] = {CROSS, RIGHT, RIGHT, RIGHT, DOWN, 0};
u16 normal_short_34[] = {CIRCLE, UP, UP, UP, RIGHT, 0};
u16 normal_short_35[] = {CROSS, LEFT, LEFT, UP, UP, 0};
u16 normal_short_36[] = {CIRCLE, DOWN, DOWN, LEFT, LEFT, 0};
u16 normal_short_37[] = {CIRCLE, RIGHT, RIGHT, LEFT, LEFT, 0};
u16 normal_short_38[] = {CROSS, DOWN, DOWN, UP, UP, 0};
u16 normal_short_39[] = {CIRCLE, LEFT, LEFT, UP, LEFT, 0};
u16 normal_short_40[] = {CROSS, UP, RIGHT, DOWN, RIGHT, 0};
u16 normal_short_41[] = {CIRCLE, RIGHT, RIGHT, UP, UP, DOWN, 0};
u16 normal_short_42[] = {CROSS, LEFT, DOWN, DOWN, RIGHT, RIGHT, 0};
u16 normal_long_2[] = {CROSS, 0};
u16 normal_long_1[] = {CIRCLE, RIGHT, 0};
u16 normal_long_0[] = {CROSS, DOWN, UP, 0};
u16 normal_long_13[] = {CROSS, RIGHT, 0};
u16 normal_long_14[] = {CROSS, LEFT, 0};
u16 normal_long_11[] = {CROSS, DOWN, 0};
u16 normal_long_12[] = {CROSS, UP, UP, 0};
u16 normal_long_9[] = {CIRCLE, UP, 0};
u16 normal_long_10[] = {CIRCLE, RIGHT, UP, 0};
u16 normal_long_7[] = {CROSS, LEFT, LEFT, 0};
u16 normal_long_8[] = {CROSS, RIGHT, LEFT, 0};
u16 normal_long_5[] = {CIRCLE, UP, RIGHT, 0};
u16 normal_long_6[] = {CROSS, LEFT, LEFT, LEFT, 0};
u16 normal_long_3[] = {CROSS, UP, UP, LEFT, 0};
u16 normal_long_4[] = {CIRCLE, UP, UP, RIGHT, RIGHT, 0};
u16 normal_long_27[] = {CIRCLE, 0};
u16 normal_long_28[] = {CIRCLE, LEFT, 0};
u16 normal_long_29[] = {CIRCLE, DOWN, 0};
u16 normal_long_30[] = {CIRCLE, RIGHT, RIGHT, 0};
u16 normal_long_23[] = {CROSS, UP, 0};
u16 normal_long_24[] = {CIRCLE, UP, UP, 0};
u16 normal_long_25[] = {CIRCLE, LEFT, UP, 0};
u16 normal_long_26[] = {CIRCLE, RIGHT, LEFT, 0};
u16 normal_long_19[] = {CROSS, DOWN, DOWN, 0};
u16 normal_long_20[] = {CROSS, DOWN, LEFT, 0};
u16 normal_long_21[] = {CIRCLE, DOWN, DOWN, DOWN, 0};
u16 normal_long_22[] = {CIRCLE, DOWN, LEFT, DOWN, 0};
u16 normal_long_15[] = {CIRCLE, RIGHT, RIGHT, RIGHT, 0};
u16 normal_long_16[] = {CROSS, DOWN, DOWN, UP, 0};
u16 normal_long_17[] = {CIRCLE, UP, LEFT, DOWN, 0};
u16 normal_long_18[] = {CROSS, LEFT, RIGHT, LEFT, RIGHT, 0};
u16 easy_short_0[] = {0};
u16 mix_short_1[] = {CIRCLE, 0};
u16 mix_short_2[] = {SQUARE, 0};
u16 mix_short_3[] = {TRIANGLE, TRIANGLE, 0};
u16 mix_short_4[] = {TRIANGLE, CIRCLE, CIRCLE, 0};
u16 mix_short_5[] = {CROSS, CROSS, 0};
u16 mix_short_6[] = {SQUARE, CIRCLE, 0};
u16 mix_short_7[] = {CIRCLE, SQUARE, SQUARE, 0};
u16 mix_short_8[] = {CIRCLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_9[] = {CIRCLE, RIGHT, CIRCLE, CIRCLE, 0};
u16 mix_short_10[] = {CROSS, DOWN, CROSS, CROSS, 0};
u16 mix_short_11[] = {CROSS, CIRCLE, 0};
u16 mix_short_12[] = {CIRCLE, LEFT, SQUARE, CIRCLE, 0};
u16 mix_short_13[] = {SQUARE, UP, CROSS, CROSS, 0};
u16 mix_short_14[] = {CROSS, DOWN, TRIANGLE, TRIANGLE, 0};
u16 mix_short_15[] = {CIRCLE, DOWN, CIRCLE, CROSS, 0};
u16 mix_short_16[] = {CROSS, RIGHT, RIGHT, CIRCLE, CIRCLE, 0};
u16 mix_short_17[] = {CROSS, CIRCLE, CIRCLE, 0};
u16 mix_short_18[] = {SQUARE, LEFT, SQUARE, SQUARE, 0};
u16 mix_short_19[] = {CIRCLE, DOWN, CROSS, CIRCLE, 0};
u16 mix_short_20[] = {CIRCLE, UP, TRIANGLE, CIRCLE, 0};
u16 mix_short_21[] = {CIRCLE, LEFT, SQUARE, SQUARE, 0};
u16 mix_short_22[] = {SQUARE, LEFT, LEFT, CIRCLE, CIRCLE, 0};
u16 mix_short_23[] = {TRIANGLE, UP, TRIANGLE, TRIANGLE, 0};
u16 mix_short_24[] = {TRIANGLE, UP, CROSS, CROSS, 0};
u16 mix_short_25[] = {CIRCLE, RIGHT, RIGHT, CIRCLE, CIRCLE, 0};
u16 mix_short_26[] = {SQUARE, LEFT, LEFT, SQUARE, SQUARE, 0};
u16 mix_short_27[] = {TRIANGLE, LEFT, SQUARE, TRIANGLE, 0};
u16 mix_short_28[] = {TRIANGLE, RIGHT, CIRCLE, TRIANGLE, 0};
u16 mix_short_29[] = {CIRCLE, RIGHT, LEFT, SQUARE, CIRCLE, 0};
u16 mix_short_30[] = {CROSS, DOWN, UP, CROSS, TRIANGLE, 0};
u16 mix_short_31[] = {CROSS, LEFT, LEFT, LEFT, SQUARE, SQUARE, 0};
u16 mix_short_32[] = {CIRCLE, RIGHT, RIGHT, RIGHT, CIRCLE, TRIANGLE, 0};
u16 mix_short_33[] = {CROSS, DOWN, DOWN, SQUARE, TRIANGLE, 0};
u16 mix_short_34[] = {CROSS, UP, UP, TRIANGLE, SQUARE, 0};
u16 mix_short_35[] = {SQUARE, UP, UP, CROSS, CIRCLE, 0};
u16 mix_short_36[] = {CIRCLE, RIGHT, RIGHT, SQUARE, TRIANGLE, 0};
u16 mix_short_37[] = {CIRCLE, RIGHT, DOWN, DOWN, CROSS, SQUARE, 0};
u16 mix_short_38[] = {SQUARE, LEFT, DOWN, RIGHT, CIRCLE, TRIANGLE, 0};
u16 mix_short_39[] = {CROSS, UP, RIGHT, TRIANGLE, SQUARE, 0};
u16 mix_short_40[] = {CROSS, DOWN, UP, DOWN, CROSS, TRIANGLE, 0};
u16 mix_short_41[] = {CROSS, DOWN, RIGHT, UP, SQUARE, CROSS, 0};
u16 mix_short_42[] = {CIRCLE, UP, LEFT, DOWN, RIGHT, TRIANGLE, SQUARE, 0};
u16 mix_long_2[] = {CIRCLE, CIRCLE, 0};
u16 mix_long_1[] = {TRIANGLE, UP, TRIANGLE, TRIANGLE, 0};
u16 mix_long_0[] = {CROSS, DOWN, CIRCLE, CIRCLE, 0};
u16 mix_long_13[] = {CIRCLE, SQUARE, SQUARE, 0};
u16 mix_long_14[] = {CROSS, TRIANGLE, TRIANGLE, 0};
u16 mix_long_11[] = {CROSS, CIRCLE, TRIANGLE, 0};
u16 mix_long_12[] = {SQUARE, TRIANGLE, CIRCLE, 0};
u16 mix_long_9[] = {CIRCLE, RIGHT, SQUARE, SQUARE, 0};
u16 mix_long_10[] = {SQUARE, LEFT, CIRCLE, CIRCLE, 0};
u16 mix_long_7[] = {CROSS, UP, TRIANGLE, CROSS, 0};
u16 mix_long_8[] = {CROSS, UP, CIRCLE, CROSS, 0};
u16 mix_long_5[] = {CIRCLE, LEFT, RIGHT, SQUARE, CIRCLE, 0};
u16 mix_long_6[] = {TRIANGLE, DOWN, UP, CROSS, TRIANGLE, 0};
u16 mix_long_3[] = {CIRCLE, UP, LEFT, DOWN, RIGHT, CIRCLE, CIRCLE, 0};
u16 mix_long_4[] = {SQUARE, UP, RIGHT, DOWN, LEFT, SQUARE, SQUARE, 0};
u16 mix_long_27[] = {SQUARE, CIRCLE, 0};
u16 mix_long_28[] = {CROSS, DOWN, SQUARE, SQUARE, 0};
u16 mix_long_29[] = {TRIANGLE, LEFT, SQUARE, CIRCLE, 0};
u16 mix_long_30[] = {TRIANGLE, UP, CROSS, CROSS, 0};
u16 mix_long_23[] = {SQUARE, LEFT, SQUARE, CIRCLE, 0};
u16 mix_long_24[] = {CROSS, DOWN, CROSS, SQUARE, 0};
u16 mix_long_25[] = {CIRCLE, LEFT, CIRCLE, CROSS, 0};
u16 mix_long_26[] = {TRIANGLE, UP, TRIANGLE, CIRCLE, 0};
u16 mix_long_19[] = {TRIANGLE, DOWN, CIRCLE, CIRCLE, 0};
u16 mix_long_20[] = {SQUARE, LEFT, DOWN, CROSS, CROSS, 0};
u16 mix_long_21[] = {TRIANGLE, UP, LEFT, SQUARE, SQUARE, 0};
u16 mix_long_22[] = {CROSS, DOWN, RIGHT, UP, TRIANGLE, TRIANGLE, 0};
u16 mix_long_15[] = {CROSS, DOWN, RIGHT, CIRCLE, TRIANGLE, 0};
u16 mix_long_16[] = {TRIANGLE, UP, LEFT, SQUARE, CROSS, 0};
u16 mix_long_17[] = {SQUARE, LEFT, DOWN, RIGHT, CIRCLE, TRIANGLE, 0};
u16 mix_long_18[] = {SQUARE, LEFT, DOWN, RIGHT, UP, TRIANGLE, SQUARE, 0};

u16 *shorty_easy_short[43] = {  /* ovl+0x4F64 */
    easy_short_0, easy_short_1, easy_short_2, easy_short_3, easy_short_4, easy_short_5, easy_short_6, easy_short_7,
    easy_short_8, easy_short_9, easy_short_10, easy_short_11, easy_short_12, easy_short_13, easy_short_14,
    easy_short_15, easy_short_16, easy_short_17, easy_short_18, easy_short_19, easy_short_20, easy_short_21,
    easy_short_22, easy_short_23, easy_short_24, easy_short_25, easy_short_26, easy_short_27, easy_short_28,
    easy_short_29, easy_short_30, easy_short_31, easy_short_32, easy_short_33, easy_short_34, easy_short_35,
    easy_short_36, easy_short_37, easy_short_38, easy_short_39, easy_short_40, easy_short_41, easy_short_42,
};

u16 *shorty_easy_long[31] = {  /* ovl+0x5010 */
    easy_long_0, easy_long_1, easy_long_2, easy_long_3, easy_long_4, easy_long_5, easy_long_6, easy_long_7,
    easy_long_8, easy_long_9, easy_long_10, easy_long_11, easy_long_12, easy_long_13, easy_long_14, easy_long_15,
    easy_long_16, easy_long_17, easy_long_18, easy_long_19, easy_long_20, easy_long_21, easy_long_22, easy_long_23,
    easy_long_24, easy_long_25, easy_long_26, easy_long_27, easy_long_28, easy_long_29, easy_long_30,
};

u16 *shorty_normal_short[43] = {  /* ovl+0x508C */
    easy_short_0, normal_short_1, normal_short_2, normal_short_3, normal_short_4, normal_short_5, normal_short_6,
    normal_short_7, normal_short_8, normal_short_9, normal_short_10, normal_short_11, normal_short_12,
    normal_short_13, normal_short_14, normal_short_15, normal_short_16, normal_short_17, normal_short_18,
    normal_short_19, normal_short_20, normal_short_21, normal_short_22, normal_short_23, normal_short_24,
    normal_short_25, normal_short_26, normal_short_27, normal_short_28, normal_short_29, normal_short_30,
    normal_short_31, normal_short_32, normal_short_33, normal_short_34, normal_short_35, normal_short_36,
    normal_short_37, normal_short_38, normal_short_39, normal_short_40, normal_short_41, normal_short_42,
};

u16 *shorty_normal_long[31] = {  /* ovl+0x5138 */
    normal_long_0, normal_long_1, normal_long_2, normal_long_3, normal_long_4, normal_long_5, normal_long_6,
    normal_long_7, normal_long_8, normal_long_9, normal_long_10, normal_long_11, normal_long_12, normal_long_13,
    normal_long_14, normal_long_15, normal_long_16, normal_long_17, normal_long_18, normal_long_19, normal_long_20,
    normal_long_21, normal_long_22, normal_long_23, normal_long_24, normal_long_25, normal_long_26, normal_long_27,
    normal_long_28, normal_long_29, normal_long_30,
};

u16 *shorty_mix_short[43] = {  /* ovl+0x51B4 */
    easy_short_0, mix_short_1, mix_short_2, mix_short_3, mix_short_4, mix_short_5, mix_short_6, mix_short_7,
    mix_short_8, mix_short_9, mix_short_10, mix_short_11, mix_short_12, mix_short_13, mix_short_14, mix_short_15,
    mix_short_16, mix_short_17, mix_short_18, mix_short_19, mix_short_20, mix_short_21, mix_short_22, mix_short_23,
    mix_short_24, mix_short_25, mix_short_26, mix_short_27, mix_short_28, mix_short_29, mix_short_30, mix_short_31,
    mix_short_32, mix_short_33, mix_short_34, mix_short_35, mix_short_36, mix_short_37, mix_short_38, mix_short_39,
    mix_short_40, mix_short_41, mix_short_42,
};

u16 *shorty_mix_long[31] = {  /* ovl+0x5260 */
    mix_long_0, mix_long_1, mix_long_2, mix_long_3, mix_long_4, mix_long_5, mix_long_6, mix_long_7, mix_long_8,
    mix_long_9, mix_long_10, mix_long_11, mix_long_12, mix_long_13, mix_long_14, mix_long_15, mix_long_16,
    mix_long_17, mix_long_18, mix_long_19, mix_long_20, mix_long_21, mix_long_22, mix_long_23, mix_long_24,
    mix_long_25, mix_long_26, mix_long_27, mix_long_28, mix_long_29, mix_long_30,
};
