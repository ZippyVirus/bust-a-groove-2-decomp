/*
 * fever_load_step.c -- Fever_LoadStep (Main Executable 800313EC..800316EB).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/fever_load_step.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * A step of the FEVER TIME load for the dancer in g_FeverActor (called each frame until it returns 0): read the
 * character's fever package (BUST2.BIN row CharAnimBlock[id][level - 1]) to the arena cursor + 0x5BC, poll it, and when it
 * is a DFS_ package append its clips (child 0) to the dancer's clip list and its cameras (child 1) to the shared
 * camera list, rebuilding the clip tables in the arena. Returns 1 while loading, 0 when done.
 */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

extern u8   g_FeverLoadState;          /* 8008A2D0: 0 start a read, 1 polling */
extern u8  *g_FeverPackage;            /* 8008A2D4: where the package is read */
extern u8  *g_SceneCursor;             /* 8008A30C: arena cursor (the package goes 0x5BC after it) */
extern u8  *g_FeverActor;              /* 8008A31C */
extern u8   g_FeverLevel;              /* 8005FBB0: 1 or 2 */
extern u16  CharAnimBlock[][2];        /* 80056704 [id][level - 1]: 18 ids */
extern u32 *g_SharedCameras;           /* 8005E668: {count, list} */
extern u8  *g_DancerObjects[][2];      /* 80060E30 [side][0 dancer, 1 companion] */

int  Archive_StartRead(int entry, void *dest);   /* 8001F5E8 */
int  Archive_PollRead(void);                     /* 8001F69C: > 0 sectors left, 0 done, < 0 error */
int  IsDfsMagic(const void *p);                  /* 8001F86C: *p == "DFS_" */
int  Archive_GetChild(void *package, int child, void **out);   /* 8001F8CC */
void *Memcpy_Bios(void *d, const void *s, u32 n);              /* 8004B5BC: BIOS memcpy */
u32  ClipList_Append(void *clips, u32 *list);                  /* 800123E8 (Likely role): returns clips added */
void ClipList_BuildLengths(u8 *actor);                         /* 80012418 (Likely role) */
void ClipList_BuildEvents(u32 *list, u32 *events, u32 count);  /* 80012490 (Likely role) */
u32  Records_IndexPointers(void *records, u32 *list);          /* 800140EC: returns records added */

#define F32(p, o)  (*(u32 *)((u8 *)(p) + (o)))
#define FPTR(p, o) (*(u32 **)((u8 *)(p) + (o)))

/* NONMATCHING (CC1PSX 2.95.2 -O2): 15 of 192 words, 16 bytes shorter. */
int Fever_LoadStep(int poll)
{
    void *clips, *cameras;             /* sp+0x10, sp+0x14 */
    u8 *cursor, *actor, *companion;
    u32 pad, i, added, total, *shared;
    int left;

    if (!poll) {
        g_FeverLoadState = 0;
        g_FeverPackage = g_SceneCursor + 0x5BC;
    }
    if (g_FeverLoadState == 0) {
        u16 *row = &CharAnimBlock[g_FeverActor[4]][g_FeverLevel - 1];
        Archive_StartRead(*row, g_FeverPackage);
        g_FeverLoadState = 1;
        return 1;
    }
    if (g_FeverLoadState != 1)
        return 1;
    left = Archive_PollRead();
    if (left == -1) {                  /* only -1 restarts; other errors count as busy */
        g_FeverLoadState = 0;
        return 1;
    }
    if (left != 0)
        return 1;
    if (!IsDfsMagic(g_FeverPackage)) {
        g_FeverLoadState = 0;
        return 1;
    }
    Archive_GetChild(g_FeverPackage, 0, &clips);
    cursor = g_SceneCursor;
    Archive_GetChild(g_FeverPackage, 1, &cameras);

    /* the clip list moves to the cursor; level 2 pads it to 126 entries with copies of clip 0 */
    pad = 0;
    if (g_FeverLevel == 2)
        pad = 0x7E - F32(g_FeverActor, 0x820);
    Memcpy_Bios(cursor, FPTR(g_FeverActor, 0x824), F32(g_FeverActor, 0x820) * 4);
    actor = g_FeverActor;
    i = F32(actor, 0x820);
    FPTR(actor, 0x824) = (u32 *)cursor;
    for (; i < F32(actor, 0x820) + pad; i++)
        FPTR(actor, 0x824)[i] = FPTR(actor, 0x824)[0];
    added = ClipList_Append(clips, FPTR(g_FeverActor, 0x824) + F32(g_FeverActor, 0x820) + pad);
    actor = g_FeverActor;
    total = F32(actor, 0x820) + pad + added;
    cursor += total * 4;
    FPTR(actor, 0x828) = (u32 *)cursor;
    cursor = (u8 *)((u32)(cursor + total * 2 + 3) & ~3u);
    FPTR(actor, 0x82C) = (u32 *)cursor;
    cursor += total * 4;
    F32(actor, 0x820) = F32(actor, 0x820) + (pad + added);
    ClipList_BuildLengths(actor);
    actor = g_FeverActor;
    ClipList_BuildEvents(FPTR(actor, 0x824), FPTR(actor, 0x82C), F32(actor, 0x820));

    /* the companion shares the tables */
    actor = g_FeverActor;
    companion = g_DancerObjects[actor[5]][1];
    if (companion) {
        FPTR(companion, 0x824) = FPTR(actor, 0x824);
        FPTR(companion, 0x828) = FPTR(actor, 0x828);
        FPTR(companion, 0x82C) = FPTR(actor, 0x82C);
        F32(companion, 0x820) = F32(actor, 0x820);
    }

    /* the shared camera list moves after them and takes child 1's cameras */
    Memcpy_Bios(cursor, (void *)g_SharedCameras[1], g_SharedCameras[0] * 4);
    shared = g_SharedCameras;
    i = shared[0];
    shared[1] = (u32)cursor;
    added = Records_IndexPointers(cameras, (u32 *)cursor + i);
    g_SharedCameras[0] += added;
    return 0;
}
