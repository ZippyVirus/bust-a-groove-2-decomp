"""The build's source-coverage check must work from this repository alone (it once imported a tool that read a
BAG2CE header at import time, so `build title_retail` stopped)."""
import ast
import importlib
from pathlib import Path
import re
import sys
import tempfile
import unittest
from unittest import mock

TOOLS = Path(__file__).resolve().parents[1] / 'tools'
sys.path.insert(0, str(TOOLS))
import bag2_decomp  # noqa: E402

THIRD_PARTY = ('numpy', 'unicorn')


class BuildSources(unittest.TestCase):
    def test_every_local_import_of_the_build_tool_loads(self):
        """Lazy imports too: a module missing here (or one that reads a missing file) fails the build late."""
        tree = ast.parse((TOOLS / 'bag2_decomp.py').read_text(encoding='utf-8'))
        names = {a.name for n in ast.walk(tree) if isinstance(n, ast.Import) for a in n.names}
        names |= {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
        for name in sorted(names - set(THIRD_PARTY)):
            importlib.import_module(name)

    def test_the_other_tools_find_what_they_use(self):
        for path in TOOLS.glob('*.py'):
            text = path.read_text(encoding='utf-8')
            aliases = ['bag2_decomp'] + re.findall(r'^import bag2_decomp as (\w+)', text, re.M)
            for name in re.findall(rf'\b(?:{"|".join(aliases)})\.([A-Za-z_]\w*)', text):
                if name != 'py':
                    self.assertTrue(hasattr(bag2_decomp, name), f'{path.name} uses bag2_decomp.{name}')

    def test_check_sources(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / 'asm/nonmatchings/a').mkdir(parents=True)
            (root / 'asm/nonmatchings/a/Foo.s').write_text('')
            (root / 'asm/nonmatchings/a/Bar.s').write_text('')
            source = root / 'src/p/a.c'
            source.parent.mkdir(parents=True)
            source.write_text('void Foo(void) {\n}\nINCLUDE_ASM("asm", "a", Bar);\n')
            with mock.patch.object(bag2_decomp, 'ROOT', root), mock.patch.object(bag2_decomp, 'work', lambda p: root):
                bag2_decomp.check_sources('p')
                source.write_text('void Foo(void) {\n}\n')
                with self.assertRaises(SystemExit):
                    bag2_decomp.check_sources('p')


if __name__ == '__main__':
    unittest.main()
