/* Retail USA Title and Options (BUST2.BIN row 2, 8008F6C0): declarations of the ranking screen and name entry.
 * Retail reconstruction (2026-12-23). Widths and signedness follow the retail loads and stores of each global. */
#ifndef TITLE_RETAIL_H
#define TITLE_RETAIL_H

#include "common.h"

/* ---- save data ---- */
typedef struct RankEntry {      /* 12 bytes */
    u8  name[6];                /* +0 letters 'A'..'Z' and the five of NameEntry_Symbols, filled with spaces; 3 used */
    u8  character;              /* +6 character id 0..17: index into g_RankingFaces */
    u8  mode;                   /* +7 command mode 0..2 (the frame colour) */
    u32 score;                  /* +8 */
} RankEntry;

typedef struct SaveBlock {      /* 0x84 bytes; the ranking screens copy it whole */
    u8  settings[0x38];
    RankEntry ranking[6];       /* +38 best first */
    s32 loaded;                 /* +80 */
} SaveBlock;

extern SaveBlock g_Save;        /* 8004F650 */
extern SaveBlock g_OptionsSave; /* 801919F8: working copy of the title overlay */

/* ---- resident globals ---- */
typedef struct PadState { u16 held, pressed, unk_04, unk_06; } PadState;
extern PadState g_Pad[2];       /* 8005FD60 */
extern s32 g_GameState;         /* 8005E7B4; g_GlobalState elsewhere: that name gives NameEntry_Update other registers */
extern s32 g_FlowPhase;         /* 8005E7B8 */
extern s32 g_FlowStep;          /* 8005E7BC */
extern s32 g_FlowSubStep;       /* 8005E7C0 */
extern s32 g_UnknownE6B4;       /* 8005E6B4 */
extern s32 g_UnknownE6CC;       /* 8005E6CC */
extern s32 g_NextScreen;        /* 80060A40 */
extern s32 g_FrameStep;         /* 8006EE8C frames since the last update */
extern u32 *g_OrderingTableTop; /* 8006EE74 */
extern u32 *g_OrderingTable;    /* 8006EE88 */
extern u8 *g_PrimNext;          /* 80052E10 */
extern s16 g_SinTable[];        /* 8004F800, 4096 = one turn and 1.0 */
extern s32 g_PlayerCharacter[2];/* 8005FB90 */
extern u8  g_PlayerCommandMode[2];  /* 8005FBBC */
extern u32 g_TotalScore;        /* 8005FBA4 */
extern s8  g_ActiveSide;        /* 8005FBB8 the side that played */

/* ---- resident routines: the address, and the name in the main program's C where that is another one ---- */
s32  Archive_LoadEntry(s32 entry, void *to);                     /* 8001F6C0 */
s32  Archive_Valid(void *archive);                               /* 8001F86C IsDfsMagic */
s32  Archive_GetChild(void *archive, s32 index, void **child);   /* 8001F8CC */
s32  Sound_OpenBank(void *bank, s32 mode);                       /* 8002CDF4 Sound_OpenBankGroup */
void Sound_CloseBank(s32 bank);                                  /* 8002CE88 Sound_CloseBanksFrom */
void Tim_UploadTable(void *table, void *archive, s32 child);     /* 800302CC TimTable_DecompressUpload */
void Frame_Begin(void);                                          /* 8002CFCC Sound_UpdateVoiceSlots */
void Frame_End(void);                                            /* 8002C7F0 Frame_Begin */
void Sound_Reset(void);                                          /* 8002C9CC Frame_EndCleanup */
void Sfx_StopAll(void);                                          /* 8002CF88 */
void Sound_SetReverbDepth(s32 l, s32 r);                         /* 8002D574 Sound_SetMixLevel */
void Sound_SetMix(s32 mode, s32 l, s32 r);                       /* 8002D494 Sound_SetReverb */
void Display_Reset(void);                                        /* 8002CA20 Frame_ResetGraphics */
void Display_SetSize(s32 w, s32 h);                              /* 8001ED78 */
s32  Sfx_Play(s32 id, s32 l, s32 r, s32 pitch);                  /* 8002D230 */
s32  strlen(const u8 *text);                                     /* 8004B59C */

/* ---- GPU packets (PsyQ LIBGPU.H) ---- */
typedef struct DR_TPAGE { u32 tag; u32 code[1]; } DR_TPAGE;
typedef struct SPRT {
    u32 tag;
    u8  r0, g0, b0, code;
    s16 x0, y0;
    u8  u0, v0;
    u16 clut;
    s16 w, h;
} SPRT;
typedef struct { unsigned addr : 24; unsigned len : 8; } PrimTag;
#define ADD_PRIM(ot, prim)                                             \
    (((PrimTag *)(prim))->addr = (u32)((PrimTag *)(ot))->addr,         \
     ((PrimTag *)(ot))->addr = (u32)(prim))
void SetSprt(SPRT *p);                                           /* 8004AECC */
void SetSemiTrans(void *p, s32 on);                              /* 8004AD9C */
void SetDrawTPage(DR_TPAGE *p, s32 dfe, s32 dtd, s32 tpage);     /* 8004AF6C */

/* ---- textures ---- */
typedef struct TimSprite {      /* 48 bytes; Tim_UploadTable fills it from the TIM */
    char *name;                 /* " " = entry, "" = end of table */
    s16 unk_04;
    s16 vram_clut_x, vram_clut_y, vram_pixel_x, vram_pixel_y;   /* -1 = keep the TIM's place */
    u8  u, v;                   /* +0E */
    u16 w, h;
    u16 clut;                   /* +14 first palette row; +0x40 for each row below */
    u16 tpage;                  /* +16 */
    void *clut_data, *pixel_data;
    s16 clut_rect[4], pixel_rect[4];
} TimSprite;

/* g_RankingSprites: 0/1 = left and right half of the background, 2 = the faces, 3 = the other sheet (heading, places,
 * letters, digits, and the faces of characters 0 and 2), 4/5 = extra palettes and faces of command modes 1 and 2. */
extern TimSprite g_RankingSprites[];                            /* 8009BD34 */

typedef struct RankFace {       /* 6 bytes */
    u8  u, v;                   /* place in the sprite's image */
    s16 sprite;                 /* g_RankingSprites index: 2 or 3 */
    u8  clut_row;
    u8  pad;
} RankFace;
extern RankFace g_RankingFaces[18];                             /* 8009BE8C, by character id */
extern u8 NameEntry_Symbols[5];                                 /* 8009BE84: [ \ ] a e */

/* ---- the ranking screens' own variables and routines ---- */
extern u8  g_RankingArchive[];   /* 8009D7B0: load buffer behind the overlay */
extern u8  g_RankingBank;        /* 80191A7C */
extern u8  g_RankingPhase;       /* 80191A7D */
extern u8  g_RankingStep;        /* 80191A7E */
extern s16 g_EntryColumn;        /* 80191A80: letter being entered, 0..2 */
extern s16 g_EntryLetter;        /* 80191A82: 0..28 letters, 29 delete, 30 END */
extern u16 g_RankingTimer;       /* 80191A84 */
extern s16 g_RankingSlide;       /* 80191A86 */
extern s16 g_RankingBounce;      /* 80191A88 */
extern s16 g_EntryRank;          /* 80191A8A */
extern s16 g_RankingHold;        /* 80191A8C */
extern s16 g_EntryBlink;         /* 80191A8E */
extern u8  g_EntryDone;          /* 80191A90: 1 = the row fades in, 2 = finished */
extern s16 g_EntryFade;          /* 80191A92 */
extern s32 g_EntryRepeat[2];     /* 80191A98: frames Right / Left has been held */
extern u8  g_DigitU;            /* 80191AA0 the last digit's place in the texture; written only */
extern u8  g_DigitV;            /* 80191AA1 */

void Ranking_SlideIn(s8 sound);                                  /* 80090528 */
void Ranking_SlideStep(s16 from, s16 to, s8 sound);              /* 80090570 */
void Ranking_DrawHeading(s16 x, s16 y, s16 back_x, s16 back_y);  /* 800907D8 */
void Ranking_SlideBounce(s8 sound);                              /* 80090BE4 */
void Ranking_DrawTable(s32 selected, s8 cursor, s8 working);     /* 80090C40 */
void NameEntry_Step(void);                                       /* 8009150C */
s32  NameEntry_InsertRecord(void);                               /* 80091610 */
void NameEntry_PickLetter(void);                                 /* 80091750 */
void NameEntry_PickEnd(u8 *cursor);                              /* 80091C78 */
u8   NameEntry_LetterAt(u8 index);
u8   NameEntry_IndexOf(u8 letter);
s32  Ranking_DrawText(u8 r, u8 g, u8 b, s16 x, s16 y, s32 unused, s32 blend, s32 unused2, const u8 *text); /* 80091F60 */
void Ranking_DrawNumber(u8 r, u8 g, u8 b, s16 x, s16 y, s32 unused, s32 blend, s32 unused2, s32 value); /* 800921EC */

#endif
