/*
 * xa_volume_native.c -- Xa_ApplyTrackVolume 80035BE0..80035C47 (Main Executable).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/xa_volume_native.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * level = master (8008A332) x track level (80056BC8[track & 0xFF], 32 tracks) / 127, kept in 8008A35C and applied
 * to the CD mixer.
 */
typedef unsigned char u8;
typedef unsigned int u32;

void Xa_ApplyCdMixVolume(int volume);                   /* 800359A0 Confirmed */
extern u8 g_XaMasterVolume;                             /* 8008A332 */
extern u8 g_XaVolume;                                   /* 8008A35C */
extern u8 g_XaTrackLevelRetail[32];                     /* 80056BC8 */

/* 80035BE0 Xa_ApplyTrackVolume(track), Confirmed */
void Xa_ApplyTrackVolume(int track)
{
    u32 t = track & 0xFF;
    g_XaVolume = (u8)((int)(g_XaMasterVolume * g_XaTrackLevelRetail[t]) / 127);
    Xa_ApplyCdMixVolume(g_XaVolume);
}
