"""tools/fsr4fi/describe.py on recordings and a "DLL" this test writes itself (nothing of AMD's): the description it
writes, the lines it rebuilds, and the sets of recordings it refuses.

describe.py records where each shader and the weights of AMD's frame generation library sit in its DLL file, and per
output size the numbers of the library's operation lists, so that tools/fsr4fi/static.py can make the pack from the
DLL file alone. It rests on two assumptions and must refuse a set of recordings that breaks either: the shaders, the
weights and the 1x1 image do not depend on the output size, and the two operation lists differ between sizes in their
dispatch grids and copy extents only. The recordings here have four small pipelines at random output sizes with random
grids; the "DLL" is random bytes around their modules and weights.

Checked: the description round-trips through its JSON file and holds none of the modules' or the weights' bytes; every
offset is where the "DLL" has the object; the template and each size's slots rebuild the exact lines mkpack.material
reads from each recording; every order of the recordings gives the same description; the pack hashes are those of the
files mkpack.make_pack makes from each recording on its own; and each refusal.

The fixture (recording, fake_dll) is shared with tests/fsr4fi_static_test.py and tests/installer_fsr4fi_test.py.

Usage: python tests/fsr4fi_describe_test.py
"""
import hashlib
import itertools
import json
import os
import random
import shutil
import struct
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools' / 'fsr4fi'))
sys.path.insert(0, str(ROOT / 'tests'))
import fsr4fi_pack_test as pack_test  # noqa: E402
import mkpack  # noqa: E402

try:
    import describe  # noqa: E402
except ImportError:          # before describe.py exists: main() reports it as a failure
    describe = None

PIPES = ((0, 'pass0'), (191, 'main'), (192, 'main'), (193, 'main'))
TENSOR, DILATE, FWDMV, FRAME = 0, 1472, 1552, 1696
SPLAT = (1776, 1840, 1904)
WEIGHTS = bytes(range(256))
I12 = b'\x7f\x7f'
HUDLESS_FRAMES = (0, 1, 3)


def module(n):
    """Pipeline n's module: the 8-bit float pass of tests/fsr4fi_pack_test.py for pipeline 0 when the SPIR-V tools are
    there, else an empty module of its own (the bound word differs, so no two are the same bytes)."""
    if n == 0 and pack_test.FP8_PASS:
        return pack_test.FP8_PASS
    return struct.pack('<5I', 0x07230203, 0x00010600, 0, 100 + n, 0)


def work_size(size):
    return max(3, size[0] // 3), max(3, size[1] // 3)


def trace(size, seed=0, frames=4, hudless=(), spoil=None):
    """The trace of a recording at output size `size`. Each dispatch of a list has a grid drawn from `seed` and the
    size; hudless: the frames with a picture without the HUD; spoil: one named fault."""
    w, h = size
    wa, ha = work_size(size)
    rng = random.Random('%dx%d:%d' % (w, h, seed))
    grids = [['%d,%d,%d' % (rng.randint(1, 4096), rng.randint(1, 4096), rng.randint(1, 3)) for _ in range(6)]
             for _ in range(2)]
    t = ['buffer B0 size=4096 usage=0x13', 'buffer B1 size=%d usage=0x23' % (640 + 4 * wa * ha),
         'buffer B2 size=%d usage=0x33' % len(WEIGHTS), 'buffer B3 size=%d usage=0x33' % len(WEIGHTS),
         'buffer B4 size=2 usage=0x33']
    shapes = [(83, wa, ha)] * 5 + [(101, wa, ha)] * 4 + [(83, wa, ha), (37, w, h), (100, wa, ha), (16, 1, 1),
                                                         (37, 1, 1)]
    if spoil == 'format':
        shapes[11] = (83, wa, ha)
    for i, (fmt, iw, ih) in enumerate(shapes):
        t.append('image I%d format=%d %dx%dx1 mips=1 layers=1 usage=0xf' % (i, fmt, iw, ih))
    layouts = {0: 'b320:t0:n1:S0 b0:t7:n1 b1:t2:n1 b2:t2:n1 b7:t2:n1 b128:t7:n1 b129:t3:n1 b256:t6:n1 b257:t6:n1',
               191: 'b320:t0:n1:S1 b0:t2:n1 b1:t2:n1 b128:t3:n1 b256:t6:n1',
               192: 'b320:t0:n1:S2 b0:t2:n1 b128:t3:n1 b256:t6:n1',
               193: 'b320:t0:n1:S3 b0:t2:n1 b128:t3:n1 b256:t6:n1'}
    for i, n in enumerate(sorted(layouts)):
        t.append('sampler S%d mag=0 min=0 mip=0 u=2 v=2 w=2 minlod=0 maxlod=1000 aniso=0 cmp=0 border=1' % i)
        t.append('dsl L%d flags=0x0 %s' % (n, layouts[n]))
        t.append('pipeline-layout PL%d push=0 sets=L%d' % (n, n))
        entry = ('pass0x' if spoil == 'entry' else 'pass0') if n == 0 else 'main'
        t.append('pipeline %d entry=%s layout=PL%d flags=0x0 stageflags=0x0 subgroup=%d spec=0 chain=[%s] swapped=0'
                 % (n, entry, n, 0 if n else 32, '' if n else 's1000225001,'))
    for k in range(frames):
        g = grids[k & 1]
        a, b = ('I5', 'I7') if k % 2 == 0 else ('I6', 'I8')
        scene = 'Hhudless' if k in hudless else 'Hpresent'
        ui = 'Hpresent' if k in hudless else 'I13'
        t.append('frame %d' % k)
        if k == 0:
            t.append('copy-buffer B3 -> B2 regions=1 first: 0 -> 0 size %d' % len(WEIGHTS))
        t.append('dispatch pipe-191-main.spv grid=%s dyn=[] s0.b0=r:Hmotion s0.b1=r:Hdepth s0.b128=rw:I2 '
                 's0.b256=buf6:B0+%d/80' % (g[0], DILATE))
        t.append('clear %s to 0x0 0x0 0xe3 0x1' % a)
        if spoil == 'extra':
            t.append('clear %s to 0x0 0x0 0xe3 0x1' % b)
        d = 'dispatch pipe-%d-main.spv grid=%s dyn=[] s0.b0=r:%s s0.b128=rw:%s s0.b256=buf6:B0+%d/%d'
        t.append(d % (192, g[1], 'I2', a, SPLAT[0], 64))
        t.append(d % (193, g[2], a, 'I9', FWDMV, 144))
        t.append(d % (192, g[3], 'I9', b, SPLAT[1], 64))
        t.append(d % (192, g[4], 'I2', a, SPLAT[2], 64))
        t.append('copy-image I2 -> I3 regions=1 %dx%d' % (wa, ha))
        history = 'I9' if spoil == 'binding' else 'I10'
        t.append('dispatch pipe-000-pass0.spv grid=%s dyn=[] s0.b0=buf7:B2+0/18446744073709551615 s0.b1=r:%s '
                 's0.b2=r:%s s0.b7=r:%s s0.b128=buf7:B1+0/18446744073709551615 s0.b129=rw:Hout s0.b256=buf6:B0+%d/80 '
                 's0.b257=buf6:B0+%d/1472' % (g[5], history, scene, ui, FRAME, TENSOR))
        t.append('copy-image %s -> I10 regions=1 %dx%d' % (scene, w, h))
    return '\n'.join(t) + '\n'


def tensor_block(size, seed=0):
    """The 1,472-byte tensor-size block of a recording: bytes that depend on the size (and the seed)."""
    return random.Random('tensor %dx%d:%d' % (size + (seed,))).randbytes(1472)


def recording(folder, size, seed=0, hudless=(), spoil=None):
    """Writes a recording at output size `size` into folder (made here) and returns its path as text."""
    folder = Path(folder)
    folder.mkdir(parents=True)
    (folder / 'trace.log').write_text(trace(size, seed, hudless=hudless, spoil=spoil))
    b0 = bytearray(4096)
    b0[TENSOR:TENSOR + 1472] = tensor_block(size, seed)
    for off, (amount, uv) in zip(SPLAT, ((1.0, 0), (0.5, 1), (0.5, 0))):
        struct.pack_into('<fi', b0, off + 16, amount, uv)
    (folder / 'buf-0.raw').write_bytes(b0)
    (folder / 'buf-2.raw').write_bytes(WEIGHTS)
    (folder / 'buf-4.raw').write_bytes(I12)
    for n, entry in PIPES:
        m = module(n)
        (folder / ('pipe-%03d-%s.spv' % (n, entry))).write_bytes(m)
        # the shader the recorded run compiled: the rewrite without the weights copy (an empty module is not rewritten)
        (folder / ('final-%03d.spv' % n)).write_bytes(pack_test.rewritten(m) if m == pack_test.FP8_PASS else m)
    return str(folder)


def pair(folder, size, seed=0, spoil=None):
    """A recording at `size` and its HUD-less recording, as describe takes them."""
    folder = Path(folder)
    return (recording(folder / ('%dx%d' % size), size, seed, spoil=spoil),
            recording(folder / ('%dx%d-hudless' % size), size, seed, hudless=HUDLESS_FRAMES, spoil=spoil))


def fake_dll(path, cap, seed=0, twice=(), drop=()):
    """A "DLL": random bytes around the modules of the recording at cap and its weights, in a random order. Objects are
    named 'p<n>' for pipeline n's module and 'weights'; each is there once, those in `twice` twice, those in `drop`
    not at all. Returns name -> offset of its first copy."""
    rng = random.Random('dll:%d' % seed)
    objs = [('p%d' % n, (Path(cap) / ('pipe-%03d-%s.spv' % (n, e))).read_bytes()) for n, e in PIPES]
    objs.append(('weights', (Path(cap) / 'buf-2.raw').read_bytes()))
    objs = [o for o in objs if o[0] not in drop] + [o for o in objs if o[0] in twice]
    rng.shuffle(objs)
    out, where = bytearray(rng.randbytes(rng.randint(0, 64))), {}
    for name, data in objs:
        where.setdefault(name, len(out))
        out += data + rng.randbytes(rng.randint(1, 64))
    Path(path).write_bytes(bytes(out))
    return where


def sized_name(name, size):
    """The name a file of mkpack.make_pack's one-size pack has in a pack with per-size plans."""
    return {'plan.txt': 'plan-%dx%d.txt' % size, 'tensor.bin': 'tensor-%dx%d.bin' % size}.get(name, name)


def sized_plan(text, size):
    """make_pack's plan.txt as the plan of a pack with per-size plans: the same lines, the tensor file named by size."""
    return text.replace(b'\nconst tensor tensor.bin\n', b'\nconst tensor tensor-%dx%d.bin\n' % size)


def random_sizes(rng, count):
    sizes = set()
    while len(sizes) < count:
        sizes.add((rng.randint(3, 4096), rng.randint(3, 4096)))
    return sorted(sizes)


def main():
    bad = 0

    def check(name, ok, detail=''):
        nonlocal bad
        if not ok:
            bad += 1
            print('FAIL: %s %s' % (name, detail))

    if describe is None:
        print('FAIL: tools/fsr4fi/describe.py cannot be imported')
        print('fsr4fi describe: 1 failures')
        return 1
    if not pack_test.rewrite_test.TOOLS:   # describe.describe builds the pack, and make_pack runs spirv-dis
        print('fsr4fi describe: SKIPPED, spirv-as, spirv-val or spirv-dis is not on PATH')
        return 77

    def refused(name, words, dll, recs):
        try:
            describe.describe(str(dll), recs)
        except describe.DescribeError as x:
            check(name, words in str(x), '(refused, but with: %s)' % x)
        else:
            check(name, False, '(described, expected a refusal)')

    rng = random.Random(4)
    with tempfile.TemporaryDirectory() as t:
        t = Path(t)
        for r in range(4):
            sizes = random_sizes(rng, 1 + r)
            recs = [pair(t / ('r%d' % r), s, seed=r) for s in sizes]
            dll = t / ('dll%d' % r)
            where = fake_dll(dll, recs[0][0], seed=r)
            desc = describe.describe(str(dll), recs)
            # the JSON file gives back the same description, and holds no module's or weight's bytes
            describe.write(desc, t / 'desc.json')
            text = (t / 'desc.json').read_text()
            check('round trip (%d sizes)' % len(sizes), json.loads(text) == desc)
            secret = [module(n).hex() for n, _ in PIPES] + [WEIGHTS.hex()]
            check('no module or weights bytes in the description', not any(s in text for s in secret))
            data = dll.read_bytes()
            check('dll', desc['dll'] == {'size': len(data), 'sha256': hashlib.sha256(data).hexdigest()}, desc['dll'])
            for n, _ in PIPES:
                p, m = desc['pipelines'].get(str(n), {}), module(n)
                check('pipeline %d where the DLL has it' % n, (p.get('offset'), p.get('length'), p.get('sha256')) ==
                      (where['p%d' % n], len(m), hashlib.sha256(m).hexdigest()), p)
            check('weights where the DLL has them', desc['weights'] == {
                'offset': where['weights'], 'length': len(WEIGHTS), 'sha256': hashlib.sha256(WEIGHTS).hexdigest()})
            check('1x1 image', desc['image'] == I12.hex())
            check('sizes', sorted(desc['sizes']) == sorted('%dx%d' % s for s in sizes), sorted(desc['sizes']))
            # each size's slots in the template rebuild the exact lines of that size's recording
            for (plain, hud), s in zip(recs, sizes):
                want = mkpack.material(plain, hud)['sizes'][s]['lists']
                check('lines of %dx%d rebuilt' % s, describe.lists_for(desc, s) == want)
            # every order of the recordings gives the same description
            orders = list(itertools.permutations(recs))
            for order in rng.sample(orders, min(len(orders), 6)):
                check('order of the recordings', describe.describe(str(dll), list(order)) == desc)
            # the pack hashes: the files make_pack makes from each recording on its own, named and planned by size
            names = set()
            for (plain, hud), s in zip(recs, sizes):
                out = t / 'mk'
                mkpack.make_pack(plain, str(out), hud)
                for f in sorted(out.iterdir()):
                    name, body = sized_name(f.name, s), f.read_bytes()
                    body = sized_plan(body, s) if f.name == 'plan.txt' else body
                    names.add(name)
                    check('pack hash of %s' % name, desc['pack'].get(name) == describe.pack_hash(name, body))
                shutil.rmtree(out)
            check('pack files', set(desc['pack']) == names, sorted(set(desc['pack']) ^ names))

        # generator word: a module that differs in word 2 alone hashes the same; any other word does not
        m = bytearray(module(191))
        h = describe.pack_hash('p191.spv', bytes(m))
        m[8] ^= 0x5a
        check('generator word not hashed', describe.pack_hash('p191.spv', bytes(m)) == h)
        m[12] ^= 1
        check('other words hashed', describe.pack_hash('p191.spv', bytes(m)) != h)
        check('other files hashed whole', describe.pack_hash('weights.bin', b'\0' * 12) !=
              describe.pack_hash('weights.bin', b'\0' * 8 + b'\1' + b'\0' * 3))

        # refusals: the DLL, then the recordings
        s1, s2 = (1920, 1080), (2560, 1440)
        base = [pair(t / 'b', s1), pair(t / 'b', s2)]
        for kind, kw, words in (('a missing shader', {'drop': ('p192',)}, "pipeline 192's shader is in the DLL file 0 "
                                 "times"),
                                ('a shader twice', {'twice': ('p191',)}, "pipeline 191's shader is in the DLL file 2 "
                                 "times"),
                                ('missing weights', {'drop': ('weights',)}, 'the weights are in the DLL file 0 times'),
                                ('weights twice', {'twice': ('weights',)}, 'the weights are in the DLL file 2 times')):
            fake_dll(t / 'bad.dll', base[0][0], **kw)
            refused(kind, words, t / 'bad.dll', base)
        fake_dll(t / 'good.dll', base[0][0])
        refused('no recording', 'no recording', t / 'good.dll', [])
        # A recording folder that lacks a file, or is not there: a refusal that names it, not a traceback.
        (t / 'empty-rec').mkdir()
        refused('an empty recording folder', 'empty-rec', t / 'good.dll', [str(t / 'empty-rec')])
        refused('a recording folder that is not there', 'no-such-rec', t / 'good.dll', [str(t / 'no-such-rec')])
        other = 0
        for name in sorted(os.listdir(base[0][0])):   # each file of a recording gone in turn
            cut = t / 'cut-rec'
            shutil.rmtree(cut, ignore_errors=True)
            shutil.copytree(base[0][0], cut)
            os.remove(cut / name)
            try:
                describe.describe(str(t / 'good.dll'), [(str(cut), base[0][1])])
            except describe.DescribeError as x:
                other += 'cut-rec' not in str(x)
            except Exception as x:   # noqa: BLE001 (what the test is for)
                other += 1
                print('      without %s: %s: %s' % (name, type(x).__name__, x))
        check('a recording without one of its files: refused by name, or described without it', other == 0, other)
        refused('a size twice', 'output size 1920x1080 is given twice', t / 'good.dll',
                [base[0], pair(t / 'twice', s1, seed=9)])
        for spoil, words in (('binding', 'differ in more than their grids and copy extents'),
                             ('extra', 'differ in more than their grids and copy extents'),
                             ('format', 'differ in more than their sizes'),
                             ('entry', 'pipelines differ')):
            refused('a recording whose %s differs' % spoil, words, t / 'good.dll',
                    [base[0], pair(t / spoil, s2, spoil=spoil)])
        refused('a size without its HUD-less recording', 'differ in more than their grids and copy extents',
                t / 'good.dll', [base[0], (base[1][0], None)])
        other = struct.pack('<5I', 0x07230203, 0x00010600, 0, 999, 0)      # another module for pipeline 192
        for name, data, words in (('pipe-192-main.spv', other, 'shaders differ'),
                                  ('buf-2.raw', WEIGHTS[::-1], 'weights differ'),
                                  ('buf-4.raw', b'\x7f\x00', '1x1 image differs')):
            odd = pair(t / ('odd-' + name), s2)
            for cap in odd:
                (Path(cap) / name).write_bytes(data)
            refused('recordings whose %s differs' % name, words, t / 'good.dll', [base[0], odd])
    print('fsr4fi describe: %d failures' % bad)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
