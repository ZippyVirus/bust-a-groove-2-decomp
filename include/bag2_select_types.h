#ifndef BAG2_SELECT_TYPES_H
#define BAG2_SELECT_TYPES_H

typedef unsigned char  u8;
typedef signed char    s8;
typedef unsigned short u16;
typedef short          s16;
typedef unsigned int   u32;
typedef int            s32;

typedef struct SelectMotion {
    s16 x;
    s16 y;
    s16 vx;
    s16 vy;
    s16 home_x;
    s16 home_y;
} SelectMotion;

typedef struct SelectIcon {
    SelectMotion pos;
    u8  u;
    u8  v;
    u8  w;
    u8  h;
    u16 tpage;
    u16 clut;
    s8  link_up;
    s8  link_down;
    s8  link_left;
    s8  link_right;
    u8  shade;
    u8  cursor_bits;
    s8  object_id;
    u8  unk_1B;
} SelectIcon;

typedef struct SelectIconGroup {
    SelectMotion origin;
    SelectIcon   icon[18];
} SelectIconGroup;

typedef struct SelectCursor {
    SelectIconGroup *group;
    SelectMotion    *panel;
    u8  repeat_timer[8];
    u8  repeat_step[8];
    s8  anim_timer;
    s8  side;
    s8  index;
    s8  prev_index;
    u8  costume;
    s8  stage_id;
    s8  state;
    s8  command_mode;
} SelectCursor;

typedef struct SelectScreenState {
    s32 state;
    s32 timer;
    s32 fade_timer;
    u32 stage_mask;
    u32 unlocked_mask;
    u32 selectable_mask;
    s32 decide_time[2];
    s16 exit_state;
    s16 exit_mode;
    u8  sound_handle;
    u8  exiting;
    u8  stage_owner;
    u8  pad_27;
} SelectScreenState;

typedef struct TimSprite {
    char *name;
    s16  unk_04;
    s16  vram_clut_x;
    s16  vram_clut_y;
    s16  vram_pixel_x;
    s16  vram_pixel_y;
    u8   u;
    u8   v;
    s16  w;
    s16  h;
    u16  clut;
    u16  tpage;
    void *clut_data;
    void *pixel_data;
    s16  clut_rect[4];
    s16  pixel_rect[4];
} TimSprite;

typedef struct SelectIconUV {
    u8 u;
    u8 v;
    u8 w;
    u8 h;
} SelectIconUV;

typedef struct SelectNameLabel {
    u8 u;
    u8 v;
    u8 w;
    u8 h;
    s8 sheet;
    u8 pad[3];
} SelectNameLabel;

typedef struct SelectProfile {
    s8  sex;
    s8  age;
    s16 height;
    s16 weight_x10;
    s16 bust;
    s16 waist;
    s16 hip;
} SelectProfile;

typedef struct SelectColor {
    u8 r;
    u8 g;
    u8 b;
    u8 pad;
} SelectColor;

typedef struct SelectPoint {
    s16 x;
    s16 y;
} SelectPoint;

typedef struct SelectPad {
    u16 held;
    u16 pressed;
    u16 pad[2];
} SelectPad;

typedef enum SelectScreenStateId {
    SELECT_STATE_SETUP_CURSORS      = 0,
    SELECT_STATE_CHOOSING           = 1,
    SELECT_STATE_TO_STAGE_SELECT    = 2,
    SELECT_STATE_STAGE_SELECT       = 3,
    SELECT_STATE_BACK_TO_CHARACTERS = 4,
    SELECT_STATE_EXIT_FADE          = 5,
    SELECT_STATE_CHALLENGER_SLIDE   = 6
} SelectScreenStateId;

typedef enum SelectCursorState {
    CURSOR_INACTIVE     = 0,
    CURSOR_CHOOSING     = 1,
    CURSOR_COMMAND_MODE = 2,
    CURSOR_DECIDED      = 3
} SelectCursorState;

typedef enum SelectPadBit {
    PAD_TRIANGLE = 0x0010,
    PAD_CIRCLE   = 0x0020,
    PAD_CROSS    = 0x0040,
    PAD_SELECT   = 0x0100,
    PAD_START    = 0x0800,
    PAD_UP       = 0x1000,
    PAD_RIGHT    = 0x2000,
    PAD_DOWN     = 0x4000,
    PAD_LEFT     = 0x8000
} SelectPadBit;

#endif
