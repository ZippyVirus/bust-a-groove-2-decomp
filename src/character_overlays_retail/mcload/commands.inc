/*
 * commands.inc -- the command lists of McLoad's moves, and the six tables that name them (data.c includes this file).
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
u16 easy_short_2[] = {RIGHT, DOWN, 0};
u16 easy_short_3[] = {UP, LEFT, 0};
u16 easy_short_4[] = {UP, UP, 0};
u16 easy_short_5[] = {RIGHT, UP, 0};
u16 easy_short_6[] = {UP, LEFT, UP, 0};
u16 easy_short_7[] = {LEFT, UP, 0};
u16 easy_short_8[] = {DOWN, UP, 0};
u16 easy_short_9[] = {LEFT, DOWN, 0};
u16 easy_short_10[] = {RIGHT, LEFT, UP, 0};
u16 easy_short_11[] = {UP, UP, UP, 0};
u16 easy_short_12[] = {LEFT, RIGHT, 0};
u16 easy_short_13[] = {DOWN, RIGHT, UP, 0};
u16 easy_short_14[] = {DOWN, RIGHT, LEFT, 0};
u16 easy_short_15[] = {LEFT, LEFT, DOWN, 0};
u16 easy_short_16[] = {LEFT, DOWN, LEFT, 0};
u16 easy_short_17[] = {UP, UP, LEFT, 0};
u16 easy_short_18[] = {LEFT, LEFT, LEFT, 0};
u16 easy_short_19[] = {RIGHT, RIGHT, RIGHT, 0};
u16 easy_short_20[] = {UP, LEFT, LEFT, 0};
u16 easy_short_21[] = {UP, DOWN, LEFT, 0};
u16 easy_short_22[] = {UP, DOWN, RIGHT, 0};
u16 easy_short_23[] = {UP, UP, RIGHT, 0};
u16 easy_short_24[] = {DOWN, LEFT, DOWN, 0};
u16 easy_short_25[] = {UP, RIGHT, LEFT, DOWN, 0};
u16 easy_short_26[] = {DOWN, DOWN, UP, UP, 0};
u16 easy_short_27[] = {DOWN, DOWN, DOWN, 0};
u16 easy_short_28[] = {UP, DOWN, DOWN, DOWN, 0};
u16 easy_short_29[] = {UP, DOWN, DOWN, LEFT, 0};
u16 easy_short_30[] = {LEFT, UP, RIGHT, UP, 0};
u16 easy_short_31[] = {UP, DOWN, UP, DOWN, 0};
u16 easy_short_32[] = {UP, DOWN, RIGHT, RIGHT, 0};
u16 easy_short_33[] = {UP, RIGHT, RIGHT, RIGHT, 0};
u16 easy_short_34[] = {RIGHT, RIGHT, RIGHT, UP, 0};
u16 easy_short_35[] = {RIGHT, LEFT, RIGHT, LEFT, 0};
u16 easy_short_36[] = {LEFT, LEFT, DOWN, UP, 0};
u16 easy_short_37[] = {UP, RIGHT, DOWN, LEFT, 0};
u16 easy_short_38[] = {LEFT, RIGHT, DOWN, UP, 0};
u16 easy_short_39[] = {DOWN, UP, UP, DOWN, 0};
u16 easy_short_40[] = {RIGHT, UP, LEFT, DOWN, 0};
u16 easy_short_41[] = {DOWN, RIGHT, UP, LEFT, LEFT, 0};
u16 easy_short_42[] = {UP, RIGHT, LEFT, UP, UP, 0};
u16 easy_long_2[] = {RIGHT, 0};
u16 easy_long_1[] = {UP, DOWN, 0};
u16 easy_long_0[] = {RIGHT, RIGHT, UP, 0};
u16 easy_long_13[] = {DOWN, DOWN, 0};
u16 easy_long_14[] = {LEFT, LEFT, 0};
u16 easy_long_11[] = {DOWN, LEFT, 0};
u16 easy_long_12[] = {UP, RIGHT, 0};
u16 easy_long_9[] = {RIGHT, LEFT, LEFT, 0};
u16 easy_long_10[] = {DOWN, UP, DOWN, 0};
u16 easy_long_7[] = {LEFT, LEFT, RIGHT, RIGHT, 0};
u16 easy_long_8[] = {UP, UP, UP, UP, 0};
u16 easy_long_5[] = {UP, RIGHT, DOWN, DOWN, 0};
u16 easy_long_6[] = {DOWN, RIGHT, DOWN, LEFT, 0};
u16 easy_long_3[] = {RIGHT, UP, DOWN, UP, 0};
u16 easy_long_4[] = {RIGHT, DOWN, RIGHT, LEFT, 0};
u16 easy_long_27[] = {RIGHT, LEFT, 0};
u16 easy_long_28[] = {RIGHT, DOWN, 0};
u16 easy_long_29[] = {RIGHT, RIGHT, 0};
u16 easy_long_30[] = {LEFT, LEFT, UP, 0};
u16 easy_long_23[] = {UP, LEFT, 0};
u16 easy_long_24[] = {RIGHT, DOWN, RIGHT, 0};
u16 easy_long_25[] = {DOWN, RIGHT, RIGHT, 0};
u16 easy_long_26[] = {RIGHT, LEFT, DOWN, 0};
u16 easy_long_19[] = {RIGHT, DOWN, RIGHT, UP, 0};
u16 easy_long_20[] = {DOWN, UP, DOWN, LEFT, 0};
u16 easy_long_21[] = {UP, LEFT, RIGHT, LEFT, 0};
u16 easy_long_22[] = {UP, LEFT, RIGHT, DOWN, 0};
u16 easy_long_15[] = {LEFT, DOWN, UP, UP, 0};
u16 easy_long_16[] = {RIGHT, DOWN, RIGHT, DOWN, 0};
u16 easy_long_17[] = {RIGHT, LEFT, RIGHT, DOWN, UP, 0};
u16 easy_long_18[] = {RIGHT, UP, DOWN, DOWN, LEFT, 0};
u16 normal_short_1[] = {CROSS, 0};
u16 normal_short_2[] = {CROSS, DOWN, RIGHT, 0};
u16 normal_short_3[] = {CIRCLE, RIGHT, LEFT, 0};
u16 normal_short_4[] = {CROSS, RIGHT, LEFT, UP, 0};
u16 normal_short_5[] = {CIRCLE, UP, 0};
u16 normal_short_6[] = {CROSS, UP, DOWN, 0};
u16 normal_short_7[] = {CROSS, UP, LEFT, 0};
u16 normal_short_8[] = {CIRCLE, LEFT, UP, DOWN, 0};
u16 normal_short_9[] = {CIRCLE, UP, DOWN, RIGHT, 0};
u16 normal_short_10[] = {CROSS, DOWN, RIGHT, LEFT, 0};
u16 normal_short_11[] = {CROSS, RIGHT, LEFT, 0};
u16 normal_short_12[] = {CIRCLE, DOWN, LEFT, UP, 0};
u16 normal_short_13[] = {CIRCLE, LEFT, UP, LEFT, 0};
u16 normal_short_14[] = {CROSS, DOWN, RIGHT, DOWN, 0};
u16 normal_short_15[] = {CROSS, DOWN, UP, LEFT, 0};
u16 normal_short_16[] = {CIRCLE, UP, LEFT, RIGHT, 0};
u16 normal_short_17[] = {CIRCLE, RIGHT, UP, RIGHT, 0};
u16 normal_short_18[] = {CROSS, UP, LEFT, UP, 0};
u16 normal_short_19[] = {CROSS, UP, RIGHT, DOWN, 0};
u16 normal_short_20[] = {CIRCLE, LEFT, DOWN, RIGHT, 0};
u16 normal_short_21[] = {CIRCLE, RIGHT, UP, RIGHT, UP, 0};
u16 normal_short_22[] = {CROSS, LEFT, DOWN, LEFT, DOWN, 0};
u16 normal_short_23[] = {CROSS, RIGHT, LEFT, DOWN, 0};
u16 normal_short_24[] = {CIRCLE, UP, DOWN, LEFT, 0};
u16 normal_short_25[] = {CIRCLE, DOWN, RIGHT, LEFT, 0};
u16 normal_short_26[] = {CROSS, UP, DOWN, DOWN, UP, 0};
u16 normal_short_27[] = {CROSS, LEFT, UP, UP, LEFT, 0};
u16 normal_short_28[] = {CIRCLE, RIGHT, DOWN, DOWN, RIGHT, 0};
u16 normal_short_29[] = {CIRCLE, LEFT, UP, LEFT, UP, 0};
u16 normal_short_30[] = {CROSS, DOWN, DOWN, RIGHT, RIGHT, DOWN, 0};
u16 normal_short_31[] = {CROSS, LEFT, UP, RIGHT, 0};
u16 normal_short_32[] = {CIRCLE, UP, UP, RIGHT, DOWN, 0};
u16 normal_short_33[] = {CIRCLE, DOWN, RIGHT, RIGHT, LEFT, 0};
u16 normal_short_34[] = {CROSS, RIGHT, LEFT, LEFT, UP, 0};
u16 normal_short_35[] = {CROSS, DOWN, DOWN, UP, LEFT, LEFT, 0};
u16 normal_short_36[] = {CIRCLE, UP, UP, RIGHT, RIGHT, RIGHT, 0};
u16 normal_short_37[] = {CROSS, RIGHT, RIGHT, DOWN, UP, 0};
u16 normal_short_38[] = {CIRCLE, RIGHT, DOWN, UP, RIGHT, RIGHT, 0};
u16 normal_short_39[] = {CIRCLE, DOWN, UP, RIGHT, RIGHT, LEFT, 0};
u16 normal_short_40[] = {CROSS, UP, DOWN, UP, DOWN, UP, 0};
u16 normal_short_41[] = {CROSS, UP, RIGHT, RIGHT, UP, DOWN, 0};
u16 normal_short_42[] = {CROSS, UP, DOWN, UP, DOWN, RIGHT, RIGHT, 0};
u16 normal_long_2[] = {CROSS, RIGHT, 0};
u16 normal_long_1[] = {CIRCLE, DOWN, LEFT, 0};
u16 normal_long_0[] = {CROSS, UP, RIGHT, UP, 0};
u16 normal_long_13[] = {CROSS, LEFT, LEFT, 0};
u16 normal_long_14[] = {CIRCLE, UP, RIGHT, 0};
u16 normal_long_11[] = {CIRCLE, DOWN, DOWN, UP, 0};
u16 normal_long_12[] = {CROSS, LEFT, LEFT, RIGHT, 0};
u16 normal_long_9[] = {CROSS, DOWN, LEFT, DOWN, 0};
u16 normal_long_10[] = {CIRCLE, UP, RIGHT, UP, 0};
u16 normal_long_7[] = {CIRCLE, RIGHT, UP, UP, RIGHT, 0};
u16 normal_long_8[] = {CROSS, LEFT, DOWN, DOWN, LEFT, 0};
u16 normal_long_5[] = {CROSS, RIGHT, LEFT, DOWN, UP, 0};
u16 normal_long_6[] = {CIRCLE, DOWN, RIGHT, UP, LEFT, 0};
u16 normal_long_3[] = {CIRCLE, DOWN, UP, DOWN, UP, DOWN, 0};
u16 normal_long_4[] = {CROSS, LEFT, LEFT, UP, RIGHT, RIGHT, 0};
u16 normal_long_27[] = {CIRCLE, RIGHT, RIGHT, 0};
u16 normal_long_28[] = {CROSS, UP, UP, RIGHT, 0};
u16 normal_long_29[] = {CIRCLE, LEFT, LEFT, DOWN, 0};
u16 normal_long_30[] = {CROSS, LEFT, DOWN, UP, 0};
u16 normal_long_23[] = {CROSS, UP, LEFT, UP, 0};
u16 normal_long_24[] = {CIRCLE, RIGHT, DOWN, RIGHT, 0};
u16 normal_long_25[] = {CROSS, UP, RIGHT, LEFT, 0};
u16 normal_long_26[] = {CIRCLE, UP, DOWN, LEFT, LEFT, 0};
u16 normal_long_19[] = {CIRCLE, LEFT, RIGHT, DOWN, 0};
u16 normal_long_20[] = {CROSS, DOWN, UP, LEFT, 0};
u16 normal_long_21[] = {CIRCLE, RIGHT, DOWN, LEFT, RIGHT, 0};
u16 normal_long_22[] = {CROSS, UP, DOWN, RIGHT, RIGHT, UP, 0};
u16 normal_long_15[] = {CROSS, DOWN, UP, UP, LEFT, 0};
u16 normal_long_16[] = {CIRCLE, UP, LEFT, LEFT, RIGHT, 0};
u16 normal_long_17[] = {CIRCLE, DOWN, RIGHT, RIGHT, RIGHT, DOWN, 0};
u16 normal_long_18[] = {CROSS, UP, DOWN, RIGHT, RIGHT, LEFT, 0};
u16 easy_short_0[] = {0};
u16 mix_short_1[] = {CIRCLE, 0};
u16 mix_short_2[] = {CIRCLE, RIGHT, RIGHT, 0};
u16 mix_short_3[] = {CROSS, DOWN, DOWN, 0};
u16 mix_short_4[] = {SQUARE, LEFT, LEFT, LEFT, 0};
u16 mix_short_5[] = {SQUARE, LEFT, LEFT, 0};
u16 mix_short_6[] = {TRIANGLE, LEFT, LEFT, LEFT, 0};
u16 mix_short_7[] = {CROSS, UP, UP, UP, 0};
u16 mix_short_8[] = {CIRCLE, UP, UP, UP, 0};
u16 mix_short_9[] = {CIRCLE, RIGHT, RIGHT, RIGHT, 0};
u16 mix_short_10[] = {TRIANGLE, LEFT, LEFT, LEFT, LEFT, 0};
u16 mix_short_11[] = {TRIANGLE, DOWN, DOWN, 0};
u16 mix_short_12[] = {SQUARE, RIGHT, RIGHT, RIGHT, 0};
u16 mix_short_13[] = {CIRCLE, RIGHT, RIGHT, RIGHT, RIGHT, 0};
u16 mix_short_14[] = {CROSS, DOWN, DOWN, DOWN, DOWN, 0};
u16 mix_short_15[] = {SQUARE, LEFT, LEFT, LEFT, LEFT, 0};
u16 mix_short_16[] = {TRIANGLE, DOWN, DOWN, DOWN, DOWN, 0};
u16 mix_short_17[] = {CROSS, DOWN, UP, 0};
u16 mix_short_18[] = {CIRCLE, LEFT, LEFT, RIGHT, 0};
u16 mix_short_19[] = {TRIANGLE, UP, UP, UP, UP, 0};
u16 mix_short_20[] = {SQUARE, DOWN, DOWN, DOWN, DOWN, 0};
u16 mix_short_21[] = {TRIANGLE, RIGHT, RIGHT, RIGHT, RIGHT, RIGHT, 0};
u16 mix_short_22[] = {SQUARE, LEFT, LEFT, LEFT, LEFT, LEFT, 0};
u16 mix_short_23[] = {SQUARE, RIGHT, LEFT, 0};
u16 mix_short_24[] = {SQUARE, UP, UP, DOWN, 0};
u16 mix_short_25[] = {CROSS, RIGHT, RIGHT, RIGHT, UP, 0};
u16 mix_short_26[] = {TRIANGLE, UP, UP, UP, UP, LEFT, 0};
u16 mix_short_27[] = {CROSS, UP, UP, UP, UP, UP, 0};
u16 mix_short_28[] = {CIRCLE, DOWN, DOWN, DOWN, DOWN, DOWN, 0};
u16 mix_short_29[] = {TRIANGLE, DOWN, DOWN, DOWN, DOWN, UP, 0};
u16 mix_short_30[] = {CIRCLE, UP, UP, UP, UP, DOWN, 0};
u16 mix_short_31[] = {CIRCLE, DOWN, DOWN, DOWN, DOWN, LEFT, 0};
u16 mix_short_32[] = {TRIANGLE, RIGHT, RIGHT, RIGHT, RIGHT, UP, 0};
u16 mix_short_33[] = {CIRCLE, LEFT, LEFT, LEFT, LEFT, DOWN, 0};
u16 mix_short_34[] = {SQUARE, LEFT, LEFT, LEFT, LEFT, UP, 0};
u16 mix_short_35[] = {CROSS, LEFT, LEFT, LEFT, LEFT, LEFT, LEFT, 0};
u16 mix_short_36[] = {SQUARE, RIGHT, RIGHT, RIGHT, RIGHT, RIGHT, UP, 0};
u16 mix_short_37[] = {SQUARE, UP, UP, UP, UP, RIGHT, 0};
u16 mix_short_38[] = {CIRCLE, LEFT, LEFT, LEFT, LEFT, LEFT, DOWN, 0};
u16 mix_short_39[] = {CIRCLE, CIRCLE, DOWN, DOWN, DOWN, DOWN, LEFT, 0};
u16 mix_short_40[] = {CROSS, CROSS, UP, UP, UP, UP, RIGHT, 0};
u16 mix_short_41[] = {CROSS, CIRCLE, RIGHT, RIGHT, RIGHT, RIGHT, UP, 0};
u16 mix_short_42[] = {SQUARE, TRIANGLE, UP, UP, UP, UP, DOWN, 0};
u16 mix_long_2[] = {CIRCLE, CIRCLE, DOWN, 0};
u16 mix_long_1[] = {CIRCLE, CIRCLE, CIRCLE, LEFT, 0};
u16 mix_long_0[] = {CROSS, CROSS, CROSS, CROSS, RIGHT, 0};
u16 mix_long_13[] = {CIRCLE, CIRCLE, UP, 0};
u16 mix_long_14[] = {CROSS, CROSS, DOWN, 0};
u16 mix_long_11[] = {TRIANGLE, TRIANGLE, DOWN, 0};
u16 mix_long_12[] = {SQUARE, SQUARE, LEFT, 0};
u16 mix_long_9[] = {CROSS, CROSS, CROSS, UP, 0};
u16 mix_long_10[] = {SQUARE, SQUARE, SQUARE, RIGHT, 0};
u16 mix_long_7[] = {SQUARE, SQUARE, SQUARE, LEFT, 0};
u16 mix_long_8[] = {SQUARE, SQUARE, SQUARE, UP, UP, 0};
u16 mix_long_5[] = {TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, DOWN, 0};
u16 mix_long_6[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, UP, 0};
u16 mix_long_3[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, CROSS, CIRCLE, 0};
u16 mix_long_4[] = {CROSS, CROSS, CROSS, CROSS, TRIANGLE, RIGHT, 0};
u16 mix_long_27[] = {CROSS, 0};
u16 mix_long_28[] = {CROSS, CIRCLE, 0};
u16 mix_long_29[] = {SQUARE, CROSS, CROSS, 0};
u16 mix_long_30[] = {TRIANGLE, CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_long_23[] = {CIRCLE, CIRCLE, 0};
u16 mix_long_24[] = {CIRCLE, CROSS, CROSS, 0};
u16 mix_long_25[] = {CROSS, TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_long_26[] = {SQUARE, SQUARE, SQUARE, SQUARE, SQUARE, 0};
u16 mix_long_19[] = {CROSS, CROSS, CIRCLE, CIRCLE, 0};
u16 mix_long_20[] = {CROSS, CROSS, TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_long_21[] = {CROSS, SQUARE, SQUARE, SQUARE, SQUARE, 0};
u16 mix_long_22[] = {CIRCLE, TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_long_15[] = {TRIANGLE, TRIANGLE, TRIANGLE, CIRCLE, CIRCLE, 0};
u16 mix_long_16[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, TRIANGLE, 0};
u16 mix_long_17[] = {CIRCLE, CIRCLE, CIRCLE, CROSS, CIRCLE, CIRCLE, 0};
u16 mix_long_18[] = {CIRCLE, CROSS, CIRCLE, CROSS, CIRCLE, CROSS, CIRCLE, 0};

u16 *mcload_easy_short[43] = {  /* ovl+0x381C */
    easy_short_0, easy_short_1, easy_short_2, easy_short_3, easy_short_4, easy_short_5, easy_short_6, easy_short_7,
    easy_short_8, easy_short_9, easy_short_10, easy_short_11, easy_short_12, easy_short_13, easy_short_14,
    easy_short_15, easy_short_16, easy_short_17, easy_short_18, easy_short_19, easy_short_20, easy_short_21,
    easy_short_22, easy_short_23, easy_short_24, easy_short_25, easy_short_26, easy_short_27, easy_short_28,
    easy_short_29, easy_short_30, easy_short_31, easy_short_32, easy_short_33, easy_short_34, easy_short_35,
    easy_short_36, easy_short_37, easy_short_38, easy_short_39, easy_short_40, easy_short_41, easy_short_42,
};

u16 *mcload_easy_long[31] = {  /* ovl+0x38C8 */
    easy_long_0, easy_long_1, easy_long_2, easy_long_3, easy_long_4, easy_long_5, easy_long_6, easy_long_7, easy_long_8,
    easy_long_9, easy_long_10, easy_long_11, easy_long_12, easy_long_13, easy_long_14, easy_long_15, easy_long_16,
    easy_long_17, easy_long_18, easy_long_19, easy_long_20, easy_long_21, easy_long_22, easy_long_23, easy_long_24,
    easy_long_25, easy_long_26, easy_long_27, easy_long_28, easy_long_29, easy_long_30,
};

u16 *mcload_normal_short[43] = {  /* ovl+0x3944 */
    easy_short_0, normal_short_1, normal_short_2, normal_short_3, normal_short_4, normal_short_5, normal_short_6,
    normal_short_7, normal_short_8, normal_short_9, normal_short_10, normal_short_11, normal_short_12, normal_short_13,
    normal_short_14, normal_short_15, normal_short_16, normal_short_17, normal_short_18, normal_short_19,
    normal_short_20, normal_short_21, normal_short_22, normal_short_23, normal_short_24, normal_short_25,
    normal_short_26, normal_short_27, normal_short_28, normal_short_29, normal_short_30, normal_short_31,
    normal_short_32, normal_short_33, normal_short_34, normal_short_35, normal_short_36, normal_short_37,
    normal_short_38, normal_short_39, normal_short_40, normal_short_41, normal_short_42,
};

u16 *mcload_normal_long[31] = {  /* ovl+0x39F0 */
    normal_long_0, normal_long_1, normal_long_2, normal_long_3, normal_long_4, normal_long_5, normal_long_6,
    normal_long_7, normal_long_8, normal_long_9, normal_long_10, normal_long_11, normal_long_12, normal_long_13,
    normal_long_14, normal_long_15, normal_long_16, normal_long_17, normal_long_18, normal_long_19, normal_long_20,
    normal_long_21, normal_long_22, normal_long_23, normal_long_24, normal_long_25, normal_long_26, normal_long_27,
    normal_long_28, normal_long_29, normal_long_30,
};

u16 *mcload_mix_short[43] = {  /* ovl+0x3A6C */
    easy_short_0, mix_short_1, mix_short_2, mix_short_3, mix_short_4, mix_short_5, mix_short_6, mix_short_7,
    mix_short_8, mix_short_9, mix_short_10, mix_short_11, mix_short_12, mix_short_13, mix_short_14, mix_short_15,
    mix_short_16, mix_short_17, mix_short_18, mix_short_19, mix_short_20, mix_short_21, mix_short_22, mix_short_23,
    mix_short_24, mix_short_25, mix_short_26, mix_short_27, mix_short_28, mix_short_29, mix_short_30, mix_short_31,
    mix_short_32, mix_short_33, mix_short_34, mix_short_35, mix_short_36, mix_short_37, mix_short_38, mix_short_39,
    mix_short_40, mix_short_41, mix_short_42,
};

u16 *mcload_mix_long[31] = {  /* ovl+0x3B18 */
    mix_long_0, mix_long_1, mix_long_2, mix_long_3, mix_long_4, mix_long_5, mix_long_6, mix_long_7, mix_long_8,
    mix_long_9, mix_long_10, mix_long_11, mix_long_12, mix_long_13, mix_long_14, mix_long_15, mix_long_16, mix_long_17,
    mix_long_18, mix_long_19, mix_long_20, mix_long_21, mix_long_22, mix_long_23, mix_long_24, mix_long_25, mix_long_26,
    mix_long_27, mix_long_28, mix_long_29, mix_long_30,
};
