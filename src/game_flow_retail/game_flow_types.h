/* Retail USA Game Flow: record layouts (2026-11-26 analysis pass).
 * Taken from decomp/game_flow/readable/bag2_game_flow_types.h (field roles with their confidence and the routines that
 * establish them); here only the retail meaning is kept. Every field offset is checked against the retail loads and
 * stores of the routines that use it: a routine converted to these types must compile to the same code or pass the
 * differential harness (tools/game_flow_diff.py). */
#ifndef GAME_FLOW_TYPES_H
#define GAME_FLOW_TYPES_H

typedef struct Rgb4 {
    u8 r;                   /* +0 */
    u8 g;                   /* +1 */
    u8 b;                   /* +2 */
    u8 pad;                 /* +3 */
} Rgb4;

/* ---- HUD texture records (main-exe RAM) ----------------------------------- */

/* One TIM sprite record, 0x30 bytes (the executable's TimSprite layout; decomp/character_select/readable/
 * bag2_select_types.h). The HUD table g_HudSprites (0x80055FCC, ten records, terminator at 0x800561AC) and the
 * per-character label sheets (g_CharTexSlots) use it. Game Flow reads only u, v, w, h, clut and tpage:
 * record 0 = HUD sheet (u/v base and texture page of every HUD sprite: digits, panels, stock icons, buttons,
 * command frame), 1 = name-label / lamp CLUTs, 2 = pop-up letters and result banners, 3 = command / face-button
 * CLUTs, 4 = panel / digit CLUTs, 6 = attack-stock CLUTs, 7 = GAME OVER image, 8 = VS banners, 9 = d-pad CLUTs. */
typedef struct HudTimSprite {
    char *name;             /* +00 " " = entry, "" = end of table */
    s16 unk_04;             /* +04 Unknown */
    s16 vram_clut_x;        /* +06 CLUT position override, -1 = keep the TIM's */
    s16 vram_clut_y;        /* +08 */
    s16 vram_pixel_x;       /* +0A pixel position override, -1 = keep the TIM's */
    s16 vram_pixel_y;       /* +0C */
    u8  u;                  /* +0E texture U of the image in its page */
    u8  v;                  /* +0F texture V */
    u16 w;                  /* +10 width in pixels (read lhu) */
    u16 h;                  /* +12 height */
    u16 clut;               /* +14 GPU CLUT id of the first palette row (+0x40 per row) */
    u16 tpage;              /* +16 GPU texture page */
    void *clut_data;        /* +18 */
    void *pixel_data;       /* +1C */
    s16 clut_rect[4];       /* +20 */
    s16 pixel_rect[4];      /* +28 */
} HudTimSprite;

/* Name-label source rectangle, 6 bytes, NameLabel_Records (0x8009EB20) [costume 2][character 18]. */
typedef struct NameLabelRecord {
    u8  u;                  /* +0 added to the sprite's u */
    u8  v;                  /* +1 added to the sprite's v */
    u8  w;                  /* +2 */
    u8  h;                  /* +3 */
    u16 sprite;             /* +4 record index in the character's label sheet (g_CharTexSlots) */
} NameLabelRecord;

/* ---- Per-side match records (main-exe RAM) ------------------------------- */

/* Per-side command / judgement record, 0x8005FC18 + side*0x32 (g_MatchSide).
 * Field roles from Match_UpdateFrame (8009A058), Command_SelectNext (80099280),
 * Cpu_AdvanceCommandInput (80099DC0) and the HUD pop-ups. */
typedef struct MatchSide {
    s16 force_clip;         /* +00 >=0: clip forced with anim mode 5, then -1. Likely */
    u16 command_id;         /* +02 command offered this bar: 1..42 normal, 50..80 special; tables 0x8004EDCC / 0x8004F00C. Confirmed */
    u16 first_mask;         /* +04 FINAL button of the command = masks[0] (sequences are stored final-first);
                             * copied to SideAnim.first_mask for the CPU. Confirmed 2026-11-06 (Command_SelectNext,
                             * PadJudge_RecognizeCommand). Name kept: compiled by decomp/timing_display. */
    u16 prev_first_mask;    /* +06 final button of the previous command. Likely */
    u8  command_len;        /* +08 button masks in the command; CPU fails if steps < len-1. Likely */
    u8  special_used_a[3];  /* +09 used flags for special candidates 0x8004ED94[3] (specials 0x32..0x34). Likely */
    u8  special_used_b[6];  /* +0C used flags for candidates 0x8004ED9C[6]. Likely. Retail quirk: Match_UpdateFrame
                             * marks the 0x41.. specials here too ([(id - 0x41) >> 2]), never in special_used_c */
    u8  special_used_c[4];  /* +12 used flags for candidates 0x8004EDA4[4]. Likely */
    s16 streak;             /* +16 consecutive-move counter; >= 3 starts pop-up word streak-3; drives reactions 0x0F..0x13. Likely */
    s16 last_result;        /* +18 previous bar's judged command; picks the next command in the pair table 0x8009EC98. Confirmed */
    u8  last_perfect;       /* +1A previous bar's perfect flag (copy of +2B); selects the pair-table column (^1). Confirmed */
    u8  attack_stock;       /* +1B attacks left, starts at 2. Likely */
    s16 level;              /* +1C 0..4 from score thresholds 0x80052794 (Score_UpdateTier); Practice shows level+1. Confirmed.
                             * Stored as s16; Command_SelectNext and Practice_DrawHud read it unsigned (lhu) */
    s16 attack_timer;       /* +1E frames, two bars at launch, decays by g_FrameStep. Likely */
    s16 sitout_bars;        /* +20 bars this side does not dance; nonzero -> command 0. Likely */
    s16 recover_bars;       /* +22 bars the dancer is busy after a hit (3) or a two-bar move (2); while 0 the hit
                             * flag +2E clears, while < 2 last_attacker resets. Likely */
    s16 attack_bar_timer;   /* +24 set to one bar each judged bar while attack_state != 0; decays by g_FrameStep
                             * (clamped only below 0). No reader in Game Flow or the main executable (2026-11-06
                             * xrefs); probably read by stage/character overlays. Unknown */
    u16 attack_power;       /* +26 1 at launch, +1 per counter; odd = travelling to the opponent. Likely.
                             * u16: Match_UpdateFrame tests it with lhu; the point formula reads it signed */
    u8  big_move;           /* +28 1 = big move this bar, skip attack classification. Likely */
    u8  miss;               /* +29 bar missed; shows "MISS" pop-up and grey CLUT row. Likely */
    u8  result_kind;        /* +2A 0 none, 1 move, 2 attack/dodge command. Likely */
    u8  perfect;            /* +2B |timing| <= perfect window. Confirmed */
    u8  attack_state;       /* +2C 0 none, 1 launched, 2 countered. Likely */
    u8  hit_flag_a;         /* +2D landed hit this bar; cleared at every judged bar. No main-exe reader; read by
                             * character overlays (decomp/hamm/hamm_burger.c). Likely */
    u8  hit_flag_b;         /* +2E hit; next solo turn goes to the other side; suppresses a miss pop-up. Likely */
    s8  last_attacker;      /* +2F character that hit this side, -1 none (stored 0xFF, compared signed). Likely */
    u8  cpu_level;          /* +30 cleared at match reset; no retail reader (CE reuses it for a per-side CPU level) */
    s8  cpu_variant;        /* +31 CPU timing variant for this command, 0 = not chosen. Likely */
} MatchSide;

/* Per-side dancer animation / input record, 0x8005E2E8 + side*0x24 (g_SideAnim). */
typedef struct SideAnim {
    s32 window_open;        /* +00 XA clock from which presses count, = clock + g_InputWindowDelay at
                             * PadJudge_OpenWindow (80011700). Confirmed 2026-11-06 */
    s32 last_read_clock;    /* +04 XA clock of the last PadJudge_ReadBar, 0 at window open. Confirmed 2026-11-06 */
    s16 input_time;         /* +08 bar-relative frame of the last input, <0 none (0 for CPU). Likely */
    s16 input_gauge_x;      /* +0A gauge X cached by TimingGauge_Draw; -1 when the bar is hidden. Likely */
    s16 timing_offset;      /* +0C input timing error in frames. Likely */
    u8  gauge_flash_req;    /* +0E just_flash: 1 when the judged final press was within g_JudgeWindowPerfect
                             * (PadJudge_FinishBar); reloads the gauge flash timer; cleared by CPU input. Confirmed */
    s8  gauge_flash_timer;  /* +0F >0 draws the window bar red; decays by g_FrameStep. Likely */
    s8  steps_entered;      /* +10 command steps entered; -1 = the CPU will slip. Likely */
    s8  steps_latched;      /* +11 steps_entered latched before judging. Likely */
    u16 first_mask;         /* +12 pressed_final: final-mask buttons of the judged press (human, PadJudge_FinishBar)
                             * or the command's final button (CPU); icon of the JUST button pop-up. Confirmed */
    s16 entered_cmd;        /* +14 command the side entered, 0 none. Likely */
    s16 judged_cmd;         /* +16 judged result or miss clip 0x7C..0x81. Likely */
    s16 next_clip;          /* +18 clip to start this frame, -1 none (0x6A at scene load). Confirmed */
    s16 cur_clip;           /* +1A clip started this frame, -1 otherwise; recorded by Practice. Confirmed */
    u32 clip_param;         /* +1C 5th argument of exe 80027B10: length in frames or 0xF8000000. Likely */
    s16 pending_event;      /* +20 actor event sent with the next clip (exe 80030600). Confirmed */
    u8  pad_0x22[2];        /* +22 */
} SideAnim;

/* The save block, 0x8004F650 (g_Save). Only the parts Game Flow touches are
 * named; the card screens copy all 0x80 bytes. */
typedef struct SaveBlock {
    u8  header[0x17];       /* +00 "BUST A GROOVE 2" ... */
    u8  unlock[8];          /* +17 character unlocks -> objects 6, 11..17 (g_SaveUnlockFlags); the secret
                             * character id 13..17 is unlock[id - 10] (written as save +0x0D + id). Confirmed */
    u8  cleared[18];        /* +1F per-character campaign clears (g_SaveDanceViewFlags); all 18 enable stage skip,
                             * six / eleven of the first twelve unlock[1] / unlock[0]. Confirmed */
    u8  route_cleared[4];   /* +31 routes A-D cleared (g_SaveRouteCleared). Confirmed */
    u8  unk_35[0x47];       /* +35 */
    u32 score_threshold;    /* +7C lowest ranking score (g_SaveScoreThreshold). Likely */
} SaveBlock;

/* Pad record per side, 0x8005FD60 + side*8 (g_Pad). Bits follow the PsyQ pad layout (Start 0x800). */
typedef struct PadState {
    u16 held;               /* +0 buttons held */
    u16 pressed;            /* +2 buttons newly pressed this frame */
    u16 unk_04;             /* +4 not read in Game Flow. Unknown */
    u16 unk_06;             /* +6 */
} PadState;

/* Sound voice slot, 0x8006EEE8 + slot*8 (g_SoundSlots). Only +0 is read in Game Flow: MatchEnd_DecideWinner
 * waits on slot 14 after Sfx_PlayInSlot(14, ...); MatchEnd_WaitIdleAndBranch on slots 14, 17 and 18. */
typedef struct SoundSlot {
    u16 id;                 /* +0 sound id playing in the slot, 0xFFFF = free. Likely */
    u8  unk_02[6];          /* +2 not read here. Unknown */
} SoundSlot;

typedef struct SpecialClipEntry {
    u8 cmd;                 /* +0 command id */
    u8 bars;                /* +1 bars the move lasts */
    u8 clip;                /* +2 clip id */
    u8 pad;                 /* +3 */
} SpecialClipEntry;

/* Values of g_FlowStep (0x8005E7BC) while a match is running. Other states use
 * the same word with different meanings. */
typedef enum MatchStep {
    MATCH_STEP_START_MUSIC     = 0,
    MATCH_STEP_WAIT_FIRST_BEAT = 1,
    MATCH_STEP_INTRO_BEATS     = 2,
    MATCH_STEP_DANCE           = 3,
    MATCH_STEP_SONG_END        = 4,
    MATCH_STEP_WAIT_IDLE       = 5,
    MATCH_STEP_FEVER_LOAD      = 6,
    MATCH_STEP_FEVER_PLAY      = 7,
    MATCH_STEP_CONTINUE        = 8,
    MATCH_STEP_EXIT            = 9
} MatchStep;

/* Route branch table entry, 0x8009EC80. */
typedef struct RouteBranch {
    u8 node;                /* +0 route node that branches (2, 4, 9) */
    u8 next_a;              /* +1 next node when branch flag A == 0 and flag B != 0 */
    u8 next_b;              /* +2 next node otherwise */
    u8 record_index;        /* +3 index into g_RouteBranchTaken (0x8005FB4E) */
    u8 record_a;            /* +4 value recorded with next_a */
    u8 record_b;            /* +5 value recorded with next_b */
    u8 pad_6[2];            /* +6 */
} RouteBranch;

/* Practice recording, placed in the inactive side's area (*(0x80060E40 + other*4)). */
typedef struct PracticeRecordEntry {
    u16 time;               /* +0 XA clock (0x8008A354) when the clip was requested */
    s16 clip_id;            /* +2 SideAnim.cur_clip */
    u32 clip_param;         /* +4 SideAnim.clip_param */
} PracticeRecordEntry;

typedef struct PracticeRecord {
    PracticeRecordEntry entry[256]; /* +000 no bounds check on count */
    s32 count;              /* +800 entries recorded */
    s32 play_index;         /* +804 next entry to replay */
} PracticeRecord;

/* ---- HUD state in the overlay BSS (after the loaded image) -------------- */

/* Score panel colours and effect, 0x8009EE10 + side*0x14. */
typedef struct ScorePanelFx {
    Rgb4 out_left;          /* +00 colour handed to the panel drawer (left edge) */
    Rgb4 out_right;         /* +04 colour handed to the panel drawer (right edge) */
    Rgb4 cur_left;          /* +08 smoothed colour, 1 step per call toward the target */
    Rgb4 cur_right;         /* +0C */
    s16  timer;             /* +10 frames since the effect started; ends > 0x60 */
    s16  effect;            /* +12 0 none, 1 flash (score gained), 2 shake (hit) */
} ScorePanelFx;

/* Attack-stock icon animation, 0x8009EE40 + side*7 (byte-packed). */
typedef struct AttackStockAnim {
    u8 u;                   /* +0 U offset of the icon in the HUD sheet */
    u8 palette;             /* +1 CLUT row added to the HUD clut (*0x40) */
    u8 shown;               /* +2 stock count shown (starts at 2) */
    u8 frame;               /* +3 idle animation frame */
    u8 lose_step;           /* +4 step of the "stock lost" animation */
    u8 idle_timer;          /* +5 frame advances when > 11 */
    u8 lose_timer;          /* +6 lose_step advances when > 11 */
} AttackStockAnim;

/* Rolling score display, 0x8009EE50 + side*0x10. */
typedef struct ScoreCounter {
    s32 shown;              /* +0 value displayed */
    s32 last_target;        /* +4 target seen on the previous call */
    s32 step;               /* +8 per-frame increment ((target-shown)/100*10) */
    s16 unk_0C;             /* +C cleared by Hud_ResetMatchState (sh, so a halfword); no reader in Game Flow. Unknown */
    s16 pad_0E;             /* +E never accessed */
} ScoreCounter;

/* Pressed-button pop-up, 0x8009EE70 + side*6. */
typedef struct ButtonPopup {
    s16 timer;              /* +0 0..12 */
    u16 clut;               /* +2 CLUT of the button icon */
    u8  icon;               /* +4 0 O, 1 X, 2 triangle, 3 square, 4 right, 5 left, 6 up, 7 down */
    u8  active;             /* +5 1 while animating */
} ButtonPopup;

/* Centre lamp meter, 0x8009EE80 (g_LampMeter). */
typedef struct MeterLamp {
    s16 field_0x00;         /* +00 zeroed when a fly-off starts (LampMeter_Update fly-off state 1, where the timer
                             * +02 is left as it is); no Game Flow routine reads it. Unknown */
    s16 timer;              /* +02 frames in the current state */
    s16 duration;           /* +04 state length; finale state 1 waits duration*8 */
    s16 scale;              /* +06 4.12 scale for lit lamps */
    s16 angle;              /* +08 rotation 0..0xFFF while flying */
    u8  state;              /* +0A animation state */
    u8  dir;                /* +0B 1 or 0xFF, read UNSIGNED (0xFF is -1 only modulo 4096) */
} MeterLamp;

typedef struct MeterColumn {
    MeterLamp flyoff[3];    /* +00 lamps flying away after an overflow */
    MeterLamp lit[3];       /* +24 lit lamps, row 0 = bottom (y 0xDB), row k at y 0xDB-7k */
    u8  count;              /* +48 lamp count 1..3 (cycles 1->2->3->1 per event) */
    u8  shown;              /* +49 lit lamps drawn (lit[0..shown-1]): +1 per event, emptied by a fly-off and
                             * refilled from pending */
    u8  pending;            /* +4A lamps to relight after an overflow fly-off */
    u8  flyoff_active;      /* +4B nonzero while flyoff[] animates */
} MeterColumn;

typedef struct LampMeter {
    MeterColumn col[3];     /* +00 columns at x 0xEF, 0xFF, 0x10F */
    u8  event[2];           /* +E4 per side: 6..8 = add a lamp to column event-6 */
    u8  match_by[2];        /* +E6 per side: 1 if that side's event completed the match */
    u8  matched;            /* +E8 1 = all three counts equal (or g_GameType 3) */
    u8  finale;             /* +E9 index into LampMeter_Handlers (0 update, 1 finale) */
    u8  finale_state;       /* +EA LampMeter_UpdateMatchFinale state 0..4 */
    u8  pulse_count;        /* +EB finale pulse counter */
    u8  pulse_limit;        /* +EC pulses before checking g_LampMatchPlayers */
    u8  pad_ED;             /* +ED */
} LampMeter;

/* Pop-up word glyph definition in the overlay data (0x8009E944..). */
typedef struct PopupGlyphDef {
    u8  u;                  /* +0 added to g_HudSprites[2].u */
    u8  v;                  /* +1 added to g_HudSprites[2].v */
    u8  w;                  /* +2 */
    u8  h;                  /* +3 */
    s16 clut_row;           /* +4 CLUT = g_HudSprites[2].clut + clut_row*0x40 */
} PopupGlyphDef;

/* PsyQ SVECTOR layout (8 bytes, halfword aligned). */
typedef struct SVector {
    s16 vx, vy, vz;         /* +0 */
    s16 pad;                /* +6 */
} SVector;

/* One letter of a pop-up word. rot and spin are two SVECTORs (2026-11-26): HudPopup_DrawSpinningGlyph passes
 * &rot to RotMatrix (8004633C), and HudPopup_ResetSide copies the 8 bytes of rot to spin as one unaligned word
 * pair (lwl/lwr, swl/swr at 800911A8..800911C4), the code of an SVECTOR struct assignment. */
typedef struct PopupGlyph {
    SVector rot;            /* +00 rotation angles (pad neither written nor read by Game Flow) */
    SVector spin;           /* +08 angle step per frame, rand()%64+64 (pad: ResetSide's copy of rot.pad, never read) */
    s16 scale;              /* +10 4.12 draw scale (jittered 0xE00..0x11C0) */
    s16 x;                  /* +12 drawn centre x (jittered) */
    s16 y;                  /* +14 drawn centre y */
    s16 home_x;             /* +16 laid-out centre x */
    s16 home_y;             /* +18 laid-out centre y */
    s16 timer;              /* +1A frames in the current letter state */
    s16 duration;           /* +1C frames until the next letter state */
    u8  state;              /* +1E 0 delay, 1 swing, 2 fly-out, 3 finished */
    u8  pad_1F;             /* +1F */
} PopupGlyph;

/* One pop-up word (judgement word or "MISS"). Two per side. */
typedef struct HudPopup {
    PopupGlyph glyph[8];    /* +000 up to 8 letters (counts at 0x8009E93C) */
    s16 timer;              /* +100 word display timer (counts up by the frame step in HudPopup_DrawGlyphs); InitGlyphs
                             * hands it to no-delay letters as their state-1 length (it is 0 by then) */
    s16 duration;           /* +102 word display length (one bar, LayoutGlyphs); InitGlyphs sets 16, the length
                             * HudPopup_UpdateGlyphs hands to each letter on a state change */
    u8  state;              /* +104 0 free, 1 layout, 2 show, 3 init letters, 4 animate letters */
    s8  type;               /* +105 word 0..5 = streak-3; <0 = "MISS" text only */
    u8  miss;               /* +106 MatchSide.miss at spawn: grey CLUT row 5 for every letter */
    u8  pad_107;            /* +107 */
    s16 text_timer;         /* +108 "MISS" text */
    s16 text_duration;      /* +10A 3/4 bar */
    s16 text_x;             /* +10C */
    s16 text_y;             /* +10E */
    s16 jitter_tick;        /* +110 jitter every 3 frames (wraps above 2) */
} HudPopup;

typedef struct HudPopupSide {
    HudPopup popup[2];      /* +000 */
    u8  last_streak;        /* +224 streak seen on the previous call */
    u8  last_miss;          /* +225 miss flag seen on the previous call */
} HudPopupSide;

/* ---- GPU packets (PsyQ libgpu) ------------------------------------------- */

/* The packet layouts of PsyQ's LIBGPU.H (the executable links PsyQ 4.7 libgpu; docs/PSYQ_SIGNATURES.md, "Struct
 * and header check"), field for field and with the SDK's names; only the packets Game Flow builds are declared.
 * tag: bits 0-23 the next packet's address in the ordering-table chain, bits 24-31 the packet length in words
 * (written by the Set* routines, like the code byte). Game Flow takes packets from g_PrimNext (80052E10) and
 * advances it by the packet size. */
typedef struct DR_TPAGE {           /* 8 bytes: SetDrawTPage (draw mode: dither, draw on display, tpage) */
    u32 tag;
    u32 code[1];
} DR_TPAGE;

typedef struct SPRT {               /* 20 bytes: free-size sprite */
    u32 tag;
    u8  r0, g0, b0, code;
    s16 x0, y0;
    u8  u0, v0;
    u16 clut;
    s16 w, h;
} SPRT;

typedef struct TILE {               /* 16 bytes: free-size flat rectangle */
    u32 tag;
    u8  r0, g0, b0, code;
    s16 x0, y0;
    s16 w, h;
} TILE;

typedef struct POLY_FT4 {           /* 40 bytes: flat-shaded textured quad */
    u32 tag;
    u8  r0, g0, b0, code;
    s16 x0, y0;
    u8  u0, v0;
    u16 clut;
    s16 x1, y1;
    u8  u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8  u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8  u3, v3;
    u16 pad2;
} POLY_FT4;

typedef struct POLY_GT4 {           /* 52 bytes: Gouraud-shaded textured quad */
    u32 tag;
    u8  r0, g0, b0, code;
    s16 x0, y0;
    u8  u0, v0;
    u16 clut;
    u8  r1, g1, b1, p1;
    s16 x1, y1;
    u8  u1, v1;
    u16 tpage;
    u8  r2, g2, b2, p2;
    s16 x2, y2;
    u8  u2, v2;
    u16 pad2;
    u8  r3, g3, b3, p3;
    s16 x3, y3;
    u8  u3, v3;
    u16 pad3;
} POLY_GT4;

/* PsyQ addPrim (LIBGPU.H) as retail inlines it, spelt out on the tag word: the packet takes the ordering-table
 * entry's 24-bit link (keeping its length byte), then the entry points at the packet (keeping its top byte).
 * ot_entry is a u32 * to the entry; both arguments are evaluated more than once. */
#define GF_ADD_PRIM(ot_entry, prim)                                                         \
    do {                                                                                    \
        (prim)->tag = ((prim)->tag & 0xFF000000) | (*(ot_entry) & 0xFFFFFF);                \
        *(ot_entry) = (*(ot_entry) & 0xFF000000) | ((u32)(prim) & 0xFFFFFF);                \
    } while (0)

/* ---- Dancer actors (main-exe objects) ------------------------------------ */

/* The dancer actor, one per side and per companion: g_Actors (80060E30) = {P1, P1 companion, P2, P2 companion}.
 * About 0x172x bytes plus nodes; only the fields Game Flow touches are declared. Roles from
 * decomp/main_executable/readable/template_branches.c (Actor_LoadModelPackage 80030A4C, companion load),
 * battle_support.c (Actor_StartEffect 80019AE0, Actor_SendEvent 80030600) and animation_status.c
 * (Anim_PeekEndFlags 8002A938). Bytes +1..+3 and +7 are read or written by Game Flow but their roles are not
 * established (kept as unk_). */
typedef struct Actor {
    u8  active;             /* +0000 0 = inactive (template_branches.c) */
    u8  unk_0001[2];        /* +0001 */
    u8  unk_0003;           /* +0003 cleared by the Fever routine on stage object 11 (character 11). Unknown */
    u8  character;          /* +0004 character id (0 Heat .. 17 Hustle Kong); Anim_PeekEndFlags skips 0xFF */
    u8  side;               /* +0005 side (bit 1: a companion actor) */
    u8  costume;            /* +0006 */
    u8  unk_0007;           /* +0007 flag: 0 lets the hit / big-move routines start the pad vibration. Unknown */
    u8  unk_0008[0x818];    /* +0008 clip data, node list, track maps, position... (not touched here) */
    u8  *clip_tables[4];    /* +0820 clip tables built by Actor_LoadModelPackage: [2] per-clip frame counts (u16),
                             * [3] per-clip descriptor pointers (Anim_PeekEndFlags); [1] is the record whose word
                             * +8 is the Fever parameter (FeverTime_Begin); roles of [0] / [1] otherwise unknown */
    u8  unk_0830[0x1722 - 0x830];
    u8  effect_variant;     /* +1722 Actor_StartEffect: 0 / 7 for effects 2 / 3 */
    u8  unk_1723;           /* +1723 */
    u16 effect_id;          /* +1724 Actor_StartEffect's id */
    s16 effect_duration;    /* +1726 frames the effect lasts (counter ring 21: one bar, set by Match_UpdateFrame) */
} Actor;

/* compile-time layout checks (sizes and the offsets the retail code addresses) */
#define GF_ASSERT(name, cond) typedef char gf_assert_##name[(cond) ? 1 : -1]
GF_ASSERT(dr_tpage, sizeof(DR_TPAGE) == 8);
GF_ASSERT(sprt, sizeof(SPRT) == 0x14);
GF_ASSERT(sprt_clut, __builtin_offsetof(SPRT, clut) == 0xE);
GF_ASSERT(sprt_w, __builtin_offsetof(SPRT, w) == 0x10);
GF_ASSERT(tile, sizeof(TILE) == 0x10);
GF_ASSERT(tile_w, __builtin_offsetof(TILE, w) == 0xC);
GF_ASSERT(poly_ft4, sizeof(POLY_FT4) == 0x28);
GF_ASSERT(poly_ft4_clut, __builtin_offsetof(POLY_FT4, clut) == 0xE);
GF_ASSERT(poly_ft4_tpage, __builtin_offsetof(POLY_FT4, tpage) == 0x16);
GF_ASSERT(poly_ft4_x3, __builtin_offsetof(POLY_FT4, x3) == 0x20);
GF_ASSERT(poly_ft4_u3, __builtin_offsetof(POLY_FT4, u3) == 0x24);
GF_ASSERT(poly_gt4, sizeof(POLY_GT4) == 0x34);
GF_ASSERT(poly_gt4_r1, __builtin_offsetof(POLY_GT4, r1) == 0x10);
GF_ASSERT(poly_gt4_tpage, __builtin_offsetof(POLY_GT4, tpage) == 0x1A);
GF_ASSERT(poly_gt4_r3, __builtin_offsetof(POLY_GT4, r3) == 0x28);
GF_ASSERT(poly_gt4_u3, __builtin_offsetof(POLY_GT4, u3) == 0x30);
GF_ASSERT(actor_character, __builtin_offsetof(Actor, character) == 4);
GF_ASSERT(actor_clip_tables, __builtin_offsetof(Actor, clip_tables) == 0x820);
GF_ASSERT(actor_effect_duration, __builtin_offsetof(Actor, effect_duration) == 0x1726);
GF_ASSERT(match_side, sizeof(MatchSide) == 0x32);
GF_ASSERT(side_anim, sizeof(SideAnim) == 0x24);
GF_ASSERT(score_panel_fx, sizeof(ScorePanelFx) == 0x14);
GF_ASSERT(attack_stock_anim, sizeof(AttackStockAnim) == 7);
GF_ASSERT(score_counter, sizeof(ScoreCounter) == 0x10);
GF_ASSERT(button_popup, sizeof(ButtonPopup) == 6);
GF_ASSERT(hud_tim_sprite, sizeof(HudTimSprite) == 0x30);
GF_ASSERT(hud_tim_sprite_uv, __builtin_offsetof(HudTimSprite, u) == 0xE);
GF_ASSERT(hud_tim_sprite_tpage, __builtin_offsetof(HudTimSprite, tpage) == 0x16);
GF_ASSERT(name_label_record, sizeof(NameLabelRecord) == 6);
GF_ASSERT(meter_lamp, sizeof(MeterLamp) == 0xC);
GF_ASSERT(meter_column, sizeof(MeterColumn) == 0x4C);
GF_ASSERT(lamp_meter, sizeof(LampMeter) == 0xEE);
GF_ASSERT(popup_glyph, sizeof(PopupGlyph) == 0x20);
GF_ASSERT(hud_popup, sizeof(HudPopup) == 0x112);
GF_ASSERT(hud_popup_side, sizeof(HudPopupSide) == 0x226);
GF_ASSERT(practice_record, sizeof(PracticeRecord) == 0x808);
GF_ASSERT(sound_slot, sizeof(SoundSlot) == 8);
GF_ASSERT(pad_state, sizeof(PadState) == 8);
GF_ASSERT(save_block, sizeof(SaveBlock) == 0x80);
GF_ASSERT(special_clip_entry, sizeof(SpecialClipEntry) == 4);
GF_ASSERT(route_branch, sizeof(RouteBranch) == 8);

#endif
