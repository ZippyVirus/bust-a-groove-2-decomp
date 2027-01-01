"""main_exe_diff units: the Options screen's memory card pages (src/main_executable_retail/memcard_screens.c).

The states are memcard_menu.py's: a phase from the list, the message box, yes/no answer, timer, pads, save blocks and card results at random.
"""
import importlib.util
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCREENS = ROOT / 'src/main_executable_retail/memcard_screens.c'
_spec = importlib.util.spec_from_file_location('memcard_menu_states', Path(__file__).with_name('memcard_menu.py'))
_menu = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_menu)

STUBS = {
    'Sound_UpdateVoiceSlots': (0x8002CFCC, ()),
    'MemCard_ProbeRetry': (0x80023D90, (32,)), 'MemCard_FileMissing': (0x80023978, (32,)),
    'MemCard_LoadRetry': (0x80023E90, (32,)), 'MemCard_SaveRetry': (0x80023E3C, (32,)),
    'MemCard_FormatRetry': (0x80023DE8, (32,)), 'Dialog_OpenYesNo': (0x80026AC8, ()),
    'Dialog_UpdateYesNo': (0x80026B28, (32,)), 'Dialog_DrawYesNo': (0x80026D94, ()),
    'Sfx_Play': (0x8002D230, (32, 32, 32, 32)), 'Font_TextWidth': (0x8001FD40, (32, 32)),
    'Font_DrawText': (0x8001F970, (32,) * 9), 'Xa_ApplyTrackVolume': (0x80035BE0, (32,)),
    'SsSetMono': (0x8003F25C, ()), 'SsSetStereo': (0x8003F26C, ()),
    'Options_FadeOut': (0x8009636C, ()), 'Options_FadeDone': (0x8009638C, ()),
    'Options_DrawBackground': (0x80095C6C, (32,)), 'Options_DrawFrame': (0x800963D0, ())}
LOAD_PHASES = [*range(10), 5, 5, 5, 99, 100, 101]
SAVE_PHASES = [*range(13), 4, 6, 8, 8, 8, *range(20, 25), 30, 30, 99, 100, 101]


def state(rng, phases):
    st = _menu.menu_state(rng, phases)
    if rng.random() < 0.3:                                # the loaded save says mono
        st['mem'].append((0x8004F660, 1, 1))
    rets = st['rets']
    rets['Dialog_UpdateYesNo'] = rets.pop('MsgBox_YesNo')
    rets['MemCard_LoadRetry'] = [rng.choice([0, 0, 1, 0xFFFFFFFF])]
    return st


UNITS = [
    dict(name='MemCard_LoadScreen', entry=0x80025844, source=SCREENS, ret=0, stubs=STUBS,
         state=lambda rng: state(rng, LOAD_PHASES)),
    dict(name='MemCard_SaveScreen', entry=0x80026038, source=SCREENS, ret=0, stubs=STUBS,
         state=lambda rng: state(rng, SAVE_PHASES)),
]
