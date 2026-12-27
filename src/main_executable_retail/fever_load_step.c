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
void  Memcpy_Bios(void *d, const void *s, u32 n);              /* 8004B5BC: BIOS memcpy */
u32  ClipList_Append(void *clips, u32 *list);                  /* 800123E8 (Likely role): returns clips added */
void ClipList_BuildLengths(u8 *actor);                         /* 80012418 (Likely role) */
void ClipList_BuildEvents(u32 *list, u32 *events, u32 count);  /* 80012490 (Likely role) */
u32  Records_IndexPointers(void *records, u32 *list);          /* 800140EC: returns records added */

#define F32(p, o)  (*(u32 *)((u8 *)(p) + (o)))
#define FPTR(p, o) (*(u32 **)((u8 *)(p) + (o)))

/* NONMATCHING (CC1PSX 2.95.2 -O2): 15 of 192 words, 16 bytes shorter. */
typedef struct { u8 head[4]; u8 id, side; u8 body[0x81A]; u32 clip_count; u32 *clips; u32 *lengths; u32 *events; } FeverDancer;
typedef struct { u32 count; u32 *list; } CameraList;
#define DANCER ((FeverDancer *)g_FeverActor)
#define SHARED ((CameraList *)g_SharedCameras)
int Fever_LoadStep(int poll)
{
    void *clips, *cameras;             /* sp+0x10, sp+0x14 */
    u8 *cursor;
    FeverDancer *companion;
    u32 pad, i, added, total;
    int left;

    if (!poll) {
        g_FeverLoadState = 0;
        g_FeverPackage = g_SceneCursor + 0x5BC;
    }
    switch (g_FeverLoadState) {
    case 0:
        Archive_StartRead(CharAnimBlock[DANCER->id][g_FeverLevel - 1], g_FeverPackage);
        g_FeverLoadState = 1;
        break;
    case 1:
        left = Archive_PollRead();
        if (left == -1) {                  /* only -1 restarts; other errors count as busy */
            g_FeverLoadState = 0;
            break;
        }
        if (left != 0)
            return 1;
        if (!IsDfsMagic(g_FeverPackage)) {
            g_FeverLoadState = 0;
            break;
        }
        pad = 0;
        cursor = g_SceneCursor;
        Archive_GetChild(g_FeverPackage, 0, &clips);
        Archive_GetChild(g_FeverPackage, 1, &cameras);

        /* the clip list moves to the cursor; level 2 pads it to 126 entries with copies of clip 0 */
        if (g_FeverLevel == 2)
            pad = 0x7E - DANCER->clip_count;
        Memcpy_Bios(cursor, DANCER->clips, DANCER->clip_count * 4);
        DANCER->clips = (u32 *)cursor;
        for (i = DANCER->clip_count; i < DANCER->clip_count + pad; i++)
            DANCER->clips[i] = DANCER->clips[0];
        added = ClipList_Append(clips, DANCER->clips + DANCER->clip_count + pad);
        total = DANCER->clip_count + pad + added;
        cursor += total * 4;
        DANCER->lengths = (u32 *)cursor;
        cursor += total * 2;
        cursor = (u8 *)((u32)(cursor + 3) & ~3);
        DANCER->events = (u32 *)cursor;
        cursor += total * 4;
        DANCER->clip_count += pad + added;
        ClipList_BuildLengths(g_FeverActor);
        ClipList_BuildEvents(DANCER->clips, DANCER->events, DANCER->clip_count);

        /* the companion shares the tables */
        companion = (FeverDancer *)g_DancerObjects[DANCER->side][1];
        if (companion) {
            companion->clips = DANCER->clips;
            companion->lengths = DANCER->lengths;
            companion->events = DANCER->events;
            companion->clip_count = DANCER->clip_count;
        }

        /* the shared camera list moves after them and takes child 1's cameras */
        Memcpy_Bios(cursor, SHARED->list, SHARED->count * 4);
        SHARED->list = (u32 *)cursor;
        SHARED->count += Records_IndexPointers(cameras, (u32 *)cursor + SHARED->count);
        return 0;
    }
    return 1;
}
