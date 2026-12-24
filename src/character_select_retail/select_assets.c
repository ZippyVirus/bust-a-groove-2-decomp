/* Retail USA Character Select (BUST2.BIN entry 5): asset and music loading. */
#include "bag2_select_externals.h"

extern TimSprite SelectUiSprites[11];         /* 80096820 */
extern TimSprite Retail_PortraitSprites[19];  /* 80096160 */
extern TimSprite StagePreviewSprites[13];     /* 800964F0 */
extern TimSprite LabelSheets[4];              /* 80096760 */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 67 words, same size. */
int SelectAssets_Load(void)
{
    int size, child;
    u8 *archive;
    void *bank;
    u8 info[4];

    do {
        size = Archive_LoadEntry(13, g_Entry13Buffer);
    } while (!IsBpeMagic(g_Entry13Buffer));

    archive = g_Entry13Buffer + ((size + 3) / 4) * 4;
    Bpe_Decompress(g_Entry13Buffer, archive, info);

    g_SelectScreen.sound_handle = 0;
    Archive_GetChild(archive, 0, &bank);
    Sound_SetReverb(3, 0x7F, 0x7F);
    g_SelectScreen.sound_handle = (u8)Sound_OpenBankGroup(bank, 0);

    child = TimTable_DecompressUpload(SelectUiSprites, archive, 1);
    child = TimTable_Resolve(Retail_PortraitSprites, archive, child);
    child = TimTable_Resolve(StagePreviewSprites, archive, child);
    TimTable_DecompressUpload(LabelSheets, archive, child);
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 23 of 24 words, same size. */
int SelectMusic_Start(void)
{
    int track;
    Xa_Stop();
    Xa_Update(0);
    track = g_ChallengerFlag ? 14 : 13;
    Xa_SeekFile(track);
    Xa_ApplyTrackVolume(track);
    Xa_Play(track, 0);
    return 1;
}

