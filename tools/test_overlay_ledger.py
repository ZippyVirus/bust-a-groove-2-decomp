from pathlib import Path
import tempfile
import unittest

import overlay_ledger


class Mark(unittest.TestCase):
    def test_marks_only_inexact_and_is_idempotent(self):
        row = dict(exact=False, built_size=40, retail_size=48, matching_words=3, total_words=12)
        text = 'void A(void);\n\nvoid A(void)\n{\n}\n\nstatic int B(int x) {\n    return x;\n}\n'
        out = overlay_ledger.mark(text, {'A': row, 'B': dict(row, exact=True)})
        self.assertEqual(out.count('NONMATCHING'), 1)
        self.assertIn('3 of 12 words, 8 bytes shorter. */\nvoid A(void)\n{', out)
        self.assertEqual(overlay_ledger.mark(out, {'A': row}), out)

    def test_names_are_added_once_in_either_layout(self):
        rows = [dict(address='80000000', name='A'), dict(address='80000004', name='B')]
        for doc in (dict(sections=[dict(functions=[dict(entry='80000000', name='A')])]),
                    dict(externals=[dict(address='80000000', name='A')])):
            overlay_ledger.add_names(doc, rows, 'proof')
            overlay_ledger.add_names(doc, rows, 'proof')
            entries = doc['sections'][0]['functions'] if 'sections' in doc else doc['externals']
            self.assertEqual([e['name'] for e in entries], ['A', 'B'])

    def test_a_whole_character_replaces_its_own_names_only(self):
        other = dict(address='801CC520', component='Kelly - Costume 1 - P1', name='Kelly_Setup')
        old = dict(address='801CC520', component='Strike - Costume 1 - P1', name='Strike_Old')
        doc = dict(functions=[other, old])
        with tempfile.TemporaryDirectory() as work:
            folder = Path(work) / 'strike'
            folder.mkdir()
            (folder / 'strike.h').write_text('extern s16 state[2][8];  /* ovl+0x0010 what runs */\n'
                                             'extern u8 held;  /* ovl+0x0004 in the hand (Likely) */\n'
                                             'void Strike_New(void);  /* ovl+0x0020 */\n', encoding='utf-8')
            for _ in range(2):
                overlay_ledger.add_character(doc, folder, [dict(address='801CC530', name='Strike_New')])
        self.assertEqual([e['name'] for e in doc['functions']], ['Kelly_Setup', 'Strike_New'])
        self.assertEqual([(e['name'], e['address'], e['confidence']) for e in doc['globals']],
                         [('held', '801CC514', 'Likely'), ('state', '801CC520', 'Confirmed')])

    def test_a_shared_routine_shows_its_worst_score(self):
        good = dict(exact=True, built_size=48, retail_size=48, matching_words=12, total_words=12)
        bad, shared = dict(good, exact=False, matching_words=9), {}
        with tempfile.TemporaryDirectory() as work:
            for name, row in (('ann', good), ('bob', bad), ('cid', good)):
                folder = Path(work) / name
                folder.mkdir()
                (folder / f'{name}.h').write_text(f'#define OWN(name) {name}_##name\n', encoding='utf-8')
                overlay_ledger.shared_scores(shared, folder, {f'{name}_Swap': row, f'{name}_Get': good})
        text = 'void OWN(Get)(void)\n{\n}\n\nvoid OWN(Swap)(void)\n{\n    OWN(Get)();\n}\n'
        out = overlay_ledger.mark(text, shared)
        self.assertEqual(out.count('NONMATCHING'), 1)
        self.assertIn('9 of 12 words, same size. */\nvoid OWN(Swap)(void)\n{', out)

    def test_stage_sections_route_create_once_and_are_idempotent(self):
        doc = dict(sections=[
            dict(component='Robo-Z Gold', program='BUST2.BIN entry 241 item 0, loaded at 801DB1B8', functions=[]),
            dict(component='Comet', program='BUST2.BIN entry 233 item 0, loaded at 801DB1B8', functions=[]),
        ])
        rows = [
            dict(address='801DB1B8', name='comet_fn'),
            dict(address='801DB200', name='shorty_a'),
            dict(address='801DB240', name='shorty_b'),
        ]
        folders = {'comet_fn': 'comet', 'shorty_a': 'shorty', 'shorty_b': 'shorty'}
        overlay_ledger.add_names(doc, rows, 'proof', folder_of=folders.get)
        overlay_ledger.add_names(doc, rows, 'proof', folder_of=folders.get)
        self.assertEqual(len(doc['sections']), 3)
        self.assertEqual(doc['sections'][0]['functions'], [])
        self.assertEqual([f['name'] for f in doc['sections'][1]['functions']], ['comet_fn'])
        self.assertEqual(doc['sections'][2]['component'], 'Shorty')
        self.assertEqual(doc['sections'][2]['program'], 'BUST2.BIN entry 242 item 0, loaded at 801DB1B8')
        self.assertEqual([f['name'] for f in doc['sections'][2]['functions']], ['shorty_a', 'shorty_b'])

    def test_unknown_stage_folder_raises(self):
        doc = dict(sections=[dict(program='BUST2.BIN entry 241 item 0', functions=[])])
        rows = [dict(address='801DB1B8', name='mystery_fn')]
        for bad in (None, 'other_stage'):
            with self.assertRaises(SystemExit) as cm:
                overlay_ledger.add_names(doc, rows, 'proof', folder_of=lambda _name, b=bad: b)
            self.assertIn('mystery_fn', str(cm.exception))

    def test_stage_folder_finds_multiline_def_ignores_protos_and_calls_and_rejects_dups(self):
        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp)
            for name in ('comet', 'shorty'):
                (src / name).mkdir()
            (src / 'comet' / 'a.c').write_text(
                'void Target(int a,\n            int b);\n\n'
                'void Caller(void) {\n'
                '    Target(1, 2);\n'
                '}\n',
                encoding='utf-8',
            )
            (src / 'shorty' / 'b.c').write_text(
                'static void Target(int a,\n'
                '                   int b)\n'
                '{\n'
                '    return;\n'
                '}\n',
                encoding='utf-8',
            )
            self.assertEqual(overlay_ledger.stage_folder('Target', src), 'shorty')
            self.assertIsNone(overlay_ledger.stage_folder('Missing', src))
            (src / 'comet' / 'dup.c').write_text('void Target(void) {}\n', encoding='utf-8')
            with self.assertRaises(ValueError):
                overlay_ledger.stage_folder('Target', src)

    def test_a_comment_may_stand_before_the_brace(self):
        with tempfile.TemporaryDirectory() as tmp:
            d = Path(tmp) / 'shorty'
            d.mkdir()
            (d / 'a.c').write_text('void A(int x);\nvoid A(int x)   /* unused; kept */\n{\n}\n', encoding='utf-8')
            self.assertEqual(overlay_ledger.stage_folder('A', Path(tmp)), 'shorty')


if __name__ == '__main__':
    unittest.main()
