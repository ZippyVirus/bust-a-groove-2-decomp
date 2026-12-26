#ifndef BAG2_SELECT_EXTERNALS_H
#define BAG2_SELECT_EXTERNALS_H

#include "bag2_select_types.h"

/* A fixed retail address, for the sources that have no symbol for it (Title, Endings). */
#define RAM(type, addr) (*(type *)(addr))

extern SelectIconGroup g_SelectIconGroup; /* 80096CEC */
extern SelectCursor g_SelectCursor[2]; /* 80096EFC */
extern SelectCursor g_StageCursor; /* 80096F3C */
extern SelectMotion g_PanelSlot[3]; /* 80096F5C */
extern s32 g_SelectFrameCounter; /* 80096F80 */
typedef struct {
    s8 sex[8], age[8], height[8], weight[8], bust[8], waist[8], hip[8];
    s8 height_unit[2], weight_unit[2];
    s8 pad[4];
} SelectProfileText;
extern SelectProfileText g_ProfileText; /* 80096F8C */
extern u8 g_Entry13Buffer[]; /* 80096FCC */

extern SelectScreenState g_SelectScreen; /* 80096CBC */

extern s16 g_GameType; /* 8005E6A4 */
extern s32 g_GlobalState; /* 8005E7B4 */
extern s32 g_NextState; /* 80060CC0 */
extern s8 g_NextOverlayMode; /* 80060CC4 */
extern s32 g_PlayerCharacter[2]; /* 8005FB90 */
extern u8 g_PlayerCostume[2]; /* 8005FB58 */
extern u8 g_PlayerCommandMode[2]; /* 8005FBBC */
extern s8 g_ActiveSide; /* 8005FBB8 */
extern s16 g_StageId; /* 8005FB56 */
extern u8 g_StageRandom; /* 8005FB4C */
extern s8 g_ChallengerFlag; /* 8005FB71 */
extern s8 g_RouteIndex; /* 8005FB50 */
extern u8 g_RouteNode; /* 8005FC7C */
extern s8 g_RouteTable[][17]; /* 800526AC */
typedef struct {
    u8 unk_00[0x17];
    u8 unlocked[8];
    u8 dance_view[18];
} SelectSaveFlags;
extern SelectSaveFlags g_SaveFlags; /* 8004F650 */
extern s16 g_XaTrackPlaying; /* 8008A350 */
extern s32 g_FrameStep; /* 8006EE8C */
extern u32 *g_PrimNext; /* 80052E10 */
extern u32 *g_OrderingTable; /* 8006EE88 */
extern u32 *g_OrderingTableTop; /* 8006EE74 */
extern s16 g_SinTable[]; /* 8004F800 */
extern s32 g_UnknownE6CC; /* 8005E6CC */

extern SelectPad g_PadWords[2]; /* 8005FD60 */
#define PAD_HELD(side)        (g_PadWords[side].held)
#define PAD_PRESSED(side)     (g_PadWords[side].pressed)

/* PsyQ addPrim (LIBGPU.H): the 24-bit link must stay a bitfield assignment in one comma expression; masks spelt out by
 * hand compile to another instruction order. Both arguments are evaluated more than once. */
typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
} PrimTag;
#define OT_LINK(slot_ptr, prim)                                                          \
    (((PrimTag *)(prim))->addr = (u32)((PrimTag *)(slot_ptr))->addr,                     \
     ((PrimTag *)(slot_ptr))->addr = (u32)(prim))
#define OT_SLOT(byte_offset)  ((u32 *)((u8 *)g_OrderingTable + (byte_offset)))

typedef struct { u32 tag; u32 code; } DR_TPAGE;
typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut; s16 w, h; } SPRT;
typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; s16 w, h; } TILE;
typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; u8 r1, g1, b1, pad; s16 x1, y1; } LINE_G2;
typedef struct {
    u32 tag; u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
} POLY_FT4;

int  LoadImage(const s16 *rect, const void *data);          /* 80048234 */
int  LoadImage2(const s16 *rect, const void *data);         /* 8004A6A4 */
void SetPolyFT4(void *p);                                   /* 8004AE6C */
void SetSprt(void *p);                                      /* 8004AECC */
void SetTile(void *p);                                      /* 8004AEEC */
void SetLineG2(void *p);                                    /* 8004AF2C */
void SetSemiTrans(void *p, int on);                         /* 8004AD9C */
void SetDrawTPage(void *p, int dfe, int dtd, int tpage);    /* 8004AF6C */
char *strncpy(char *d, const char *s, int n);               /* 8004B58C */
int  strlen(const char *s);                                 /* 8004B59C */
void *memset(void *d, int c, int n);                        /* 8004B5CC */
int  rand(void);                                            /* 8004B5DC */

int  Archive_LoadEntry(int entry, void *dest);              /* 8001F6C0 */
int  IsBpeMagic(const void *p);                             /* 8001F89C */
int  Archive_GetChild(void *archive, int index, void **out);/* 8001F8CC */
void Bpe_Decompress(const void *src, void *dst, void *info);/* 80035DC4 */
int  TimTable_DecompressUpload(TimSprite *table, void *archive, int child); /* 800302CC */
int  TimTable_Resolve(TimSprite *table, void *archive, int child);          /* 80030310 */
int  Font_DrawText(u8 r, u8 g, u8 b, s16 x, s16 y, u16 palette, int semi, s16 font, const char *text);                       /* 8001F970 */
int  Font_TextWidth(const char *text, int font);            /* 8001FD40 */
int  Sfx_Play(int id, int a, int b, int c);                 /* 8002D230 */
int  Sound_OpenBankGroup(void *archive, int group);         /* 8002CDF4 */
void Sound_CloseBanksFrom(int handle);                      /* 8002CE88 */
int  Sound_SetReverb(int type, int depth_l, int depth_r);   /* 8002D494 */
void Sound_SetMixLevel(int l, int r);                       /* 8002D574 */
void Frame_ResetGraphics(void);                             /* 8002CA20 */
void Frame_Begin(void);                                     /* 8002C7F0 */
void Sound_UpdateVoiceSlots(void);                          /* 8002CFCC */
void PolyFT4_DrawScaledCentered_Exe(u8 r, u8 g, u8 b, s16 cx, s16 cy, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, int scale, int semi, u32 *ot); /* 8002D68C */
void Xa_Stop(void);                                         /* 800356F8 */
int  Xa_Play(int track, int flag);                          /* 80035760 */
void Xa_SeekFile(int track);                                /* 80035930 */
void Xa_RequestFade(int v);                                 /* 80035A80 */
void Xa_Update(int a);                                      /* 80035AA8 */
void Xa_ApplyTrackVolume(int track);                        /* 80035BE0 */

#include "bag2_select_functions.h"

#endif
