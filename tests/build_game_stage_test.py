"""--stage-runtime (what setup passes): the runtime copy keeps the time of every file whose bytes did not change, takes
the new bytes of a changed one and drops a file the runtime no longer has
(but keeps one renamed only in case), so Ninja recompiles only what changed after an update unpacks a new release
folder. Run with the repo's Python: tests/build_game_stage_test.py
"""
import os
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import build_game  # noqa: E402  # type: ignore

with tempfile.TemporaryDirectory() as d:
    old, new, mirror = Path(d) / 'v1' / 'runtime', Path(d) / 'v2' / 'runtime', Path(d) / 'out' / 'runtime-src'
    for rt in (old, new):
        (rt / 'sub').mkdir(parents=True)
        (rt / 'cpu.h').write_text('int same;\n')
        (rt / 'sub' / 'draw.c').write_text('int a;\n')
    (old / 'gone.c').write_text('int g;\n')
    (old / 'Case.h').write_text('int c;\n')   # renamed to case.h with the same bytes
    (new / 'case.h').write_text('int c;\n')
    (new / 'sub' / 'draw.c').write_text('int b;\n')
    build_game.stage_runtime(old, mirror)
    past = 1_000_000_000
    for f in mirror.rglob('*'):
        if f.is_file():
            os.utime(f, (past, past))
    # v2 is the next release, unpacked later: every file is newer than the copy
    build_game.stage_runtime(new, mirror)
    assert (mirror / 'cpu.h').stat().st_mtime == past, 'an unchanged file must keep its time'
    assert (mirror / 'sub' / 'draw.c').read_text() == 'int b;\n', 'a changed file must take the new bytes'
    assert (mirror / 'sub' / 'draw.c').stat().st_mtime > past, 'a changed file must get a new time'
    assert not (mirror / 'gone.c').exists(), 'a file the runtime dropped must leave the copy'
    assert not list(mirror.rglob('*.stage')), 'no temporary file may stay behind'
    # On macOS's case-insensitive disk the removal used to find the renamed file and delete its only copy
    assert (mirror / 'case.h').read_text() == 'int c;\n', 'a case-only rename must keep the file in the copy'
print('ok')
