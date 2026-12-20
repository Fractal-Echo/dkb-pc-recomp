"""The pack reader and the frame rule of frame_gen_by = fsr4 (runtime/fsr4fi_plan.h) on the CPU, without game files
or a GPU.

The plans tools/fsr4fi/mkpack.py must write for the pack test's two recordings (tests/fsr4fi_pack_test.py expected,
which that test holds mkpack.py to) are handed to the reader too: what the tool writes, the runtime reads. So is a pack
with per-size plans that tools/fsr4fi/static.py makes from the recordings and the "DLL" of
tests/fsr4fi_describe_test.py: the runtime's choice of plan (fsr4fi_plan_open) reads it at each of its sizes. Without
spirv-as and spirv-dis that pack cannot be made, and that part is skipped and said so.

The C side also checks fsr4fi_dll_hint, the path of AMD's DLL file the game names in its log when no plan fits: the
fsr_dir folder before the executable's, an unset folder skipped, nothing named when neither has it or the path does
not fit.

Usage: python tests/fsr4fi_plan_test.py --cc <clang>
"""
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests'))
sys.path.insert(0, str(ROOT / 'tools' / 'fsr4fi'))
import describe  # noqa: E402
import fsr4fi_describe_test as fx  # noqa: E402
import fsr4fi_pack_test  # noqa: E402
import static  # noqa: E402

SIZES = [(1280, 720), (2560, 1440), (3440, 1440)]


def static_pack(out):
    """A pack with a plan for each of SIZES, made by static.py; None (and why) when the tools are missing."""
    if not fsr4fi_pack_test.rewrite_test.TOOLS:   # describe.describe builds the pack, and make_pack runs spirv-dis
        print('fsr4fi plan: spirv-as, spirv-val or spirv-dis is not on PATH; the static pack was SKIPPED')
        return None
    with tempfile.TemporaryDirectory() as t:
        t = Path(t)
        recs = [fx.pair(t, s, seed=3) for s in SIZES]
        fx.fake_dll(t / 'fg.dll', recs[0][0], seed=3)
        desc = describe.describe(str(t / 'fg.dll'), recs)
        try:
            static.make(str(t / 'fg.dll'), desc, str(out))
        except static.ToolsMissing as x:
            print('fsr4fi plan: %s; the static pack was SKIPPED' % x)
            return None
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--cc', required=True)
    args = ap.parse_args()
    out = ROOT / 'build/tests/fsr4fi-plan'
    out.mkdir(parents=True, exist_ok=True)
    plans = []
    for marked in (False, True):
        plans.append(out / f'written-{int(marked)}.txt')
        plans[-1].write_text('\n'.join(fsr4fi_pack_test.expected(marked)) + '\n')
    pack = static_pack(out / 'static-pack')
    extra = ['--pack', str(pack)] + ['%dx%d' % s for s in SIZES] if pack else []
    for opt in ('-O0', '-O2'):
        exe = out / f'fsr4fi-plan-{opt[1:]}.exe'
        subprocess.run([args.cc, '-std=gnu11', opt, '-Wall', '-Wextra', '-Werror', '-I', str(ROOT / 'runtime'),
                        str(ROOT / 'tests/fsr4fi_plan_test.c'), '-o', str(exe), '-lm'], check=True)
        subprocess.run([str(exe)] + [str(p) for p in plans] + extra, check=True)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
