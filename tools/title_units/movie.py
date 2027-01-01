"""overlay_diff units for the logos, the opening and the movie player (src/title_retail/logos.c, opening.c,
movie_player.c).

Three waits of the movie player count 0x800000 tries before they give up, too many for a test. Both sides run with a wait
of SHORT tries: the C through -DWAIT_TIME, retail through a patch of the instruction that loads the constant. That the
constant itself is 0x800000 is shown by the byte match."""
import struct
from pathlib import Path

import main_exe_diff as m
import overlay_diff
import overlay_units

ROOT = Path(__file__).resolve().parents[2]
SOURCES = [ROOT / 'src/title_retail' / name for name in ('logos.c', 'opening.c', 'movie_player.c')]
LEDGER = overlay_units.ledger(ROOT / 'decomp/title/retail_ledger.csv')
PROTOS = overlay_units.prototypes([ROOT / 'include/bag2_select_externals.h', ROOT / 'include/bag2_options.h', *SOURCES])
IMAGE = overlay_diff.overlay_image(overlay_diff.COMPONENTS['title'])
BSS, END = 0x80191A00, 0x80191D00
LIST, TOP, PACKETS = 0x80150000, 0x80151000, 0x80158000
HEADER, NAME, CELL, FILE = 0x80152000, 0x80153000, 0x80154000, 0x80154100
SHORT = 5
PATCHES = {'Movie_NextVlc': (0x800985AC, 0x3C110080, 0x24110000 | SHORT),       # lui s1,0x80 -> li s1,SHORT
           'Movie_NextFrame': (0x80098634, 0x3C120080, 0x24120000 | SHORT),     # s2
           'Movie_Sync': (0x80098770, 0x3C020080, 0x24020000 | SHORT)}          # v0
ACTIVE, ENDED, VLCID, RECTID, ISDONE = 0x8005E6A0, 0x80191BF8, 0x80191C08, 0x80191C20, 0x80191C2C


def get(uc, a, n=4):
    return int.from_bytes(uc.mem_read(a & 0x1FFFFFFF, n), 'little')


def put_word(uc, a, v):
    uc.mem_write(a & 0x1FFFFFFF, struct.pack('<I', v & 0xFFFFFFFF))


def busy(uc):
    """True while the state's count of failed tries lasts."""
    left = get(uc, CELL)
    if left:
        put_word(uc, CELL, left - 1)
    return left > 0


# Stand-ins that do what the real routine does to the memory its caller reads afterwards.
def search_file(uc, regs):
    if busy(uc):
        return -(get(uc, CELL) & 1)                     # not found: 0 or -1
    uc.mem_write(regs[0] & 0x1FFFFFFF, bytes(uc.mem_read(FILE & 0x1FFFFFFF, 24)))
    return regs[0]


def get_next(uc, regs):
    if busy(uc):
        return 1
    put_word(uc, regs[0], 0x80156780)
    put_word(uc, regs[1], HEADER)
    return 0


def next_vlc(uc, regs):
    put_word(uc, VLCID, get(uc, VLCID) ^ 1)
    return 0


def movie_start(uc, regs):
    put_word(uc, ACTIVE, 1)
    return 0


def movie_update(uc, regs):
    if not busy(uc):
        put_word(uc, ACTIVE, 0)
    return 0


def movie_stop(uc, regs):
    put_word(uc, ACTIVE, 0)
    return 0


def unpack_sprites(uc, regs):
    uc.mem_write(regs[0] & 0x1FFFFFFF, bytes(48 * 8))
    return 8


MODELS = {'CdSearchFile': search_file, 'StGetNext': get_next, 'Movie_NextVlc': next_vlc, 'Movie_Start': movie_start,
          'Movie_Update': movie_update, 'Movie_Stop': movie_stop, 'TimTable_DecompressUpload': unpack_sprites}
# What a pointer argument points at, where the caller filled it.
WIDTHS = {'ClearImage': (('mem', 8), 8, 8, 8), 'LoadImage': (('mem', 8), 32), 'Tile_AddRect': (('mem', 8), ('mem', 4), 32),
          'CdControl': (8, ('mem', 3), 32), 'CdControlB': (8, ('mem', 1), 32), 'CdSearchFile': (32, 'str'),
          'Movie_Start': ('str', 32, 32)}


def stubs_for(name):
    out = {}
    for callee, (address, widths) in overlay_units.callees(IMAGE, LEDGER, PROTOS, name).items():
        widths = WIDTHS.get(callee, widths)
        if name == 'Movie_Start' and callee == 'DecDCToutCallback':
            widths = (0,)       # the address of Movie_StripDone, which is another one in the compiled C
        out[callee] = (address, widths, *([MODELS[callee]] if callee in MODELS else []))
    return out


def state_for(name):
    def make(rng):
        r, pick = rng.randint, rng.choice
        bss = bytearray(rng.randbytes(END - BSS))
        mem = []

        def put(a, v, n=4):
            assert BSS <= a <= END - n, f'{a:08X} is outside the block'
            bss[a - BSS:a - BSS + n] = (v & ((1 << 8 * n) - 1)).to_bytes(n, 'little')

        def mm(a, v, n=4):
            mem.append((a, v & ((1 << 8 * n) - 1), n))

        size = lambda: pick([320, 240, 304, 480, 24, r(1, 640), r(1, 640), r(0, 0xFFFF)])
        end_frame = pick([2, 921, r(0, 2000)])
        put(0x80191BF0, end_frame)
        put(0x80191BF4, 0x80112345)
        put(ENDED, pick([0, 0, 1, 2]))
        put(0x80191BFC, r(0, 1))                            # first strip
        put(0x80191C00, 0x80100000)
        put(0x80191C04, 0x80110000)
        put(VLCID, r(0, 1))
        put(0x80191C0C, 0x80120000)
        for i in range(2):
            x, y, w, h = pick([0, 0, 16]), pick([0, 240]), pick([480, 456, 450, r(1, 960)]), pick([240, 224, r(1, 480)])
            for k, v in enumerate((x, y, w, h)):
                put(0x80191C10 + 8 * i + 2 * k, v, 2)
        put(RECTID, r(0, 1))
        for k, v in enumerate((pick([0, 24, 432, 456, 480, r(0, 1000)]), pick([0, 240]), pick([24, 24, r(-40, 100)]),
                               pick([240, 240, 224, r(-20, 480)]))):
            put(0x80191C24 + 2 * k, v, 2)
        put(ISDONE, r(0, 1))
        mm(ACTIVE, pick([0, 1, 1, 1]))
        width, height = size(), size()
        mm(0x8009C630, width)
        mm(0x8009C634, height)
        mm(HEADER + 8, max(0, end_frame + pick([-1, 0, 1, r(-900, 900)])))
        mm(HEADER + 0x10, pick([width, width, size()]), 2)
        mm(HEADER + 0x12, pick([height, height, size()]), 2)
        mm(0x8008B6BC, r(0, 1))
        mm(0x80080674, rng.getrandbits(16), 2)
        mm(0x8006EEC0, rng.getrandbits(16), 2)
        mm(0x801919F0, r(0, 6))                             # left half of the current logo
        for i in range(8):
            a = 0x8009BB84 + 48 * i
            mem.extend((a + k, rng.getrandbits(32), 4) for k in range(0, 48, 4))
        mm(0x8005E7B8, pick([0, 1, 2, 3, 4, r(-3, 9)]))
        mm(0x8005E7BC, pick([0, 1, 2, 3, 3, r(-2, 6)]))
        mm(0x8005E7C0, pick([0, 1, 57, 58, 59, 60, 61, r(-5, 90)]))
        for side in range(2):
            mm(0x8005FD60 + 8 * side, rng.getrandbits(16), 2)
            mm(0x8005FD62 + 8 * side, pick([0, 0, 0x800, rng.getrandbits(16)]), 2)
        mm(0x8006EE88, LIST)
        mm(0x8006EE74, TOP)
        mm(0x80052E10, PACKETS)
        mm(CELL, pick([0, 0, 1, 2, SHORT - 1, SHORT, SHORT + 1, 9]))
        args = {'Movie_Start': [NAME, 0x80100000, end_frame], 'Movie_NextVlc': [0x80191C00],
                'Movie_NextFrame': [0x80191C00], 'Movie_Sync': [0x80191C00, r(0, 1)]}.get(name, [])
        late = lambda v: [0] * pick([0, 0, 1, SHORT - 1, SHORT, SHORT + 1]) + [v]      # fails some times, then `v`
        rets = {n: [rng.getrandbits(8) for _ in range(16)] for n in PROTOS}
        rets.update(CdControl=late(1), CdRead2=late(1), Movie_NextFrame=late(0x80156780), IsBpeMagic=late(1),
                    Archive_LoadEntrySize=[r(0, 0x40000) for _ in range(8)])
        return dict(mem=mem, args=args, rets=rets, clobber=[rng.getrandbits(32) for _ in m.SCRATCH],
                    bytes=[(BSS, bss), (PACKETS, rng.randbytes(0x200)), (LIST, rng.randbytes(16)), (TOP, rng.randbytes(16)),
                           (NAME, b'\\STR\\TEST.STR;1\0'), (FILE, rng.randbytes(24))])
    return make


UNITS = [dict(name=name, entry=LEDGER[name][0], source=source, state=state_for(name), stubs=stubs_for(name),
              ret=PROTOS[name][2], cflags=[*overlay_units.CFLAGS, f'-DWAIT_TIME={SHORT}'],
              patches=[PATCHES[name]] if name in PATCHES else [])
         for name, source in overlay_units.defined(SOURCES, LEDGER).items()]
