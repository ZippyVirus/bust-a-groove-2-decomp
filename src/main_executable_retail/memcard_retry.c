/*
 * memcard_retry.c -- the memory-card retry wrappers of the Main Executable (MemCard_ProbeRetry 80023D90,
 * MemCard_SaveRetry 80023E3C).
 *
 * DECOMPILED 2026-11-27 from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/memcard_retry.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 * The callees are memcard_save.c's MemCard_Probe 80023814 (0 ok, 1 unformatted, 2 no card; other values are
 * transient) and MemCard_Save 800239CC (0 ok).
 */
typedef unsigned int u32;

int MemCard_Probe(int port);                /* 80023814 */
int MemCard_Save(int port);                 /* 800239CC */

/* 80023D90 MemCard_ProbeRetry (Confirmed): up to six probes while the result is not 0, 1 or 2 (unsigned: -1 retries);
 * returns the last result. */
int MemCard_ProbeRetry(int port)
{
    int tries = 1, r;

    for (;;) {
        r = MemCard_Probe(port);
        if ((u32)r < 3)
            return r;
        if (!(tries++ < 6))
            return r;
    }
}

/* 80023DE8 MemCard_FormatRetry (Confirmed): up to six tries until MemCard_Format returns 0; 0 or -1. */
int MemCard_Format(int port);               /* 800238EC */
int MemCard_FormatRetry(int port)
{
    int tries;

    for (tries = 1; ; ) {
        if (MemCard_Format(port) != 0) {
            if (tries++ < 6)
                continue;
            return -1;
        }
        return 0;
    }
}

/* 80023E90 MemCard_LoadRetry (Confirmed): up to six tries until MemCard_Load returns 0; 0 or -1. */
int MemCard_Load(int port);                 /* 80023C90 */
int MemCard_LoadRetry(int port)
{
    int tries;

    for (tries = 1; ; ) {
        if (MemCard_Load(port) != 0) {
            if (tries++ < 6)
                continue;
            return -1;
        }
        return 0;
    }
}

/* 80023E3C MemCard_SaveRetry (Confirmed by its body: MemCard_Save up to six times until it returns 0): returns 0 or
 * the last failure. */
int MemCard_SaveRetry(int port)
{
    int tries, r;

    for (tries = 1; ; ) {
        r = MemCard_Save(port);
        if (r != 0) {
            if (tries++ < 6)
                continue;
            return r;
        }
        return 0;
    }
}
