"""Freestanding PS1 function compiler. Only reviewed ordinary o32 entries link.

Whole readable translation units compile; --gc-sections retains the explicit
allowlist only. Jump-entry fragments and analysis placeholders are never bound.
"""
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess

ROOT = Path(__file__).resolve().parents[1]
READABLE = ROOT / 'decomp/character_select/readable'
OPTIONS_READABLE = ROOT / 'decomp/options/readable'
BAG1_CAMERA_READABLE = ROOT / 'decomp/bag1_camera/readable'
FLOW_BUILD = ROOT / 'decomp/game_flow/c_build'
PROTOTYPES = ROOT / 'decomp/character_select/c_build/function_prototypes.h'
WORK = ROOT / 'BAG2_build/generated/c_source/functions'
# This on-disc padding follows all relocation thunks and precedes the tables.
# It is loaded with entry 40 before these character-select helpers execute.
CAVE = 0x800A2600
BUDGET = 0x200
FUNCTIONS = {
    'IconGroup_SetPosition': 0x80092218,
    'IconGrid_ClearCursorBits': 0x800920E0,
    'Cursor_MarkIcon': 0x80092084,
    'Motion_AccelToward': 0x80095FC0,
    'Motion_EaseToward': 0x8009602C,
    'Motion_DecayVelocity': 0x8009606C,
}
# Whole original function ranges, exclusive of the following routine/data.
# New code must fit these slots; unused tail bytes become NOPs.
IN_PLACE = {
    'CE_DebugSelect_Update': (0x800A8C00, 0x300),   # since 2026-11-19 VERSUS CPU (versus_cpu.c; the name is the slot's region key)
    'CE_DebugGameFlowInit': (0x8002DAD0, 0x40),
    'CE_EndingViewerDispatch': (0x8002ED4C, 0x40),
    'GameFlow_FinishMatch': (0x80096A94, 0x370),
    'CE_DebugScene_LoadStep': (0x8002D8D8, 0x6C),
    # Added stages read their own track's volume byte (decomp/game_flow/c_build/xa_volume.c).
    'Xa_ApplyTrackVolume': (0x80035BE0, 0x68),
    'Portrait_Upload': (0x80092100, 0xB8),
    'CharacterCursor_Init': (0x80092228, 0x4C),
    'IconGrid_Initialize': (0x80092274, 0x440),
    'CharacterSelect_LoadUnlocks': (0x800926B4, 0x168),
    'SelectMusic_Start': (0x80092928, 0x60),
    'Profile_FormatText': (0x80093D90, 0x220),
    'FormatDecimal': (0x80094774, 0x144),
    'IconGrid_DrawCursor': (0x80092A94, 0x41C),
    'NameLabel_Draw': (0x800932B0, 0x360),
    'Profile_Draw': (0x80093FB0, 0x7C4),
    'Heading_Draw': (0x800948B8, 0x170),
    'CommandModeLabel_Draw': (0x80094BEC, 0x28C),
    'PolyFT4_DrawRect': (0x80095830, 0x188),
    'Tile_Draw': (0x800959B8, 0x16C),
    'LineG2_Draw': (0x80095E24, 0x19C),
    # Ordinary 1P select path (2026-11-04): whole original routines.
    'CharacterSelect_Update': (0x8008F9B0, 0x1F8),
    'ScreenFade_UpdateExit': (0x8008FBA8, 0x13C),
    'SelectState_Setup': (0x8008FCE4, 0x20),
    'SelectState_Choosing': (0x800900D4, 0x284),
    # The stage select's three states (2026-12-04): Dance View draws its dancer there too.
    'SelectState_IconsFlyOut': (0x80090500, 0x170),
    'SelectState_EnterStageSelect': (0x80090670, 0x30),   # retail, unchanged: the fly-out's callee in the same unit
    'SelectState_StageSelect': (0x800906A0, 0x1D4),
    'SelectState_IconsReturn': (0x800908D0, 0x264),
    'SelectState_BeginExit': (0x80090B34, 0x1C),
    'CharacterSelect_TryCommit': (0x800917EC, 0x1AC),
    'CommandMode_Input': (0x80091A2C, 0x220),
    'CharacterCursor_Input': (0x80091C4C, 0x438),
    'SelectCursors_Setup': (0x8008FD04, 0x3D0),
    'Challenger_Begin': (0x80090D1C, 0x150),
    'SelectState_Challenger': (0x80090E6C, 0x1F0),
    'IconGrid_Draw': (0x80092988, 0x10C),
    'PlayerPanel_Draw': (0x80092EB0, 0x400),
    'PlayerTag_Draw': (0x80094A28, 0xF8),
    'PanelBackground_Draw': (0x80094B20, 0xCC),
    'PlayerPanel_DrawChoosing': (0x80094E78, 0x1F8),
    'PlayerPanel_DrawCommandMode': (0x80095070, 0x20C),
    'PlayerPanel_DrawDecided': (0x8009527C, 0x1B8),
    'Sprite_DrawWaveStrips': (0x80095434, 0x220),
    'CharacterSelect_Init': (0x8008F76C, 0x244),
    'SelectAssets_Load': (0x8009281C, 0x10C),
    'CE_Select_LoadIconsAndDescriptors': (0x800A2000, 0xA4),
    'CE_IconGrid_InitWrapper': (0x800A20A4, 0x78),
    'Options_PopupAnimateOpen': (0x800951E8, 0xF4),
    'Options_TransitionUpdate': (0x80096254, 0x118),
    'Options_TransitionStart': (0x8009636C, 0x20),
    'Options_TransitionAtPeak': (0x8009638C, 0x44),
    # Title menu (title substate 2) + the NEW CE 1 PLAYER MODE box (2026-11-27, decomp/options/readable/title_menu.c).
    'Title_MenuUpdate': (0x8009996C, 0x1348),
    # BAG1's camera dancer offset in Frida's and Hamm's camera blocks (decomp/bag1_camera/readable/
    # dancer_offset_studio.c, 2026-12-03): the dead mode-3 slot of each block, base + 80017EE8 - 80016EA8, 0x3C8 bytes
    # (tools/bag1_camera.py OFFSET_AT..OFFSET_END). The generated stages compile the same C in tools/bag1_camera.py.
    'Bag1CameraFrida_DancerOffset': (0x801DC718, 0x3C8),
    'Bag1CameraHamm_DancerOffset': (0x801DD1F8, 0x3C8),
    # Hamm's copy of the BAG1 framing scale (decomp/bag1_camera/readable/actor_scale_studio.c, 2026-12-03):
    # tools/bag1_stage_presentation.py SCALE, its 0x1C0-byte slot.
    'Bag1CameraHamm_ApplyActorScale': (0x801DB4F0, 0x1C0),
}
# In-place slots whose last bytes are CE state, not code: zero on disc (the importer's NOP padding), so they start at
# zero on every overlay load. The code must end before them.
IN_PLACE_STATE_TAIL = {'Title_MenuUpdate': 0x10}
OPTIONS_FUNCTIONS = {name for name in IN_PLACE if name.startswith('Options_')} | {'Title_MenuUpdate'}

# These two copies of the shared camera are linked inside the Frida stage overlay.
BAG1_CAMERA_RELOCATIONS = {
    'Bag1Camera_Update': (0x801DEA48, 0x801DF000, 0x800, 'C_Bag1CameraUpdateCode'),
    'Bag1Camera_Pose': (0x801DE9DC, 0x801DF800, 0x800, 'C_Bag1CameraPoseCode'),
}

# An existing applied.json still names the same four guarded ranges using these
# legacy keys. New plans and imports record the universal names.
LEGACY_RECEIPT_REGIONS = {
    'FridaCamera_Update': 'Bag1Camera_Update',
    'FridaCamera_Angle': 'Bag1Camera_Pose',
    'C_FridaCameraCode': 'C_Bag1CameraUpdateCode',
    'C_FridaAngleCode': 'C_Bag1CameraPoseCode',
}

# Replace the complete preview function, bypassing the old jump-entry fragment.
# This second reservation is zero padding between loader code and table thunks.
RELOCATED = {
    'Selection_ApplyMirrorCostume': (0x80091998, 0x800A8F00, 0x100, 'C_SelectMirrorCode'),
    'SelectState_ExitFade': (0x80090B50, 0x800A1900, 0x700, 'C_SelectExitCode'),
    'StagePreview_Upload': (0x800921B8, 0x800A2200, 0x200, 'C_StagePreviewCode'),
    **BAG1_CAMERA_RELOCATIONS,
}
LOCAL_FUNCTIONS = {'debug_vs_load': 'CE_DebugScene_LoadStep', 'link_for': 'Profile_Draw','alloc_sprt': 'IconGrid_DrawCursor',
                   'panels_alloc_sprt': 'Profile_Draw', 'link_blend_mode': 'Tile_Draw', 'Bag1Stage_ReadyGoDraw': 'Bag1Camera_Update',
                   'Bag1Stage_ApplyFraming': 'Bag1Camera_Update',
                   'Bag1Stage_StartNeutral': 'Bag1Camera_Update',
                   'Bag1Stage_ApplyActorScale': 'Bag1Camera_Pose',
                   'Bag1Stage_IntroPose': 'Bag1Camera_Pose',    # Update's 0x800 is full
                   'Bag1Camera_Restart': 'Bag1Camera_Pose',     # Update's 0x800 is full
                   'Bag1Camera_Event': 'Bag1Camera_Pose',
                   'Bag1Camera_DirectCE': 'Bag1Camera_Pose',   # 2026-11-27: the shared Fever centre (bag1_fever_centre.h)
                   'Bag1Camera_SoloSpan': 'Bag1Camera_Pose',   # 2026-11-27: BAG1's solo span (camera.c)
                   'Bag1Camera_SideRecords': 'Bag1Camera_Update',   # 2026-11-27: BAG1's per-side record bits
                   # CE character pool / random rivals (select_pool.c), in the select exit code's padding.
                   **{n: 'SelectState_ExitFade' for n in ('CE_Pool_SelectUpdate', 'rivals_refill', 'pool_pair_members')},
                     'pool_load': 'StagePreview_Upload', 'pool_block': 'StagePreview_Upload', 'pool_store': 'IconGrid_Initialize',
                     'pool_without_clones': 'Profile_Draw', 'rivals_seed': 'Profile_Draw',
                     # Equal-chance clone rule (2026-10-30), in the debug select's padding (resident at select).
                     'rivals_slots': 'CE_DebugSelect_Update',
                     # VERSUS CPU (versus_cpu.c, 2026-11-19): the CPU LEVEL bytes' address helper.
                     'cpu_override': 'CE_DebugSelect_Update',
                     'rand_below': 'LineG2_Draw', 'bit_count': 'LineG2_Draw',
                     # Final-fight Robo-Z entries (2026-11-17): the select exit code's padding is full. In a Character
                     # Select slot's tail since 2026-11-19 (the debug select's slot holds the VERSUS CPU routine now).
                     'rivals_final': 'IconGrid_Initialize',
                     # SECOND GROOVE's retail grid (select_extension.c, 2026-12-02): placed in any gap (the wrapper's
                     # own slot is full).
                     'second_groove_grid': 'CE_IconGrid_InitWrapper',
                     # CE select variant package hooks (select_variants.h, 2026-11-01).
                     'variants_frame': 'Profile_FormatText', 'variants_label': 'CommandModeLabel_Draw',
                  # 1P select path (2026-11-04): NEW CE C identity chain in the cursor input's spare bytes.
                  'select_commit_identity': 'CharacterCursor_Input', 'command_mode_step': 'CommandMode_Input',
                  'select_stage_for_marker': 'CommandMode_Input', 'choosing_input_pass': 'SelectCursors_Setup',
                  'select_store_choices': 'CharacterSelect_TryCommit', 'ot_link_pair': 'Sprite_DrawWaveStrips',
                  # Title menu helpers (title_menu.c, 2026-11-27): in the menu's own slot.
                  **{n: 'Title_MenuUpdate' for n in ('tm_alloc_prim', 'tm_link', 'tm_sprite', 'tm_record_sprite',
                      'tm_flat_quad', 'tm_cursor_step', 'tm_cursor_dir', 'tm_title_choose', 'tm_mode_upload',
                      'tm_mode_open', 'tm_mode_step', 'tm_mode_input', 'tm_dark_row', 'tm_mode_draw')}}
# Static functions entered through a data pointer: name -> (component, pointer address).
POINTER_HOOKS = {'CE_Pool_SelectUpdate': ('Main Executable', 0x8004F7AC)}   # state 13 table entry
HOOK_ADDRESSES = {}
# Explicit addresses checked against linked reconstruction and preserved Studio
# mappings. No fragment/interior-entry symbol can resolve implicitly.
# CE function entries that are exported Studio edits rather than baseline bytes, bound by compiled
# C as ordinary o32 callees. Each pins the exact current 16 entry bytes; any other change stops.
PINNED_BINDING_ENTRIES = {
    # Port asset chain head (CE Select Assets and Hooks; BAG2CE_NativeLabel import, 2026-10-25).
    'CE_BurgerDog_SetupNativeLabel': 'e8ffbd271000bfaf0a80083c202d0825',
    # Select loader tail in Main (frida_runtime.s load_stage_ui, Studio edits): load row 43, j 800A8A00.
    'Native_CE_LoadStagePickerThenMusic': 'e8ffbd271000bfaf2b0004240b80053c',
}


def marker_bindings(headers):
    """Globals declared `extern T name...; /* @0xADDR */` in the C headers, as 'global' bindings."""
    import re
    out = {}
    for header in headers:
        for m in re.finditer(r'^extern [^;]*?\b(\w+)(?:\[[^\]]*\])*;\s*/\* @0x([0-9A-Fa-f]{8}) \*/',
                             header.read_text(encoding='utf-8'), re.M):
            name, address = m.group(1), int(m.group(2), 16)
            if out.get(name, (None, address))[1] != address:
                raise ValueError(f'{name} has two addresses in the C headers')
            out[name] = ('Main Executable', address, 1, 'global')
    return out


BINDINGS = {
    'MirrorGroupByObject': ('Character Select', 0x80096AA8, 72, 'data'),
    'CE_DebugMode': ('Main Executable', 0x8002ED48, 1, 'data'),
    # NEW CE 2026-11-28: the resident bytes 8002ED48.. as one array, so CE_DebugScene_LoadStep reads the debug marker
    # [0] and g_OnePlayerMode [2] (title MODE box, decomp/options/readable/title_menu.c; 1 = FIRST GROOVE) off one lui.
    'CE_ResidentFlags': ('Main Executable', 0x8002ED48, 3, 'data'),
    'GameFlow_Init': ('Game Flow', 0x800972BC, 16, 'function'),
    'Scene_LoadStep': ('Main Executable', 0x80033324, 16, 'function'),
    # SOUNDTRACK stage clear (soundtrack_pick.SONG_STAGE_CLEAR), called by GameFlow_FinishMatch (2026-11-28: bound, -8 B)
    'Song_StageClear': ('Main Executable', 0x8004BF60, 16, 'function'),
    'Frame_EndCleanup': ('Main Executable', 0x8002C9CC, 16, 'function'),
    'Sfx_StopAll': ('Main Executable', 0x8002CF88, 16, 'function'),
    'Match_ReplayReset': ('Main Executable', 0x80031E70, 16, 'function'),
    'Match_StopAudio': ('Game Flow', 0x80096A58, 16, 'function'),
    'Campaign_RecordClearUnlocks': ('Game Flow', 0x800968CC, 16, 'function'),
    'Xa_RequestFade': ('Main Executable', 0x80035A80, 16, 'function'),
    'MemCard_ProbeRetry': ('Main Executable', 0x80023D90, 16, 'function'),
    'MemCard_SaveRetry': ('Main Executable', 0x80023E3C, 16, 'function'),
    'Bag1Camera_Decode': ('Frida - Stage', 0x801DB6D8, 16, 'function'),
    'Bag1Camera_Direct': ('Frida - Stage', 0x801DCDCC, 16, 'function'),
    'Camera_LookAt': ('Main Executable', 0x80017998, 16, 'function'),
    'Camera_BuildMatrix': ('Main Executable', 0x80017A50, 16, 'function'),
    'rand': ('Main Executable', 0x8004B5DC, 16, 'function'),
    'Sfx_Play': ('Main Executable', 0x8002D230, 16, 'function'),
    'Actor_GetAnimStatus': ('Main Executable', 0x80027A80, 16, 'function'),
    'LoopSfx_FadeUp': ('Game Flow', 0x800977B4, 16, 'function'),
    'LoopSfx_FadeDown': ('Game Flow', 0x800977F4, 16, 'function'),
    'Hud_DrawBanner_80092A10': ('Game Flow', 0x80092A10, 16, 'function'),
    'Hud_DrawBanner_80092B28': ('Game Flow', 0x80092B28, 16, 'function'),
    'Hud_DrawStageNumber': ('Game Flow', 0x80092C44, 16, 'function'),
    'Options_DrawPopupFrame': ('CE Options Menus', 0x800A0A00, 16, 'function'),
    'Options_DrawBlendRect': ('Title and Options', 0x80097CEC, 16, 'function'),
    'LoadImage': ('Main Executable', 0x80048234, 16, 'function'),
    'LoadImage2': ('Main Executable', 0x8004A6A4, 16, 'function'),
    'strncpy': ('Main Executable', 0x8004B58C, 16, 'function'),
    'strlen': ('Main Executable', 0x8004B59C, 16, 'function'),
    'Xa_Stop': ('Main Executable', 0x800356F8, 16, 'function'),
    'Xa_Update': ('Main Executable', 0x80035AA8, 16, 'function'),
    'Xa_SeekFile': ('Main Executable', 0x80035930, 16, 'function'),
    'Xa_ApplyTrackVolume': ('Main Executable', 0x80035BE0, 16, 'function'),
    'Xa_ApplyCdMixVolume': ('Main Executable', 0x800359A0, 16, 'function'),
    'Xa_Play': ('Main Executable', 0x80035760, 16, 'function'),
    'Select_PortraitSprites': ('Select Extension', 0x800A2900, 24 * 48, 'data'),
    'Select_Profiles': ('Select Extension', 0x800A3000, 24 * 12, 'data'),
    'Select_Grid_ObjectIDs': ('Select Extension', 0x800A2800, 56, 'data'),
    's_MALE': ('Character Select', 0x8008F744, 5, 'data'),
    's_FEMALE': ('Character Select', 0x8008F74C, 7, 'data'),
    's_BLANK': ('Character Select', 0x8008F6C8, 2, 'data'),
    'StagePreviewSprites': ('Character Select', 0x800964F0, 13 * 48, 'data'),
    'SetPolyFT4': ('Main Executable', 0x8004AE6C, 16, 'function'),
    'SetSprt': ('Main Executable', 0x8004AECC, 16, 'function'),
    'SetTile': ('Main Executable', 0x8004AEEC, 16, 'function'),
    'SetLineG2': ('Main Executable', 0x8004AF2C, 16, 'function'),
    'SetSemiTrans': ('Main Executable', 0x8004AD9C, 16, 'function'),
    'SetDrawTPage': ('Main Executable', 0x8004AF6C, 16, 'function'),
    'Font_DrawText': ('Main Executable', 0x8001F970, 16, 'function'),
    'Font_TextWidth': ('Main Executable', 0x8001FD40, 16, 'function'),
    'SelectUiSprites': ('Character Select', 0x80096820, 11 * 48, 'data'),
    'LabelSheets': ('Character Select', 0x80096760, 4 * 48, 'data'),
    'Select_NameLabels': ('Select Extension', 0x800A2F00, 24 * 8, 'data'),
    's_AGE': ('Character Select', 0x8008F754, 4, 'data'),
    's_HGT': ('Character Select', 0x8008F758, 4, 'data'),
    's_WGT': ('Character Select', 0x8008F75C, 4, 'data'),
    's_B': ('Character Select', 0x8008F760, 4, 'data'),
    's_W': ('Character Select', 0x8008F764, 4, 'data'),
    's_H': ('Character Select', 0x8008F768, 4, 'data'),
    # 1P select path (2026-11-04)
    'CursorDirectionMasks': ('Character Select', 0x80096AF0, 16, 'data'),
    'SelectStateHandlers': ('Character Select', 0x80096A78, 28, 'data'),
    'Stage_RingSlotById': ('Character Select', 0x80096118, 17, 'data'),
    'IconGroup_OriginX_1P': ('Character Select', 0x800960BC, 8, 'data'),
    'IconGroup_OriginX_VS': ('Character Select', 0x800960C4, 4, 'data'),
    'PanelSlot_X_BySide': ('Character Select', 0x800960C8, 8, 'data'),
    'Select_PanelColors': ('Select Extension', 0x800A2E80, 96, 'data'),
    'Retail_PortraitSprites': ('Character Select', 0x80096160, 19 * 48, 'data'),
    'PortraitWaveOffsets': ('Character Select', 0x80096DB4, 32, 'data'),
    'CharacterSelect_InitArgs': ('Character Select', 0x8008F6CC, 8, 'data'),
    'Select_Icon_UV': ('Select Extension', 0x800A2840, 96, 'data'),
    'LabelSheets': ('Character Select', 0x80096760, 4 * 48, 'data'),
    'memset': ('Main Executable', 0x8004B5CC, 16, 'function'),
    'Archive_LoadEntry': ('Main Executable', 0x8001F6C0, 16, 'function'),
    'IsBpeMagic': ('Main Executable', 0x8001F89C, 16, 'function'),
    'Archive_GetChild': ('Main Executable', 0x8001F8CC, 16, 'function'),
    'Bpe_Decompress': ('Main Executable', 0x80035DC4, 16, 'function'),
    'TimTable_DecompressUpload': ('Main Executable', 0x800302CC, 16, 'function'),
    'TimTable_Resolve': ('Main Executable', 0x80030310, 16, 'function'),
    'Sound_OpenBankGroup': ('Main Executable', 0x8002CDF4, 16, 'function'),
    'Sound_SetReverb': ('Main Executable', 0x8002D494, 16, 'function'),
    # Port asset chain head (port-generated CE code; see ce_external_hooks.c). Its entry words are
    # exported Studio edits, pinned exactly in PINNED_BINDING_ENTRIES.
    'CE_BurgerDog_SetupNativeLabel': ('CE Select Assets and Hooks', 0x800A8A00, 16, 'function'),
    'Frame_Begin': ('Main Executable', 0x8002C7F0, 16, 'function'),
    'Frame_ResetGraphics': ('Main Executable', 0x8002CA20, 16, 'function'),
    'Sound_UpdateVoiceSlots': ('Main Executable', 0x8002CFCC, 16, 'function'),
    'Sound_SetMixLevel': ('Main Executable', 0x8002D574, 16, 'function'),
    'Sound_CloseBanksFrom': ('Main Executable', 0x8002CE88, 16, 'function'),
    # Title menu (title_menu.c, 2026-11-27)
    'SetPolyF4': ('Main Executable', 0x8004AE4C, 16, 'function'),
    'Campaign_InitNewRun': ('Main Executable', 0x8001FE24, 16, 'function'),
    'Title_InitOtherModes': ('Main Executable', 0x8001FEF4, 16, 'function'),
    'Title_DrawMirroredQuad': ('Title and Options', 0x8009ACB4, 16, 'function'),
    'Title_DrawLogoWobble': ('Title and Options', 0x8009AE4C, 16, 'function'),
    # FIRST GROOVE's BAG1 VS screen (2026-11-28): Game Flow Extension entry GFX_E_FG_VS (gfx_layout.h), j Fg_VsStep
    # The extension is not a Studio component on this branch (nothing to pin): bound as an unpinned symbol; its own
    # build (tools/game_flow_extension.py map-workspace) places `j Fg_VsStep` at this entry.
    'Fg_VsStep': ('Main Executable', 0x801FA048, 8, 'global'),
}
for _name, _binding in marker_bindings([ROOT / 'decomp/game_flow/readable/game_flow_globals.h',
                                        ROOT / 'decomp/game_flow/readable/bag2_game_flow_externals.h',
                                        READABLE / 'bag2_select_externals.h',
                                        OPTIONS_READABLE / 'title_menu.h']).items():
    BINDINGS.setdefault(_name, _binding)


# Original select routines stay callable at their unchanged entries. Enabled C reaches every
# routine that is not itself enabled as Native_<name> (an explicit, guarded entry binding), never
# through the diagnostic reconstruction compiled beside it. Names/entries: the select annotations.
SELECT_ANNOTATIONS = ROOT / 'decomp/character_select/annotations.json'
# Studio byte edits inside an original routine that a C replacement adopts. Each word pins BOTH
# the preserved baseline value and the exported edited value; nothing else is accepted.
ADOPTED_EDITS = ROOT / 'decomp/character_select/c_build/adopted_studio_edits.json'


# CE routines outside both select programs that have a diagnostic body in readable/external and stay
# machine code; compiled callers bind their entries like the select routines'.
EXTERNAL_ENTRIES = {
    # Select loader tail; tools/roster.py retargets its j at 8002D9D4 at relink (Roster_SelectOpen).
    'CE_LoadStagePickerThenMusic': ('Main Executable', 0x8002D9B4),
}


def select_entries():
    data = json.loads(SELECT_ANNOTATIONS.read_text(encoding='utf-8'))
    entries = {f['name']: (sec['component'], int(f['entry'], 16)) for sec in data['sections']
               if sec['component'] in ('Character Select', 'Select Extension') for f in sec['functions']}
    return {**entries, **EXTERNAL_ENTRIES}


def defined_functions(text):
    import re
    return {m.group(1) for m in re.finditer(r'^(?:[A-Za-z_][\w \t\*]*?[\s\*])?(\w+)\s*\([^;{}()]*\)\s*\{', text, re.M)}


def native_aliases(source, defined_by_unit):
    """-D flags binding every non-enabled select routine defined elsewhere to its original entry."""
    enabled = set(FUNCTIONS) | set(IN_PLACE) | set(RELOCATED) | set(LOCAL_FUNCTIONS)
    own = defined_by_unit.get(source.name, set())
    every = set().union(*defined_by_unit.values()) if defined_by_unit else set()
    flags = []
    for name, (component, entry) in sorted(select_entries().items()):
        if name in enabled or name in own or name not in every:
            continue
        BINDINGS.setdefault('Native_' + name, (component, entry, 16, 'function'))
        flags.append(f'-D{name}=Native_{name}')
    return flags


def adopted_edits():
    return json.loads(ADOPTED_EDITS.read_text(encoding='utf-8')) if ADOPTED_EDITS.exists() else {}


# Character Select bodies keep their original entry addresses. A body larger than its own slot
# (and the overlay's private helpers) is placed in spare bytes of another compiled Character
# Select slot; its original entry then holds `j body; nop` (an 8-byte entry thunk), which keeps
# every original caller, state-table pointer and CE jump valid. Placement is first-fit
# decreasing over the slots in address order, computed from the compiled section sizes before
# linking, and recorded in the receipt (toolchain.placement). Only these helpers are packed:
# Select Extension is loaded at every CharacterSelect_Init and stays resident with the overlay.
POOLED_COMPONENTS = ('Character Select', 'Select Extension')
PLACEMENT = {}          # name -> section label ('.fn.<slot owner>'), filled by plan_placement()
SPILLED = set()         # IN_PLACE names whose body moved; their entry slot starts with a thunk


def in_place_component(name):
    return ('Frida - Stage' if name.startswith('Bag1CameraFrida_') else
            'Hamm - Stage' if name.startswith('Bag1CameraHamm_') else
            'CE Select Assets and Hooks' if name == 'CE_DebugSelect_Update' else
            'Main Executable' if name in ('CE_DebugScene_LoadStep', 'CE_EndingViewerDispatch', 'CE_DebugGameFlowInit', 'Xa_ApplyTrackVolume') else
            'Select Extension' if name in ('CE_Select_LoadIconsAndDescriptors', 'CE_IconGrid_InitWrapper') else
            'Game Flow' if name == 'GameFlow_FinishMatch' else
            'Title and Options' if name in OPTIONS_FUNCTIONS else 'Character Select')


def section_sizes(objdump, objects):
    """Sizes of every .text.<name> input section (the final sizes: MIPS links without relaxation)."""
    import re
    sizes = {}
    for obj in objects:
        listing = subprocess.check_output([str(objdump), '-h', str(obj)], text=True)
        for m in re.finditer(r'^\s*\d+\s+\.text\.(\w+)\s+([0-9a-f]+)\s', listing, re.M):
            sizes.setdefault(m.group(1), []).append(int(m.group(2), 16))
    return sizes


def _exact_placement(order, slots, used, budget=2000000):
    """A slot name for each (size, name) in `order` (largest first) so no slot passes its capacity, or None.
    Depth-first over the slots, skipping slots with the same spare room as one already tried for this body, and
    remembering (body index, sorted spare rooms) states that failed."""
    names = [n for _, n in slots]
    spare = [IN_PLACE[n][1] - used[n] for n in names]
    out, failed, steps = [None] * len(order), set(), [0]

    def visit(i):
        steps[0] += 1
        if steps[0] > budget:
            return False
        if i == len(order):
            return True
        key = (i, tuple(sorted(spare)))
        if key in failed:
            return False
        size, seen = order[i][0], set()
        for k in sorted(range(len(spare)), key=lambda k: spare[k]):
            if spare[k] < size or spare[k] in seen:
                continue
            seen.add(spare[k]); spare[k] -= size; out[i] = names[k]
            if visit(i + 1):
                return True
            spare[k] += size
        failed.add(key)
        return False
    return list(out) if visit(0) else None


def plan_placement(sizes):
    """Fill PLACEMENT/SPILLED: pooled helpers and oversized Character Select bodies -> slot spare."""
    PLACEMENT.clear(); SPILLED.clear()
    def size_of(name):
        found = sizes.get(name, [])
        if len(found) != 1:
            raise ValueError(f'Expected exactly one compiled body for {name}, found {len(found)}')
        return found[0]
    slots = sorted((a, n) for n, (a, _) in IN_PLACE.items() if in_place_component(n) in POOLED_COMPONENTS)
    used, items = {}, []
    for a, n in slots:
        body = size_of(n)
        if body > IN_PLACE[n][1]:
            if IN_PLACE[n][1] < 8:
                raise ValueError(f'{n} exceeds its {IN_PLACE[n][1]}-byte slot, too small for an entry thunk')
            SPILLED.add(n); used[n] = 8; items.append((body, n))
        else:
            used[n] = body
    for local, owner in LOCAL_FUNCTIONS.items():
        if owner in IN_PLACE and in_place_component(owner) in POOLED_COMPONENTS:
            items.append((size_of(local), local))
    order = sorted(items, key=lambda x: (-x[0], x[1]))
    base_used = dict(used)
    for size, name in order:
        for a, n in slots:
            if used[n] + size <= IN_PLACE[n][1]:
                PLACEMENT[name] = '.fn.' + n; used[n] += size
                break
        else:
            # 2026-12-02: first fit by size found no slot (the pool's spare room is split into small gaps). An exact
            # search over every slot for every body, largest first, with failed states remembered. Only reached when
            # first fit fails, so a tree that fitted before keeps its placement byte for byte.
            found = _exact_placement(order, slots, base_used)
            if found is None:
                spare = {n: IN_PLACE[n][1] - used[n] for _, n in slots}
                raise ValueError(f'No spare select slot fits {name} ({size} bytes); spare {spare}; '
                                 f'sizes {dict((n, sizes.get(n)) for _, n in slots)}')
            PLACEMENT.clear()
            used = dict(base_used)
            for (size2, name2), n in zip(order, found):
                PLACEMENT[name2] = '.fn.' + n; used[n] += size2
            break
    return dict(placed=dict(sorted(PLACEMENT.items())), spilled=sorted(SPILLED),
                spare={n: IN_PLACE[n][1] - used[n] for _, n in slots})


def section_component(label):
    if label == '.text':
        return 'Select Extension'
    name = label.split('.', 2)[2]
    if label.startswith('.code.'):
        return ('Frida - Stage' if name in BAG1_CAMERA_RELOCATIONS else
                'CE Select Assets and Hooks' if name == 'Selection_ApplyMirrorCostume' else 'Select Extension')
    return in_place_component(name)


def allocation_specs():
    return {'.text': (CAVE, BUDGET), **{'.fn.' + n: v for n, v in IN_PLACE.items()},
            **{'.code.' + n: (v[1], v[2]) for n,v in RELOCATED.items()}}


# The select variant package is NEW CE C built by its own generator (tools/select_variants.py,
# appended to archive row 212); only its header, included by the two enabled hooks, is an input here.
# The SOUNDTRACK package and preloader (select_soundtrack/, NEW CE 2026-11-18) are built by tools/select_soundtrack.py
# the same way; only select_soundtrack.h (included by select_variants.c and select_panels.c) is an input.
def readable_sources():
    packages = (READABLE / 'select_variants', READABLE / 'select_soundtrack')   # READABLE is read at call time
    return [p for p in sorted(READABLE.rglob('*.c')) if not any(d in p.parents for d in packages)]


def inputs():
    return [Path(__file__), BAG1_CAMERA_READABLE / 'bag1_presentation.h', BAG1_CAMERA_READABLE / 'bag1_camera_pose.h',
            ROOT / 'decomp/ports/bag1_fever_centre.h', PROTOTYPES, READABLE / 'bag2_select_externals.h',
            READABLE / 'select_variants/select_variants.h', READABLE / 'select_soundtrack/select_soundtrack.h',
            *readable_sources(), *sorted(OPTIONS_READABLE.glob('*.c')), *sorted(BAG1_CAMERA_READABLE.glob('*.c')), *sorted(FLOW_BUILD.glob('*.c')),
            OPTIONS_READABLE / 'options.h',
            ROOT / 'decomp/game_flow/readable/bag2_game_flow_types.h',
            ROOT / 'decomp/game_flow/readable/game_flow_globals.h',
            ROOT / 'decomp/game_flow/readable/bag2_game_flow_externals.h']


def toolchain():
    directory = Path(os.environ.get('BAG2_MIPS_BIN',
        ROOT / 'tools/toolchains/psn00bsdk-0.24/bin'))
    result = {name: directory / ('mipsel-none-elf-' + name + '.exe')
              for name in ('gcc', 'ld', 'objdump')}
    if not all(p.is_file() for p in result.values()):
        raise ValueError('PS1 compiler missing. See docs/C_SOURCE_WORKFLOW.md; set BAG2_MIPS_BIN if needed.')
    return result


def linked_image(data):
    """Validate final ELF, accepting only bounded MIPS-I executable text."""
    if len(data) < 52 or data[:7] != b'\x7fELF\x01\x01\x01':
        raise ValueError('Expected ELF32 little-endian MIPS executable')
    kind, machine = struct.unpack_from('<HH', data, 16)
    flags = struct.unpack_from('<I', data, 36)[0]
    if (kind, machine) != (2, 8) or flags & ~0x1001 or flags & 0xF000 != 0x1000:
        raise ValueError('Expected static MIPS-I o32 output, without PIC/CPIC')
    at = struct.unpack_from('<I', data, 32)[0]
    stride, count, names = struct.unpack_from('<HHH', data, 46)
    if stride != 40 or not count or names >= count or at + count * 40 > len(data):
        raise ValueError('Invalid ELF section table')
    sections = [struct.unpack_from('<10I', data, at + i * 40) for i in range(count)]

    def body(s):
        if s[4] + s[5] > len(data):
            raise ValueError('ELF section exceeds file')
        return data[s[4]:s[4] + s[5]]

    def string(strings, offset):
        end = strings.find(b'\0', offset)
        if offset >= len(strings) or end < 0:
            raise ValueError('Invalid ELF string')
        return strings[offset:end].decode('ascii')

    labels = body(sections[names])
    HOOK_ADDRESSES.clear()
    payloads = {}
    allocated = {}
    specs = allocation_specs()
    for i, s in enumerate(sections):
        label = string(labels, s[0])
        if s[1] in (4, 9) and s[5]:
            raise ValueError('Unresolved relocations in linked code')
        if s[2] & 2 and s[5]:
            if (label not in specs or label in payloads or s[1] != 1 or s[2] != 6
                    or s[3] != specs[label][0] or s[5] > specs[label][1] or s[5] % 4):
                raise ValueError('Unexpected allocation or function code exceeds reserved placement')
            payloads[label] = body(s).ljust(specs[label][1], b'\0')
            allocated[i] = (label, s[3], s[3] + s[5])
    if set(payloads) != set(specs):
        raise ValueError('Missing/alignment-invalid MIPS text')
    # ld runs with --no-check-sections because overlays share RAM (Title and Options and
    # Character Select both have compiled code at 8009xxxx, never resident together). Code of
    # one component must still never overlap: check every pair within each component.
    spans = sorted((section_component(label), lo, hi, label) for label, lo, hi in allocated.values())
    for (c1, lo1, hi1, l1), (c2, lo2, hi2, l2) in zip(spans, spans[1:]):
        if c1 == c2 and lo2 < hi1:
            raise ValueError(f'Overlapping compiled sections in {c1}: {l1}, {l2}')
    symbols = {}
    used_bindings = {}
    for s in sections:
        if s[1] != 2:
            continue
        if s[9] != 16 or s[5] % 16 or s[6] >= count:
            raise ValueError('Invalid ELF symbol table')
        strings = body(sections[s[6]])
        for offset in range(0, s[5], 16):
            name_at, value, size, info, _, index = struct.unpack_from('<IIIBBH', body(s), offset)
            if not name_at:
                continue
            name = string(strings, name_at)
            if index == 0:
                raise ValueError('Undefined linked symbol: ' + name)
            if index == 0xFFF1 and name in BINDINGS and info >> 4:
                if value != BINDINGS[name][1]:
                    raise ValueError('Incorrect absolute binding: ' + name)
                used_bindings[name] = value
                continue
            if info & 15 == 2:
                owner = LOCAL_FUNCTIONS.get(name, name)
                section = PLACEMENT.get(name) or (
                    '.text' if owner in FUNCTIONS else ('.code.' if owner in RELOCATED else '.fn.') + owner)
                if (index not in allocated or allocated[index][0] != section or not size or value % 4
                        or value < allocated[index][1] or value + size > allocated[index][2]):
                    raise ValueError('Unexpected function placement: ' + name)
                if name in FUNCTIONS or name in IN_PLACE or name in RELOCATED:
                    if (name in symbols or (name in IN_PLACE and name not in SPILLED and value != IN_PLACE[name][0])
                            or (name in RELOCATED and value != RELOCATED[name][1])):
                        raise ValueError('Duplicate/moved function entry: ' + name)
                    if name in SPILLED:
                        thunk = payloads['.fn.' + name][:8]
                        if (IN_PLACE[name][0] + 4) >> 28 != value >> 28 or thunk != struct.pack(
                                '<II', 0x08000000 | ((value >> 2) & 0x03FFFFFF), 0):
                            raise ValueError('Spilled entry thunk does not reach its body: ' + name)
                    symbols[name] = dict(address=value, size=size)
                elif name not in LOCAL_FUNCTIONS or info >> 4:
                    raise ValueError('Unreviewed helper: ' + name)
                elif name in POINTER_HOOKS:
                    HOOK_ADDRESSES[name] = value
            elif info >> 4:
                raise ValueError('Unexpected global symbol: ' + name)
    if set(symbols) != set(FUNCTIONS) | set(IN_PLACE) | set(RELOCATED):
        raise ValueError('Missing replacement function symbols')
    return payloads, symbols, used_bindings


def linked_payload(data):
    payloads, symbols, _ = linked_image(data)
    return payloads['.text'], symbols


def apply_overlay_assembly(source, base, body):
    """Compile and install guarded, fixed-size sections from a linked overlay's source.

    A `.patch.<address>` section owns its linked address and byte count; its
    `.guard.<address>` partner holds the SHA-256 of the inherited bytes.
    All guard and overlap checks complete before anything is installed.
    """
    work = WORK / source.stem
    work.mkdir(parents=True, exist_ok=True)
    gcc = toolchain()['gcc']
    obj, elf = work / 'slices.o', work / 'slices.elf'

    def tool(name):
        return str(gcc.with_name(f'mipsel-none-elf-{name}.exe'))

    def extract(section):
        path = work / (section[1:] + '.bin')
        subprocess.run([tool('objcopy'), '-O', 'binary', '-j', section, str(elf), str(path)], check=True)
        return path.read_bytes()

    subprocess.run([str(gcc), '-march=r3000', '-mabi=32', '-mno-abicalls',
                    '-fno-pic', '-G0', '-c', str(source), '-o', str(obj)], check=True)
    sections = subprocess.check_output([tool('objdump'), '-h', str(obj)], text=True)
    sites = sorted(set(re.findall(r'^\s*\d+\s+\.patch\.([0-9a-f]{8})\s', sections, re.M)))
    if not sites:
        raise ValueError(f'{source}: no fixed-address patch sections')
    placements = [f'--section-start=.patch.{site}=0x{site}' for site in sites]
    subprocess.run([tool('ld'), *placements, '-e', f'0x{sites[0]}', '-o', str(elf), str(obj)], check=True)

    edits = []
    previous_end = 0
    for site in sites:
        desired = extract(f'.patch.{site}')
        # Guard sections are intentionally non-allocated, so extract them
        # directly from the ELF instead of through the binary load image.
        guard = (work / f'guard.{site}.txt').resolve()
        subprocess.run([tool('objcopy'), '--dump-section', f'.guard.{site}={guard}',
                        str(elf), str(work / 'extract.elf')], check=True)
        expected = guard.read_text(encoding='ascii')
        start = int(site, 16) - base
        end = start + len(desired)
        if start < previous_end or end > len(body) or start % 4 or not desired or len(desired) % 4:
            raise ValueError(f'{source}: invalid or overlapping slice {site}')
        old_hash = hashlib.sha256(body[start:end]).hexdigest()
        if old_hash != expected:
            raise ValueError(f'{source}: guard at {site}: expected {expected}, found {old_hash}')
        edits.append((start, end, desired))
        previous_end = end
    output = bytearray(body)
    for start, end, desired in edits:
        output[start:end] = desired
    return bytes(output)


def compile_functions():
    import ce_c
    WORK.mkdir(parents=True, exist_ok=True)
    tools = toolchain()
    flags = ['-march=r3000', '-mtune=r3000', '-mabi=32', '-msoft-float', '-mno-abicalls',
             '-fno-pic', '-G0', '-Os', '-std=c11', '-ffreestanding', '-fno-builtin',
             '-fno-common', '-fno-stack-protector', '-fno-unwind-tables',
             '-fno-asynchronous-unwind-tables', '-ffunction-sections', '-fdata-sections',
             '-Werror=implicit-function-declaration', '-Werror=incompatible-pointer-types',
             '-include', str(PROTOTYPES)]
    objects = []
    translation_unit_flags = {}
    defined_by_unit = {p.name: defined_functions(p.read_text(encoding='utf-8')) for p in readable_sources()}
    # Compile every reconstruction as MIPS, including excluded fragments. Their
    # compilation is diagnostic only; linker roots below control integration.
    for source in [*readable_sources(), *sorted(OPTIONS_READABLE.glob('*.c')), *sorted(BAG1_CAMERA_READABLE.glob('*.c')), *sorted(FLOW_BUILD.glob('*.c'))]:
        if source.name == 'select_extension_tables.c':
            continue
        obj = WORK / (source.stem + '.o')
        # The two translation units have distinct static helpers with the same
        # source name. Give the panel helper a distinct section/symbol name so
        # the linker can place each in its reviewed owner's original slot.
        extra = ['-Dalloc_sprt=panels_alloc_sprt'] if source.name == 'select_panels.c' else []
        if source.parent.parent == READABLE or source.parent == READABLE:
            extra += native_aliases(source, defined_by_unit)
            # The final relink (tools/relayout.py) follows each lui through the code and, as the
            # o32 ABI says, ends a value at a call when it lives in a caller-saved register.
            # GCC's -fipa-ra keeps such values live across calls to functions in the same unit
            # (2026-11-04: %hi(g_PlayerCharacter) in t1 across Selection_ApplyMirrorCostume),
            # and the relink then leaves that use at its Studio address. Select code uses the
            # standard call-clobber convention instead.
            extra += ['-fno-ipa-ra']
            import port_registry
            extra += [f'-DSTAGE_RING_RANDOM_SLOT={len(port_registry.STAGE_RING) - 1}']
        if source.name == 'title_menu.c':
            extra += ['-fno-ipa-ra']   # relinked resident globals: the same call-clobber rule as the select code
        unit_flags = flags[:-2] if source.parent in (BAG1_CAMERA_READABLE,FLOW_BUILD) else flags
        translation_unit_flags[source.name] = extra + (['no-select-prototypes'] if unit_flags != flags else [])
        subprocess.run([str(tools['gcc']), *unit_flags, *extra, '-c', str(source), '-o', str(obj)], check=True)
        objects.append(obj)
    assertions = WORK / 'abi.c'
    assertions.write_text('#include <stddef.h>\n#include "' + (READABLE / 'bag2_select_types.h').as_posix() + '"\n' +
        '\n'.join(f'_Static_assert({expr}, "PS1 layout");' for expr in [
            'sizeof(void*) == 4', 'sizeof(int) == 4', 'sizeof(SelectMotion) == 12',
            'sizeof(SelectIcon) == 28', 'sizeof(SelectIconGroup) == 684', 'sizeof(SelectCursor) == 32',
            'offsetof(SelectMotion,y) == 2', 'offsetof(SelectIcon,cursor_bits) == 25',
            'offsetof(SelectCursor,state) == 30', 'offsetof(SelectCursor,index) == 26',
            'offsetof(SelectCursor,side) == 25', 'sizeof(TimSprite) == 48',
            'offsetof(TimSprite,pixel_rect) == 40', 'offsetof(TimSprite,clut_rect) == 32',
            'offsetof(TimSprite,pixel_data) == 28', 'offsetof(TimSprite,clut_data) == 24',
            'sizeof(SelectProfile) == 12', 'sizeof(SPRT) == 20', 'sizeof(POLY_FT4) == 40',
            'sizeof(TILE) == 16', 'sizeof(LINE_G2) == 20', 'sizeof(DR_TPAGE) == 8',
            'offsetof(SPRT,code) == 7', 'offsetof(POLY_FT4,tpage) == 22']) + '\n', encoding='utf-8')
    subprocess.run([str(tools['gcc']), *flags, '-c', str(assertions), '-o', str(WORK / 'abi.o')], check=True)
    placement = plan_placement(section_sizes(tools['objdump'], objects))
    if SPILLED:
        thunks = WORK / 'entry_thunks.s'
        thunks.write_text('.set noreorder\n' + ''.join(
            f'.section .text.__thunk_{n},"ax",@progbits\n j {n}\n nop\n' for n in sorted(SPILLED)), encoding='ascii')
        subprocess.run([str(tools['gcc']), *flags[:-2], '-c', str(thunks), '-o', str(WORK / 'entry_thunks.o')], check=True)
        objects.append(WORK / 'entry_thunks.o')

    def slot_contents(n):
        first = f'__thunk_{n}' if n in SPILLED else n
        placed = sorted(x for x, label in PLACEMENT.items() if label == '.fn.' + n)
        fixed = [local for local, owner in LOCAL_FUNCTIONS.items() if owner == n and local not in PLACEMENT]
        return ' '.join(f'KEEP(*(.text.{x}))' for x in [first, *fixed, *placed])
    script = WORK / 'functions.ld'
    script.write_text('OUTPUT_ARCH(mips)\n' +
        '\n'.join(f'PROVIDE({n} = 0x{b[1]:08X});' for n,b in BINDINGS.items()) +
        f'\nSECTIONS {{\n .text 0x{CAVE:08X} : {{\n' +
        '\n'.join(f' KEEP(*(.text.{name}))' for name in FUNCTIONS) +
        '\n }\n' + '\n'.join(
            f'.fn.{n} 0x{a:08X} : {{ {slot_contents(n)} }}\n' +
            f'ASSERT(SIZEOF(.fn.{n}) <= 0x{s - IN_PLACE_STATE_TAIL.get(n, 0):X}, "{n} exceeds original slot")'
            for n,(a,s) in IN_PLACE.items()) +
        '\n' + '\n'.join(f'.code.{n} 0x{v[1]:08X} : {{ KEEP(*(.text.{n})) ' + ' '.join(f'KEEP(*(.text.{local}))' for local,owner in LOCAL_FUNCTIONS.items() if owner == n) + ' }\n'
            f'ASSERT(SIZEOF(.code.{n}) <= 0x{v[2]:X}, "{n} exceeds reservation")' for n,v in RELOCATED.items()) +
        '\n.unexpected : { *(.text .text.*) }\n /DISCARD/ : { *(.reginfo .MIPS.abiflags .pdr .comment .note* .gnu.attributes) }\n' +
        f' ASSERT(SIZEOF(.text) <= 0x{BUDGET:X}, "CE C function area overflow")\n}}\n', encoding='ascii')
    elf = WORK / 'select_functions.elf'
    subprocess.run([str(tools['ld']), '--gc-sections', '--no-undefined', '--fatal-warnings', '--no-check-sections',
                    '-T', str(script), '-Map', str(WORK / 'functions.map'),
                    '-o', str(elf), *map(str, objects)], check=True)
    payloads, symbols, used_bindings = linked_image(elf.read_bytes())
    payload = payloads['.text']
    (WORK / 'functions.bin').write_bytes(payload)
    disassembly = subprocess.check_output([str(tools['objdump']), '-dr', str(elf)], text=True)
    (WORK / 'functions.dis.txt').write_text(disassembly, encoding='utf-8')
    # A Native_ alias is PROVIDE'd whenever any compiled (even discarded diagnostic) body names it.
    # Only aliases the installed code actually calls are bindings; their entries stay guarded.
    import re
    called = {int(t, 16) for t in re.findall(r'\bj(?:al)?\s+(?:0x)?([0-9a-f]{8})\b', disassembly)}
    used_bindings = {n: v for n, v in used_bindings.items() if not n.startswith('Native_') or v in called}
    return payload, symbols, dict(path=str(tools['gcc']),
        version=subprocess.check_output([str(tools['gcc']), '--version'], text=True).splitlines()[0],
        flags=flags, elf_sha256=ce_c.sha(elf.read_bytes()),
        translation_unit_flags=translation_unit_flags,
        compiler_sha256=ce_c.sha(tools['gcc'].read_bytes()), mode='MIPS-I o32 soft-float; reviewed relocated and in-place entries',
        in_place_bytes={n: payloads['.fn.' + n].hex() for n in IN_PLACE},
        relocated_bytes={n: payloads['.code.' + n].hex() for n in RELOCATED},
        placement=placement,
        used_bindings=used_bindings,
        compiled_translation_units=len([o for o in objects if o.stem != 'entry_thunks']))


def merge_regions(regions, previous, components, images):
    receipt_regions = {LEGACY_RECEIPT_REGIONS.get(name, name): region for name, region in previous.items()}
    if len(receipt_regions) != len(previous):
        raise ValueError('C import receipt contains both old and new names for the same camera region')
    previous = receipt_regions
    if set(previous) - set(regions):
        raise ValueError('C function region set changed; reconcile prior hooks before changing the allowlist')
    changes = []
    for name, region in regions.items():
        component, address = region['component'], int(region['address'], 16)
        desired = bytes.fromhex(region['bytes'])
        offset = address - int(components[component]['base'], 16)
        if offset < 0 or offset + len(desired) > len(images[component]):
            raise ValueError('C code outside mapped component: ' + name)
        current = bytes(images[component][offset:offset + len(desired)])
        if name in previous:
            prior = previous[name]
            if any(prior.get(k) != region[k] for k in ('component', 'address')):
                # Explicit correction of this task's rejected allocation in
                # Frida's texture. Pin the prior receipt hash, restore ONLY our
                # bytes to zero, and require a zero destination. No baseline or
                # independent exported edit is replaced or adopted.
                specs=json.loads((READABLE.parent/'c_build/debug_allocation_migration.json').read_text())
                spec=specs.get(name,{})
                import hashlib
                old=bytes.fromhex(prior['bytes'])
                if (prior['component']!=spec.get('old_component') or prior['address']!=spec.get('old_address') or
                    hashlib.sha256(old).hexdigest()!=spec.get('old_sha256') or
                    component!=spec.get('new_component') or region['address']!=spec.get('new_address')):
                    raise ValueError('C function mapping changed: ' + name)
                old_at=int(prior['address'],16)-int(components[prior['component']]['base'],16)
                actual=bytes(images[prior['component']][old_at:old_at+len(old)])
                if actual!=old:raise ValueError('Conflicting edit in retired allocation: '+name)
                changes.append(dict(name='Retired_'+name,component=prior['component'],address=prior['address'],old=actual.hex(),new=bytes(len(old)).hex()))
                before=Path(components[component]['baseline']).read_bytes()[offset:offset+len(desired)]
                if any(before):raise ValueError('Migration destination is not padding: '+name)
            else:
                before = bytes.fromhex(prior['bytes'])
        else:
            # Initial import must match the preserved baseline, never arbitrary
            # current workspace bytes. This preserves conflicting human edits.
            baseline = Path(components[component]['baseline']).read_bytes()
            before = baseline[offset:offset + len(desired)]
            # Adopt exactly the spawn-based dancer-offset helper tools/bag1_event_camera.py exported into Frida's and
            # Hamm's camera blocks on 2026-11-27 (200 bytes + zero padding); dancer_offset_studio.c replaces it
            # (2026-12-03). Pinned by hash; any other bytes still conflict.
            adopted = {'Bag1CameraFrida_DancerOffset': '5367ebc519ddc98ad7237048fb7f4b67fbf3bc6dcf65bfb18058e9cc4d51fd82',
                       'Bag1CameraHamm_DancerOffset': '11a48678eb069fdfc453003be9fed06da77f032b3716bd97c7c5962e059aee39',
                       # Hamm's framing scale with the 132/85 factor (tools/bag1_shared_camera.py, 2026-11-27)
                       'Bag1CameraHamm_ApplyActorScale': '0c4dab0a9bcd4835cd19cdac6052baed8ddaac5c26bfcf71d9a1ee5e7f5aaba9'}
            if name in adopted:
                import hashlib
                if hashlib.sha256(current).hexdigest() != adopted[name]:
                    raise ValueError('Unexpected dancer-offset helper bytes: ' + name)
                before = current
            if name == 'CE_EndingViewerDispatch':
                # Adopt the exact pre-existing CE ending dispatcher. The
                # native state-14 table still enters this same callable entry.
                if components[component]['baseline_sha256'] != '07fd109028d5fec41bf230f03d3039ee8dfd8b5be6bbb5a75f873d589189fb42':
                    raise ValueError('Unexpected ending-dispatch baseline')
                before = bytes.fromhex('0380083c48ed0991000000000300201500000000af5c02080000000048ed00a10680083c21000924b4e709ad03000924c40c09a11a0009240800e003c00c09ad')
            if name == 'CE_DebugScene_LoadStep':
                # Adopt exactly the exported CE debug-finish fragment after
                # SelectState_ExitFade is replaced in the same guarded import.
                # It ends at D944; CE_SelectedStage immediately follows.
                if components[component]['baseline_sha256'] != '07fd109028d5fec41bf230f03d3039ee8dfd8b5be6bbb5a75f873d589189fb42':
                    raise ValueError('Unexpected resident CE runtime baseline')
                before = bytes.fromhex('0380083c48ed099102000a2415002a150000000048ed00a106800a3c49ed0b910d000c247f006b3104006c150000000013000b2400000000000000000580083cac260ba1bd260ba1ce260ba1df260ba17cfc40a171fb40a101000824a4e648a50e000224ff42020800000000')
            if name == 'IconGrid_Initialize':
                # Adopt the pre-existing, reviewed Ghidra X centering edit.
                # Source already uses -92. Pin BOTH original and edited values;
                # no arbitrary current bytes are accepted as a new reference.
                x_at = 0x80092620 - address
                if before[x_at:x_at + 4] != bytes.fromhex('a2ff0524'):
                    raise ValueError('Unexpected original grid X setter')
                before = before[:x_at] + bytes.fromhex('a4ff0524') + before[x_at + 4:]
            if name == 'StagePreview_Upload':
                # Reviewed CE hook into the assembly picker. Replacing the
                # complete callable routine preserves both preview paths and
                # avoids binding its interior retail continuation as C.
                if before != bytes.fromhex('e0ffbd271400b1af'):
                    raise ValueError('Unexpected original stage-preview prologue')
                before = bytes.fromhex('00a0020800000000')
            pins = adopted_edits().get(name, {})
            for at_hex, (original, edited) in sorted(pins.items()):
                at = int(at_hex, 16) - address
                if not 0 <= at <= len(before) - 4 or before[at:at + 4] != bytes.fromhex(original):
                    raise ValueError(f'Adopted Studio edit no longer matches the baseline: {name} {at_hex}')
                before = before[:at] + bytes.fromhex(edited) + before[at + 4:]
            if name in {'C_FunctionCode', *(v[3] for v in RELOCATED.values())} and any(before):
                raise ValueError('C code reservation overlaps baseline data')
        if name in {v[3] for v in RELOCATED.values()} and len(before) < len(desired) and not any(current[len(before):]):
            before += bytes(len(desired) - len(before))    # a reservation grown over zero padding
        if len(before) != len(desired):
            raise ValueError('C function region size changed: ' + name)
        if current not in (before, desired):
            raise ValueError('Conflict: C function region differs in Ghidra: ' + name)
        # Once compiled code owns a region, preserve its exact bytes even when
        # C was unchanged: editing it in Ghidra requires explicit reconciliation.
        if current != desired:
            changes.append(dict(name=name, component=component, address=region['address'],
                                old=current.hex(), new=desired.hex()))
    return changes


def plan_functions(previous, components, images):
    payload, symbols, compiler = compile_functions()
    print('MIPS integration allowlist: ' + ', '.join([*FUNCTIONS, *IN_PLACE, *RELOCATED]) +
          '. Other function bodies are compiled for diagnostics only, not linked into the disc.')
    regions = {'C_FunctionCode': dict(component='Select Extension', address=f'{CAVE:08X}', bytes=payload.hex())}
    for name, entry in FUNCTIONS.items():
        target = symbols[name]['address']
        if (entry + 4) >> 28 != target >> 28:
            raise ValueError('MIPS jump crosses region')
        regions[name] = dict(component='Character Select', address=f'{entry:08X}',
                            bytes=struct.pack('<II', 0x08000000 | ((target >> 2) & 0x03ffffff), 0).hex())
    for name, (address, _) in IN_PLACE.items():
        component = in_place_component(name)
        regions[name] = dict(component=component, address=f'{address:08X}', bytes=compiler['in_place_bytes'][name])
    for name,(entry,target,_,region_name) in RELOCATED.items():
        if (entry+4)>>28 != target>>28:
            raise ValueError('MIPS jump crosses region')
        regions[region_name]=dict(component=section_component('.code.' + name), address=f'{target:08X}',
                                  bytes=compiler['relocated_bytes'][name])
        regions[name]=dict(component='Frida - Stage' if name in BAG1_CAMERA_RELOCATIONS else 'Character Select',address=f'{entry:08X}',
            bytes=struct.pack('<II',0x08000000|((target>>2)&0x03ffffff),0).hex())
    # Both ordinary o32 Scene_LoadStep call sites in Match_Prepare. The
    # complete native loader is a binding; no jump into its interior occurs.
    target = symbols['CE_DebugScene_LoadStep']['address']
    import timing_display
    for address in (0x80096574,0x80096584):
        # Since 2026-11-19 Match_Prepare is compiled C (match_load.c OnePlayer_Load, a timing_display slot), which
        # calls CE_DebugScene_LoadStep itself (SceneLoadDifferential); these native call sites are gone.
        if any(a <= address < a + n for _, a, n in timing_display.SLOTS):
            continue
        regions[f'DebugSceneCall_{address:08X}'] = dict(component='Game Flow',
            address=f'{address:08X}',bytes=struct.pack('<I',0x0c000000 | (target>>2 & 0x3ffffff)).hex())
    for name, (component, address) in POINTER_HOOKS.items():
        if name not in HOOK_ADDRESSES:
            raise ValueError('Pointer hook target was not linked: ' + name)
        regions['Pointer_' + name] = dict(component=component, address=f'{address:08X}',
                                          bytes=struct.pack('<I', HOOK_ADDRESSES[name]).hex())
    bindings = {}
    for name in compiler['used_bindings']:
        component, address, size, kind = BINDINGS[name]
        if kind == 'global':
            # A game global declared `extern ... /* @0xADDR */` (marker_bindings): a variable,
            # not code, so nothing is pinned. Binding it as a symbol rather than a constant gives
            # each access its own %hi/%lo pair, so tools/relayout.py can move it.
            continue
        if component not in components:
            raise ValueError('Unmapped binding component: ' + component)
        offset = address - int(components[component]['base'],16)
        if offset < 0 or offset + size > len(images[component]):
            raise ValueError('Binding outside mapped component: ' + name)
        actual = bytes(images[component][offset:offset + size])
        baseline = Path(components[component]['baseline']).read_bytes()[offset:offset + size]
        # Reviewed Hamm XA route: preserves Xa_Play's entry and o32 ABI, and
        # forwards to the existing Frida route after selecting track 27 only
        # for Hamm's installed stage. Pin the entire hook and helper, rather
        # than accepting arbitrary binding edits as a new baseline.
        hamm_xa = (name == 'Xa_Play' and
            components[component]['baseline_sha256'] == '07fd109028d5fec41bf230f03d3039ee8dfd8b5be6bbb5a75f873d589189fb42' and
            baseline.hex() == 'c0ffbd272400b1af912a01082000b0af' and
            actual.hex() == 'c0ffbd272400b1afa0e300082000b0af' and
            (bytes(images[component][0x80038E80-int(components[component]['base'],16):
                                     0x80038EA8-int(components[component]['base'],16)]).hex() ==
                '0700801405800e3c442fce8d1e800f3cb8b6ef250200cf15000000001b000424912a010800000000'
             or bytes(images[component][0x80038E80-int(components[component]['base'],16):
                                       0x80038F14-int(components[component]['base'],16)]).hex() ==
                # Exact reviewed Dance View route and stage wrapper.
                # Retains o32 Xa_Play ABI.
                'efff8d300b00a01505800e3c442fce8d1e800f3cb8b6ef250500cf115cfbef250400cf1500000000912a0108212000001b000424912a010800000000e8ffbd271000bfaf0680083ca4e6098504000a2404002a150980083c18a30b910000000019a30ba1f800010c1400a9af1400a98f04000a2403002a150980083cff000b2419a30ba11000bf8f000000000800e0031800bd27'
             or bytes(images[component][0x80038E80-int(components[component]['base'],16):
                                       0x80038F14-int(components[component]['base'],16)]).hex() ==
                # The same route after the added-stage loader (tools/added_stages.py ROUTE_EDITS):
                # loads g_AddedStageTrack instead of Hamm's constant 27. Retains o32 Xa_Play ABI.
                'efff8d300b00a01505800e3c442fcd8d1e800f3cb8b6ef250500af115cfbef250400af1500000000912a0108212000008426c491912a010800000000e8ffbd271000bfaf0680083ca4e6098504000a2404002a150980083c18a30b910000000019a30ba1f800010c1400a9af1400a98f04000a2403002a150980083cff000b2419a30ba11000bf8f000000000800e0031800bd27'))
        # Reviewed C wrapper resident with Title/Options. Pin the whole owned
        # allocation and its source; never adopt an arbitrary changed entry.
        rivals_frame = False
        if name == 'Options_DrawPopupFrame' and component == 'CE Options Menus' and address == 0x800A0A00:
            import hashlib
            receipt=json.loads((ROOT/'decomp/controller_remapping/imported.json').read_text())
            at=address-int(components[component]['base'],16)
            # The receipt hashed a CRLF checkout; a worktree checked out with LF holds the same source (2026-12-03:
            # every LF worktree failed here once the ce_c plan cache missed). Either line ending is the same file.
            source=(ROOT/'tools/options_menus/rivals_menu.c').read_bytes().replace(b'\r\n',b'\n')
            rivals_frame=(hashlib.sha256(bytes(images[component][at:at+0x600])).hexdigest()==receipt.get('rivals_sha256')
                and receipt.get('sources',{}).get('tools/options_menus/rivals_menu.c') in
                    {hashlib.sha256(source).hexdigest(),hashlib.sha256(source.replace(b'\n',b'\r\n')).hexdigest()})
        pinned = PINNED_BINDING_ENTRIES.get(name) == actual.hex()
        # Public HUD entries rebuilt by tools/timing_display.py (song title, 2026-11-13: Hud_DrawReady /
        # Hud_DrawGo at their retail addresses, called by the Frida stage C): accepted only when a
        # named timing slot starts at this exact address and its first word is a `j` into the timing slots.
        timing_entry = False
        if kind == 'function' and component == 'Game Flow':
            import timing_display
            slot = next((s for s in timing_display.SLOTS if s[0] and s[1] == address), None)
            word = struct.unpack('<I', actual[:4])[0]
            target = (address & 0xF0000000) | ((word & 0x03FFFFFF) << 2)
            timing_entry = bool(slot and word >> 26 == 2 and
                                any(a <= target < a + n for _, a, n in timing_display.SLOTS))
        if kind == 'function' and actual != baseline and not hamm_xa and not rivals_frame and not pinned \
                and not timing_entry:
            raise ValueError('Retail function binding entry changed in Ghidra: ' + name)
        bindings[name] = dict(component=component, address=f'{address:08X}', bytes=actual.hex(), kind=kind)
    changes = merge_regions(regions, previous, components, images)
    return dict(regions=regions, symbols=symbols, toolchain=compiler, bindings=bindings), changes
