/*
 * commands.inc -- the command lists of Hiro's moves, and the six tables that name them (data.c includes this file).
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
u16 easy_short_2[] = {DOWN, DOWN, 0};
u16 easy_short_3[] = {LEFT, DOWN, 0};
u16 easy_short_4[] = {UP, RIGHT, 0};
u16 easy_short_5[] = {DOWN, LEFT, 0};
u16 easy_short_6[] = {RIGHT, DOWN, 0};
u16 easy_short_7[] = {LEFT, UP, UP, 0};
u16 easy_short_8[] = {UP, UP, RIGHT, 0};
u16 easy_short_9[] = {UP, DOWN, DOWN, 0};
u16 easy_short_10[] = {UP, LEFT, DOWN, 0};
u16 easy_short_11[] = {RIGHT, UP, UP, 0};
u16 easy_short_12[] = {LEFT, DOWN, DOWN, 0};
u16 easy_short_13[] = {UP, LEFT, UP, 0};
u16 easy_short_14[] = {RIGHT, UP, LEFT, 0};
u16 easy_short_15[] = {DOWN, LEFT, DOWN, 0};
u16 easy_short_16[] = {DOWN, DOWN, UP, 0};
u16 easy_short_17[] = {RIGHT, DOWN, UP, 0};
u16 easy_short_18[] = {LEFT, RIGHT, DOWN, 0};
u16 easy_short_19[] = {UP, LEFT, RIGHT, 0};
u16 easy_short_20[] = {LEFT, DOWN, RIGHT, 0};
u16 easy_short_21[] = {DOWN, RIGHT, LEFT, 0};
u16 easy_short_22[] = {DOWN, LEFT, UP, 0};
u16 easy_short_23[] = {LEFT, UP, DOWN, 0};
u16 easy_short_24[] = {RIGHT, DOWN, LEFT, 0};
u16 easy_short_25[] = {RIGHT, UP, UP, LEFT, 0};
u16 easy_short_26[] = {DOWN, LEFT, UP, UP, 0};
u16 easy_short_27[] = {LEFT, DOWN, LEFT, 0};
u16 easy_short_28[] = {UP, RIGHT, LEFT, 0};
u16 easy_short_29[] = {DOWN, LEFT, RIGHT, 0};
u16 easy_short_30[] = {LEFT, RIGHT, LEFT, 0};
u16 easy_short_31[] = {UP, DOWN, RIGHT, 0};
u16 easy_short_32[] = {DOWN, UP, LEFT, 0};
u16 easy_short_33[] = {UP, RIGHT, RIGHT, LEFT, 0};
u16 easy_short_34[] = {RIGHT, LEFT, DOWN, DOWN, 0};
u16 easy_short_35[] = {UP, UP, DOWN, LEFT, 0};
u16 easy_short_36[] = {DOWN, UP, DOWN, LEFT, 0};
u16 easy_short_37[] = {DOWN, DOWN, RIGHT, UP, 0};
u16 easy_short_38[] = {DOWN, LEFT, LEFT, UP, 0};
u16 easy_short_39[] = {RIGHT, LEFT, RIGHT, LEFT, 0};
u16 easy_short_40[] = {UP, LEFT, RIGHT, UP, UP, 0};
u16 easy_short_41[] = {DOWN, RIGHT, LEFT, RIGHT, 0};
u16 easy_short_42[] = {UP, DOWN, RIGHT, DOWN, LEFT, 0};
u16 easy_long_2[] = {RIGHT, 0};
u16 easy_long_1[] = {UP, UP, 0};
u16 easy_long_0[] = {DOWN, LEFT, LEFT, 0};
u16 easy_long_13[] = {UP, 0};
u16 easy_long_14[] = {UP, DOWN, 0};
u16 easy_long_11[] = {DOWN, RIGHT, 0};
u16 easy_long_12[] = {LEFT, UP, 0};
u16 easy_long_9[] = {DOWN, UP, 0};
u16 easy_long_10[] = {DOWN, UP, UP, 0};
u16 easy_long_7[] = {RIGHT, LEFT, RIGHT, 0};
u16 easy_long_8[] = {DOWN, UP, LEFT, 0};
u16 easy_long_5[] = {UP, UP, LEFT, DOWN, 0};
u16 easy_long_6[] = {DOWN, UP, LEFT, RIGHT, 0};
u16 easy_long_3[] = {LEFT, UP, RIGHT, DOWN, 0};
u16 easy_long_4[] = {UP, LEFT, UP, RIGHT, DOWN, 0};
u16 easy_long_27[] = {DOWN, 0};
u16 easy_long_28[] = {UP, LEFT, 0};
u16 easy_long_29[] = {RIGHT, LEFT, 0};
u16 easy_long_30[] = {UP, DOWN, LEFT, 0};
u16 easy_long_23[] = {RIGHT, UP, 0};
u16 easy_long_24[] = {UP, DOWN, UP, 0};
u16 easy_long_25[] = {RIGHT, LEFT, DOWN, 0};
u16 easy_long_26[] = {DOWN, LEFT, DOWN, LEFT, 0};
u16 easy_long_19[] = {LEFT, LEFT, RIGHT, 0};
u16 easy_long_20[] = {LEFT, RIGHT, RIGHT, 0};
u16 easy_long_21[] = {DOWN, DOWN, LEFT, 0};
u16 easy_long_22[] = {UP, RIGHT, UP, DOWN, 0};
u16 easy_long_15[] = {LEFT, UP, RIGHT, 0};
u16 easy_long_16[] = {LEFT, RIGHT, DOWN, RIGHT, 0};
u16 easy_long_17[] = {UP, LEFT, DOWN, UP, 0};
u16 easy_long_18[] = {UP, UP, DOWN, RIGHT, DOWN, 0};
u16 normal_short_1[] = {CIRCLE, 0};
u16 normal_short_2[] = {CIRCLE, UP, RIGHT, 0};
u16 normal_short_3[] = {CIRCLE, DOWN, DOWN, 0};
u16 normal_short_4[] = {CIRCLE, UP, DOWN, UP, 0};
u16 normal_short_5[] = {CIRCLE, RIGHT, 0};
u16 normal_short_6[] = {CROSS, DOWN, DOWN, 0};
u16 normal_short_7[] = {CROSS, RIGHT, UP, 0};
u16 normal_short_8[] = {CROSS, LEFT, LEFT, RIGHT, 0};
u16 normal_short_9[] = {CIRCLE, UP, UP, RIGHT, 0};
u16 normal_short_10[] = {CIRCLE, LEFT, UP, RIGHT, 0};
u16 normal_short_11[] = {CROSS, DOWN, UP, 0};
u16 normal_short_12[] = {CIRCLE, LEFT, RIGHT, RIGHT, 0};
u16 normal_short_13[] = {CROSS, LEFT, LEFT, UP, 0};
u16 normal_short_14[] = {CROSS, LEFT, RIGHT, RIGHT, 0};
u16 normal_short_15[] = {CIRCLE, RIGHT, UP, DOWN, 0};
u16 normal_short_16[] = {CIRCLE, DOWN, LEFT, RIGHT, 0};
u16 normal_short_17[] = {CIRCLE, LEFT, RIGHT, 0};
u16 normal_short_18[] = {CIRCLE, DOWN, UP, UP, 0};
u16 normal_short_19[] = {CIRCLE, LEFT, DOWN, DOWN, 0};
u16 normal_short_20[] = {CROSS, RIGHT, UP, RIGHT, 0};
u16 normal_short_21[] = {CROSS, RIGHT, RIGHT, RIGHT, DOWN, 0};
u16 normal_short_22[] = {CIRCLE, LEFT, DOWN, RIGHT, UP, 0};
u16 normal_short_23[] = {CROSS, RIGHT, UP, UP, 0};
u16 normal_short_24[] = {CIRCLE, UP, RIGHT, UP, 0};
u16 normal_short_25[] = {CIRCLE, DOWN, UP, LEFT, 0};
u16 normal_short_26[] = {CROSS, DOWN, RIGHT, RIGHT, DOWN, 0};
u16 normal_short_27[] = {CIRCLE, LEFT, LEFT, UP, UP, 0};
u16 normal_short_28[] = {CROSS, LEFT, RIGHT, LEFT, RIGHT, 0};
u16 normal_short_29[] = {CIRCLE, LEFT, DOWN, LEFT, DOWN, 0};
u16 normal_short_30[] = {CIRCLE, UP, DOWN, DOWN, DOWN, UP, 0};
u16 normal_short_31[] = {CROSS, RIGHT, LEFT, DOWN, 0};
u16 normal_short_32[] = {CIRCLE, DOWN, LEFT, RIGHT, RIGHT, 0};
u16 normal_short_33[] = {CIRCLE, DOWN, RIGHT, RIGHT, UP, 0};
u16 normal_short_34[] = {CROSS, UP, DOWN, UP, DOWN, 0};
u16 normal_short_35[] = {CIRCLE, UP, UP, UP, DOWN, DOWN, 0};
u16 normal_short_36[] = {CIRCLE, UP, RIGHT, RIGHT, LEFT, LEFT, 0};
u16 normal_short_37[] = {CIRCLE, RIGHT, DOWN, LEFT, UP, 0};
u16 normal_short_38[] = {CROSS, DOWN, RIGHT, LEFT, DOWN, 0};
u16 normal_short_39[] = {CROSS, LEFT, RIGHT, DOWN, RIGHT, DOWN, 0};
u16 normal_short_40[] = {CIRCLE, RIGHT, LEFT, RIGHT, DOWN, DOWN, 0};
u16 normal_short_41[] = {CROSS, RIGHT, DOWN, UP, DOWN, UP, 0};
u16 normal_short_42[] = {CIRCLE, DOWN, LEFT, DOWN, RIGHT, DOWN, 0};
u16 normal_long_2[] = {CIRCLE, DOWN, 0};
u16 normal_long_1[] = {CROSS, UP, DOWN, 0};
u16 normal_long_0[] = {CIRCLE, LEFT, RIGHT, LEFT, 0};
u16 normal_long_13[] = {CIRCLE, DOWN, DOWN, 0};
u16 normal_long_14[] = {CROSS, UP, UP, 0};
u16 normal_long_11[] = {CIRCLE, RIGHT, UP, 0};
u16 normal_long_12[] = {CROSS, LEFT, DOWN, 0};
u16 normal_long_9[] = {CROSS, UP, DOWN, UP, 0};
u16 normal_long_10[] = {CIRCLE, LEFT, RIGHT, UP, 0};
u16 normal_long_7[] = {CIRCLE, RIGHT, LEFT, DOWN, 0};
u16 normal_long_8[] = {CROSS, RIGHT, UP, UP, 0};
u16 normal_long_5[] = {CIRCLE, DOWN, UP, DOWN, UP, 0};
u16 normal_long_6[] = {CROSS, RIGHT, LEFT, RIGHT, LEFT, 0};
u16 normal_long_3[] = {CROSS, LEFT, DOWN, UP, UP, 0};
u16 normal_long_4[] = {CIRCLE, UP, DOWN, RIGHT, DOWN, 0};
u16 normal_long_27[] = {CROSS, LEFT, LEFT, 0};
u16 normal_long_28[] = {CIRCLE, LEFT, LEFT, UP, 0};
u16 normal_long_29[] = {CROSS, UP, RIGHT, DOWN, 0};
u16 normal_long_30[] = {CROSS, RIGHT, LEFT, DOWN, 0};
u16 normal_long_23[] = {CIRCLE, RIGHT, RIGHT, RIGHT, 0};
u16 normal_long_24[] = {CROSS, UP, UP, RIGHT, 0};
u16 normal_long_25[] = {CIRCLE, RIGHT, DOWN, UP, 0};
u16 normal_long_26[] = {CROSS, RIGHT, UP, LEFT, 0};
u16 normal_long_19[] = {CROSS, DOWN, UP, UP, 0};
u16 normal_long_20[] = {CROSS, DOWN, LEFT, RIGHT, 0};
u16 normal_long_21[] = {CIRCLE, DOWN, UP, LEFT, LEFT, 0};
u16 normal_long_22[] = {CROSS, LEFT, RIGHT, LEFT, DOWN, 0};
u16 normal_long_15[] = {CIRCLE, LEFT, DOWN, LEFT, 0};
u16 normal_long_16[] = {CROSS, RIGHT, UP, DOWN, UP, 0};
u16 normal_long_17[] = {CIRCLE, LEFT, UP, RIGHT, UP, 0};
u16 normal_long_18[] = {CIRCLE, UP, RIGHT, DOWN, UP, UP, 0};
u16 easy_short_0[] = {0};
u16 mix_short_1[] = {CROSS, UP, 0};
u16 mix_short_2[] = {SQUARE, RIGHT, RIGHT, 0};
u16 mix_short_3[] = {TRIANGLE, UP, DOWN, 0};
u16 mix_short_4[] = {CIRCLE, RIGHT, LEFT, RIGHT, 0};
u16 mix_short_5[] = {TRIANGLE, LEFT, RIGHT, 0};
u16 mix_short_6[] = {CROSS, DOWN, LEFT, LEFT, 0};
u16 mix_short_7[] = {CROSS, LEFT, DOWN, 0};
u16 mix_short_8[] = {CIRCLE, DOWN, UP, DOWN, 0};
u16 mix_short_9[] = {SQUARE, RIGHT, DOWN, DOWN, 0};
u16 mix_short_10[] = {CROSS, DOWN, DOWN, DOWN, 0};
u16 mix_short_11[] = {SQUARE, LEFT, LEFT, UP, 0};
u16 mix_short_12[] = {CIRCLE, LEFT, UP, DOWN, 0};
u16 mix_short_13[] = {CIRCLE, DOWN, RIGHT, UP, 0};
u16 mix_short_14[] = {SQUARE, RIGHT, LEFT, RIGHT, 0};
u16 mix_short_15[] = {TRIANGLE, RIGHT, UP, DOWN, 0};
u16 mix_short_16[] = {CIRCLE, LEFT, RIGHT, UP, 0};
u16 mix_short_17[] = {TRIANGLE, RIGHT, LEFT, DOWN, 0};
u16 mix_short_18[] = {SQUARE, DOWN, UP, DOWN, 0};
u16 mix_short_19[] = {CROSS, UP, DOWN, LEFT, 0};
u16 mix_short_20[] = {TRIANGLE, UP, UP, DOWN, DOWN, 0};
u16 mix_short_21[] = {CROSS, RIGHT, DOWN, LEFT, LEFT, 0};
u16 mix_short_22[] = {SQUARE, LEFT, UP, RIGHT, UP, 0};
u16 mix_short_23[] = {TRIANGLE, DOWN, DOWN, UP, UP, 0};
u16 mix_short_24[] = {CROSS, DOWN, UP, LEFT, RIGHT, 0};
u16 mix_short_25[] = {CROSS, LEFT, DOWN, DOWN, UP, 0};
u16 mix_short_26[] = {SQUARE, UP, LEFT, UP, LEFT, 0};
u16 mix_short_27[] = {CROSS, LEFT, RIGHT, LEFT, DOWN, 0};
u16 mix_short_28[] = {TRIANGLE, UP, RIGHT, RIGHT, RIGHT, UP, 0};
u16 mix_short_29[] = {CIRCLE, DOWN, LEFT, DOWN, LEFT, DOWN, 0};
u16 mix_short_30[] = {SQUARE, UP, LEFT, LEFT, LEFT, LEFT, 0};
u16 mix_short_31[] = {SQUARE, RIGHT, RIGHT, LEFT, DOWN, 0};
u16 mix_short_32[] = {SQUARE, LEFT, UP, LEFT, DOWN, LEFT, 0};
u16 mix_short_33[] = {CIRCLE, LEFT, UP, UP, DOWN, DOWN, 0};
u16 mix_short_34[] = {TRIANGLE, UP, RIGHT, LEFT, RIGHT, DOWN, 0};
u16 mix_short_35[] = {TRIANGLE, UP, LEFT, DOWN, LEFT, DOWN, 0};
u16 mix_short_36[] = {CIRCLE, RIGHT, RIGHT, LEFT, RIGHT, RIGHT, 0};
u16 mix_short_37[] = {TRIANGLE, DOWN, UP, RIGHT, UP, UP, 0};
u16 mix_short_38[] = {CIRCLE, RIGHT, DOWN, LEFT, DOWN, LEFT, 0};
u16 mix_short_39[] = {SQUARE, UP, SQUARE, RIGHT, UP, UP, 0};
u16 mix_short_40[] = {CIRCLE, DOWN, CIRCLE, UP, CIRCLE, DOWN, 0};
u16 mix_short_41[] = {TRIANGLE, UP, RIGHT, LEFT, UP, DOWN, 0};
u16 mix_short_42[] = {TRIANGLE, RIGHT, LEFT, RIGHT, UP, UP, UP, 0};
u16 mix_long_2[] = {CIRCLE, RIGHT, RIGHT, UP, UP, 0};
u16 mix_long_1[] = {TRIANGLE, LEFT, UP, LEFT, UP, 0};
u16 mix_long_0[] = {CROSS, UP, RIGHT, LEFT, DOWN, 0};
u16 mix_long_13[] = {TRIANGLE, RIGHT, LEFT, LEFT, 0};
u16 mix_long_14[] = {CIRCLE, DOWN, DOWN, UP, 0};
u16 mix_long_11[] = {CIRCLE, RIGHT, UP, UP, 0};
u16 mix_long_12[] = {TRIANGLE, LEFT, LEFT, RIGHT, 0};
u16 mix_long_9[] = {CROSS, UP, DOWN, DOWN, 0};
u16 mix_long_10[] = {SQUARE, UP, LEFT, DOWN, DOWN, 0};
u16 mix_long_7[] = {CIRCLE, RIGHT, RIGHT, DOWN, DOWN, 0};
u16 mix_long_8[] = {CIRCLE, RIGHT, LEFT, LEFT, UP, DOWN, 0};
u16 mix_long_5[] = {CROSS, LEFT, LEFT, RIGHT, RIGHT, 0};
u16 mix_long_6[] = {SQUARE, DOWN, UP, RIGHT, DOWN, DOWN, 0};
u16 mix_long_3[] = {TRIANGLE, DOWN, UP, RIGHT, RIGHT, 0};
u16 mix_long_4[] = {CROSS, UP, RIGHT, UP, LEFT, UP, 0};
u16 mix_long_27[] = {TRIANGLE, LEFT, UP, 0};
u16 mix_long_28[] = {CIRCLE, RIGHT, DOWN, UP, 0};
u16 mix_long_29[] = {CIRCLE, UP, DOWN, DOWN, 0};
u16 mix_long_30[] = {SQUARE, RIGHT, LEFT, LEFT, 0};
u16 mix_long_23[] = {SQUARE, LEFT, DOWN, DOWN, 0};
u16 mix_long_24[] = {CROSS, UP, RIGHT, DOWN, 0};
u16 mix_long_25[] = {CIRCLE, DOWN, UP, RIGHT, LEFT, 0};
u16 mix_long_26[] = {CROSS, DOWN, UP, LEFT, LEFT, 0};
u16 mix_long_19[] = {CROSS, UP, UP, DOWN, 0};
u16 mix_long_20[] = {CIRCLE, RIGHT, UP, DOWN, 0};
u16 mix_long_21[] = {TRIANGLE, LEFT, UP, DOWN, DOWN, 0};
u16 mix_long_22[] = {CIRCLE, DOWN, UP, LEFT, RIGHT, RIGHT, 0};
u16 mix_long_15[] = {CIRCLE, UP, RIGHT, UP, DOWN, 0};
u16 mix_long_16[] = {SQUARE, LEFT, LEFT, DOWN, DOWN, 0};
u16 mix_long_17[] = {CIRCLE, UP, UP, DOWN, UP, UP, 0};
u16 mix_long_18[] = {TRIANGLE, LEFT, RIGHT, DOWN, UP, LEFT, 0};

u16 *hiro_easy_short[43] = {  /* ovl+0x4CF8 */
    easy_short_0, easy_short_1, easy_short_2, easy_short_3, easy_short_4, easy_short_5, easy_short_6, easy_short_7,
    easy_short_8, easy_short_9, easy_short_10, easy_short_11, easy_short_12, easy_short_13, easy_short_14,
    easy_short_15, easy_short_16, easy_short_17, easy_short_18, easy_short_19, easy_short_20, easy_short_21,
    easy_short_22, easy_short_23, easy_short_24, easy_short_25, easy_short_26, easy_short_27, easy_short_28,
    easy_short_29, easy_short_30, easy_short_31, easy_short_32, easy_short_33, easy_short_34, easy_short_35,
    easy_short_36, easy_short_37, easy_short_38, easy_short_39, easy_short_40, easy_short_41, easy_short_42,
};

u16 *hiro_easy_long[31] = {  /* ovl+0x4DA4 */
    easy_long_0, easy_long_1, easy_long_2, easy_long_3, easy_long_4, easy_long_5, easy_long_6, easy_long_7, easy_long_8,
    easy_long_9, easy_long_10, easy_long_11, easy_long_12, easy_long_13, easy_long_14, easy_long_15, easy_long_16,
    easy_long_17, easy_long_18, easy_long_19, easy_long_20, easy_long_21, easy_long_22, easy_long_23, easy_long_24,
    easy_long_25, easy_long_26, easy_long_27, easy_long_28, easy_long_29, easy_long_30,
};

u16 *hiro_normal_short[43] = {  /* ovl+0x4E20 */
    easy_short_0, normal_short_1, normal_short_2, normal_short_3, normal_short_4, normal_short_5, normal_short_6,
    normal_short_7, normal_short_8, normal_short_9, normal_short_10, normal_short_11, normal_short_12, normal_short_13,
    normal_short_14, normal_short_15, normal_short_16, normal_short_17, normal_short_18, normal_short_19,
    normal_short_20, normal_short_21, normal_short_22, normal_short_23, normal_short_24, normal_short_25,
    normal_short_26, normal_short_27, normal_short_28, normal_short_29, normal_short_30, normal_short_31,
    normal_short_32, normal_short_33, normal_short_34, normal_short_35, normal_short_36, normal_short_37,
    normal_short_38, normal_short_39, normal_short_40, normal_short_41, normal_short_42,
};

u16 *hiro_normal_long[31] = {  /* ovl+0x4ECC */
    normal_long_0, normal_long_1, normal_long_2, normal_long_3, normal_long_4, normal_long_5, normal_long_6,
    normal_long_7, normal_long_8, normal_long_9, normal_long_10, normal_long_11, normal_long_12, normal_long_13,
    normal_long_14, normal_long_15, normal_long_16, normal_long_17, normal_long_18, normal_long_19, normal_long_20,
    normal_long_21, normal_long_22, normal_long_23, normal_long_24, normal_long_25, normal_long_26, normal_long_27,
    normal_long_28, normal_long_29, normal_long_30,
};

u16 *hiro_mix_short[43] = {  /* ovl+0x4F48 */
    easy_short_0, mix_short_1, mix_short_2, mix_short_3, mix_short_4, mix_short_5, mix_short_6, mix_short_7,
    mix_short_8, mix_short_9, mix_short_10, mix_short_11, mix_short_12, mix_short_13, mix_short_14, mix_short_15,
    mix_short_16, mix_short_17, mix_short_18, mix_short_19, mix_short_20, mix_short_21, mix_short_22, mix_short_23,
    mix_short_24, mix_short_25, mix_short_26, mix_short_27, mix_short_28, mix_short_29, mix_short_30, mix_short_31,
    mix_short_32, mix_short_33, mix_short_34, mix_short_35, mix_short_36, mix_short_37, mix_short_38, mix_short_39,
    mix_short_40, mix_short_41, mix_short_42,
};

u16 *hiro_mix_long[31] = {  /* ovl+0x4FF4 */
    mix_long_0, mix_long_1, mix_long_2, mix_long_3, mix_long_4, mix_long_5, mix_long_6, mix_long_7, mix_long_8,
    mix_long_9, mix_long_10, mix_long_11, mix_long_12, mix_long_13, mix_long_14, mix_long_15, mix_long_16, mix_long_17,
    mix_long_18, mix_long_19, mix_long_20, mix_long_21, mix_long_22, mix_long_23, mix_long_24, mix_long_25, mix_long_26,
    mix_long_27, mix_long_28, mix_long_29, mix_long_30,
};
