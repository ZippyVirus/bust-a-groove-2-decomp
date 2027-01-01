/*
 * campaign_new_run.c -- Campaign_InitNewRun 8001FE24 and CampaignMap_Load 8003235C (Main Executable).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/campaign_new_run.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

int  rand(void);                                        /* 8004B5DC BIOS A0:2Fh */
int  TimTable_DecompressUpload(void *table, u8 *archive, int start);   /* 800302CC Confirmed (tim_table_load.c) */
u32  Archive_GetChild(u8 *archive, int index, u8 **child);             /* 8001F8CC Confirmed: returns the size */
void Dbi_Install(u8 *dbi, u32 dest);                    /* 8001F7E0 Confirmed (Overlay_Install) */
int  Sound_OpenBankGroup(u8 *group, int n);             /* 8002CDF4 Likely */
void *Memcpy_Fast(void *dst, const void *src, u32 n);   /* 8001F038 Confirmed */

/* ---- 8001FE24 Campaign_InitNewRun, Confirmed (title single-player launch, 80099A80) ---------------------------- */
extern u32 g_TotalScore;              /* 8005FBA4 */
extern u8  g_CampaignFlag61;          /* 8005FB61 Speculative: cleared with the score */
extern u8  g_Route;                   /* 8005FB50: route 0..3 = rand() % 4 */
extern u8  g_CpuSkill;                /* 8005FB51 */
extern u8  g_CampaignFlag71;          /* 8005FB71 */
extern u8  g_NodeCleared[17];         /* 8005FB78: [0] = 1, the rest 0 */
extern u8  g_CampaignFlagC7C;         /* 8005FC7C */
extern u8  g_CampaignFlagBE;          /* 8005FBBE */
extern u8  g_CampaignFlagD8;          /* 8005FBD8 */
extern u32 g_CampaignWords[2];        /* 8005FB90: {0, 2} */
extern u8  g_CampaignFlagBC[2];       /* 8005FBBC */
extern u16 g_Stage;                   /* 8005FB56 */
extern u8  g_CampaignFlag4C;          /* 8005FB4C */
extern u8  g_RouteTable[4][17];       /* 800526AC Confirmed: 4 routes x 17 nodes */

void Campaign_InitNewRun(void)
{
    int r; unsigned k;
    g_TotalScore = 0;
    g_CampaignFlag61 = 0;
    r = rand();
    g_Route = r % 4;
    g_CpuSkill = 0;
    g_CampaignFlag71 = 0;
    g_NodeCleared[0] = 1;
    for (k = 1; k < 17; k++)
        g_NodeCleared[k] = 0;
    g_CampaignFlagC7C = 0;
    g_CampaignFlagD8 = 0;
    g_CampaignFlagBE = 0;
    g_CampaignWords[0] = 0;
    g_CampaignFlagBC[0] = 0;
    g_CampaignWords[1] = 2;
    g_CampaignFlagBC[1] = 0;
    g_Stage = 0;
    g_CampaignFlag4C = 0;
}

/* ---- 8001FEF4 Players_SetDefaults, Likely (Title and Options calls it three times): player 1 is character 0, player 2
 * character 2, costumes and stage 0. The same values as in Campaign_InitNewRun. -------------------------------- */
void Players_SetDefaults(void)
{
    g_CampaignFlag71 = 0;
    g_CampaignWords[0] = 0;
    g_CampaignFlagBC[0] = 0;
    g_CampaignWords[1] = 2;
    g_CampaignFlagBC[1] = 0;
    g_Stage = 0;
    g_CampaignFlag4C = 0;
}

/* ---- 8003235C CampaignMap_Load(archive), Likely (Scene_LoadStep 80034014): the campaign map scene's TIMs, its code,
 * the dancer's map icon sheet, its sound bank and (when both sides are set) a data child copied to a buffer. ------ */
extern u8  g_CampaignMapTims[];       /* 8005623C TimSprite table (0x30-byte records, name pointer first) */
extern u16 g_CampaignMapIconPos[][4]; /* 8005653C x, y, w, h per icon sprite */
extern u32 g_DbiInstallAddress;       /* 80010E54: 801CC510, the P1 overlay window (executable data) */
extern u8 *g_CharTexSlots[2][19];     /* 800548CC Confirmed */
extern u8  g_PackedPlayer1;           /* 8008A318: character + (costume << 5), 0xFF none */
extern u8  g_PackedPlayer2;           /* 8008A319: side 2 */
extern u8 *g_MapDataSource;           /* 8008A304 Speculative */
extern u8 *g_MapData[2];              /* 8008A2F0: [0] destination, [1] its end rounded up to a word */

void CampaignMap_Load(u8 *archive)
{
    u8 *child, *tims, *p;
    u16 *pos;
    int next;
    u32 size;

    next = TimTable_DecompressUpload(g_CampaignMapTims, archive, 0);
    Archive_GetChild(archive, next, &child);
    Dbi_Install(child, g_DbiInstallAddress);
    next++;
    tims = g_CharTexSlots[0][g_PackedPlayer1 & 0x1F];
    if (**(s8 **)tims != 0) {
        p = tims;
        pos = g_CampaignMapIconPos[0];
        do {
            *(u16 *)(p + 6) = pos[0];
            *(u16 *)(p + 8) = pos[1];
            *(u16 *)(p + 0xA) = pos[2];
            *(u16 *)(p + 0xC) = pos[3];
            p += 0x30;
            pos += 4;
        } while (**(s8 **)p != 0);
    }
    next = TimTable_DecompressUpload(tims, archive, next);
    Archive_GetChild(archive, next++, &child);
    Sound_OpenBankGroup(child, 0);
    if (g_PackedPlayer1 == 0xFF || g_PackedPlayer2 == 0xFF)
        return;
    g_MapData[0] = g_MapDataSource;
    size = Archive_GetChild(archive, next, &child);
    Memcpy_Fast(g_MapData[0], child, size);
    g_MapData[1] = (u8 *)(((u32)g_MapData[0] + size + 3) & ~3u);
}
