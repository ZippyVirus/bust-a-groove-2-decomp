/* Prototypes of the Character Select routines with their retail addresses. */
#ifndef BAG2_SELECT_FUNCTIONS_H
#define BAG2_SELECT_FUNCTIONS_H

void CharacterSelect_Init(void);   /* 8008F76C */
int CharacterSelect_Update(void);   /* 8008F9B0 */
int ScreenFade_UpdateExit(int next_global_state, int exit_mode, int exit_state);   /* 8008FBA8 */
int SelectState_Setup(void);   /* 8008FCE4 */
int SelectCursors_Setup(void);   /* 8008FD04 */
int SelectState_Choosing(void);   /* 800900D4 */
int StageSelect_Open(void);   /* 80090358 */
int SelectState_IconsFlyOut(void);   /* 80090500 */
int SelectState_EnterStageSelect(void);   /* 80090670 */
int SelectState_StageSelect(void);   /* 800906A0 */
int StageSelect_Cancel(void);   /* 80090874 */
int SelectState_IconsReturn(void);   /* 800908D0 */
int SelectState_BeginExit(void);   /* 80090B34 */
int SelectState_ExitFade(void);   /* 80090B50 */
int Challenger_Begin(void);   /* 80090D1C */
int SelectState_Challenger(void);   /* 80090E6C */
int StageCursor_Input(SelectCursor *st);   /* 8009105C */
int StageSelect_TryCommit(void);   /* 80091700 */
int CharacterSelect_TryCommit(void);   /* 800917EC */
int Selection_ApplyMirrorCostume(void);   /* 80091998 */
int CommandMode_Input(SelectCursor *c);   /* 80091A2C */
int CharacterCursor_Input(SelectCursor *c);   /* 80091C4C */
int Cursor_MarkIcon(SelectCursor *c);   /* 80092084 */
int IconGrid_ClearCursorBits(SelectIconGroup *group);   /* 800920E0 */
int Portrait_Upload(SelectCursor *c);   /* 80092100 */
int StagePreview_Upload(SelectCursor *st);   /* 800921B8 */
int IconGroup_SetPosition(SelectMotion *origin, int x, int y);   /* 80092218 */
int CharacterCursor_Init(SelectCursor *c, int index, SelectIconGroup *group, int side, int state, int anim_timer, SelectMotion *panel);   /* 80092228 */
int IconGrid_Initialize(SelectIcon *icons, void *unused_args, SelectIconUV *uv, u16 tpage, u16 clut, u16 shade, u16 cursor_bits);   /* 80092274 */
int CharacterSelect_LoadUnlocks(void);   /* 800926B4 */
int SelectAssets_Load(void);   /* 8009281C */
int SelectMusic_Start(void);   /* 80092928 */
int IconGrid_Draw(SelectIconGroup *group);   /* 80092988 */
int IconGrid_DrawCursor(int x, int y, int p1, int p2);   /* 80092A94 */
int PlayerPanel_Draw(SelectCursor *c);   /* 80092EB0 */
int NameLabel_Draw(int side, s16 object, int dx, int dy, int scale, u8 shade);   /* 800932B0 */
int StagePanel_DrawPreview(SelectMotion *panel);   /* 80093610 */
int StagePanel_DrawName(int stage_id);   /* 80093AD0 */
int CenterEmblem_Draw(int scale, int angle);   /* 80093D04 */
int Profile_FormatText(s8 object);   /* 80093D90 */
int Profile_Draw(void);   /* 80093FB0 */
int FormatDecimal(s16 value, s8 *buf, s8 size);   /* 80094774 */
int Heading_Draw(int dx, int dy, int variant);   /* 800948B8 */
int PlayerTag_Draw(SelectCursor *c, int dx, int dy, int scale_x, int scale_y);   /* 80094A28 */
int PanelBackground_Draw(void);   /* 80094B20 */
int CommandModeLabel_Draw(SelectCursor *c, int dx, int dy, int scale_x, int scale_y);   /* 80094BEC */
int PlayerPanel_DrawChoosing(SelectCursor *c, u8 *rgb_out, u8 shade);   /* 80094E78 */
int PlayerPanel_DrawCommandMode(SelectCursor *c, u8 *rgb_out);   /* 80095070 */
int PlayerPanel_DrawDecided(SelectCursor *c);   /* 8009527C */
int Sprite_DrawWaveStrips(u8 r, u8 g, u8 b, int x, int y, int u, int v, int clut, int w, int h, int tpage, int semi, int strips, int amplitude, u32 *ot);   /* 80095434 */
void PolyFT4_DrawScaledCentered(u8 r, u8 g, u8 b, s16 cx, s16 cy, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, int scale, int semi, u32 *ot);   /* 80095654 */
int PolyFT4_DrawRect(u8 r, u8 g, u8 b, int x0, int y0, int x1, int y1, u8 u, u8 v, u16 clut, s16 tw, s16 th, u16 tpage, int semi, u32 *ot);   /* 80095830 */
int Tile_Draw(u8 r, u8 g, u8 b, int x, int y, int w, int h, int semi, u32 *ot);   /* 800959B8 */
void PolyFT4_DrawRotScaled(u8 r, u8 g, u8 b, s16 cx, s16 cy, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, int scale, u16 angle, int semi, u32 *ot);   /* 80095B24 */
int LineG2_Draw(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, s16 x0, s16 y0, s16 x1, s16 y1, int semi, u32 *ot);   /* 80095E24 */
int Motion_AccelToward(s16 *pos, s16 *vel, s16 *target, s16 ax, s16 ay);   /* 80095FC0 */
int Motion_EaseToward(s16 *pos, s16 *target);   /* 8009602C */
int Motion_DecayVelocity(s16 *vel);   /* 8009606C */

#endif
