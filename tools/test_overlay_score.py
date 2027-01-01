"""tools/overlay_score.py: its table has every source file's functions, or it is not written at all."""
import contextlib
import io
from pathlib import Path
import tempfile
import unittest
from unittest import mock

import match_report
import overlay_score as o

FOLDER = o.s.ROOT / 'decomp/title'


class OverlayScore(unittest.TestCase):
    def setUp(self):
        # the scorer points these two at the overlay
        for where, name in ((o.s, 'EXE_BASE'), (o.s.main_exe_diff, 'executable')):
            patch = mock.patch.object(where, name, getattr(where, name))
            patch.start()
            self.addCleanup(patch.stop)

    def test_a_fresh_title_run_gives_the_committed_table(self):
        o.s.EXE_BASE = o.overlay_diff.m.GF_BASE
        ledger = o.read_ledger(FOLDER)
        with tempfile.TemporaryDirectory(prefix='overlay_score_test_') as work:
            rows, failed = o.score_jobs(o.component_jobs('title', None, ledger), Path(work))
        self.assertEqual(failed, [])
        self.assertEqual({r['name'] for r in rows}, set(ledger))
        self.assertEqual(match_report.format_csv(rows), (FOLDER / 'byte_match.csv').read_text(encoding='utf-8'))

    def test_no_table_is_written_when_a_source_is_skipped(self):
        def score(source, *_):
            if source.name == 'ranking.c':
                raise SystemExit('ranking.c: no address')
            return []
        before = (FOLDER / 'byte_match.csv').read_bytes()
        written, out = mock.Mock(), io.StringIO()
        with mock.patch.object(o.s, 'score', score), mock.patch.object(Path, 'write_bytes', written), \
                contextlib.redirect_stdout(out), self.assertRaises(SystemExit) as stop:
            o.main(['title'])
        self.assertIn('no table written', str(stop.exception))
        self.assertIn('not scored: ranking.c', out.getvalue())
        written.assert_not_called()
        self.assertEqual((FOLDER / 'byte_match.csv').read_bytes(), before)


if __name__ == '__main__':
    unittest.main()
