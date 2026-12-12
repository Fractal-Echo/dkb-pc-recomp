"""Fragment modules through the real spirv_output_components (runtime/spirv_out_components.c) and the real
target_wmask_with (runtime/vk_pipeline.c, cut out of the source). No Vulkan, GPU or game runs.

The scan must report exactly the components a module stores to when the module writes its outputs the way the
translator does (OpStore to the variable, or to an access chain with one constant index), and every component whenever
it meets something else: a variable index, a copy, an initializer, a Component decoration, two variables at one
Location, a type it does not describe, a module it cannot read. Random modules are compared with the mask their own
description gives. The well-formed inputs are checked with spirv-val, so the cases are real SPIR-V.

The case table (issue #524: a shader that stores two of four channels of a target):

    stores in the module                      expected nibble
    whole variable                            f
    components 1 and 2 only                   6      (the Freezer Layer frost shader's output 1)
    all four, one at a time                   f
    none                                      0
    none, chains only loaded                  0
    variable index / copy / initializer       f
    Component decoration, two variables       f
    vec2, component 0                         d      (the type has no components 2 and 3: left set)
    scalar stored / never stored              f / e
    integer vector, components 0 and 3        9
    Location 8 and above, built-ins           ignored
    truncated, zero-length, wrong magic       ffffffff
"""
import argparse
from pathlib import Path
import random
import struct
import subprocess
import unittest

from nvn2_compute_c0_test import function

ROOT = Path(__file__).resolve().parents[1]
ALL = 0xffffffff


def instr(op, *words):
    return [(len(words) + 1) << 16 | op, *words]


class Out:
    """One Output variable: its Location, component count and the uses the entry point makes of it, in order.

    uses: 'whole', ('comp', c), ('load', c), ('dyn',), ('copy',), ('modf', c). expected() is the reference: the mask a
    reader of this description would write down.
    """
    def __init__(self, loc, comps=4, uses=(), integer=False, init=False, component=False, builtin=False):
        self.loc, self.comps, self.uses = loc, comps, list(uses)
        self.integer, self.init, self.component, self.builtin = integer, init, component, builtin

    def expected(self):
        beyond = 0xf & ~((1 << self.comps) - 1)
        if self.init or self.component or any(u == 'whole' or u[0] in ('dyn', 'copy', 'modf') for u in self.uses):
            return 0xf
        return beyond | sum({1 << u[1] for u in self.uses if u[0] == 'comp'})


def expected(outs):
    mask, seen = ALL, {}
    for o in outs:
        if o.builtin or o.loc >= 8:
            continue
        seen.setdefault(o.loc, []).append(o)
    for loc, group in seen.items():
        nibble = 0xf if len(group) > 1 else group[0].expected()
        mask = mask & ~(0xf << 4 * loc) | nibble << 4 * loc
    return mask


def module(outs):
    """A fragment module with the Output variables of outs. Ids are handed out in order; the bound is exact."""
    next_id = [1]

    def new():
        next_id[0] += 1
        return next_id[0] - 1

    MAIN, VOID, FN, FLOAT, INT, PTR_FN_INT, ENTRY, DYN, GLSL = (new() for _ in range(9))
    zero_f, zero_i = new(), new()
    index = [new() for _ in range(4)]
    vec = {(False, 1): FLOAT, (True, 1): INT}
    types, consts, decos, variables, body = [], [], [], [], []
    ptr = {}

    def type_of(integer, comps):
        if (integer, comps) not in vec:
            vec[(integer, comps)] = new()
            types.extend(instr(23, vec[(integer, comps)], INT if integer else FLOAT, comps))
        return vec[(integer, comps)]

    def pointer(storage, t):
        if (storage, t) not in ptr:
            ptr[(storage, t)] = new()
            types.extend(instr(32, ptr[(storage, t)], storage, t))
        return ptr[(storage, t)]

    def null(t):
        c = new()
        consts.extend(instr(46, t, c))                     # OpConstantNull
        return c

    interface = []
    for o in outs:
        var = new()
        interface.append(var)
        t = type_of(o.integer, o.comps)
        scalar = INT if o.integer else FLOAT
        if o.builtin:
            decos.extend(instr(71, var, 11, 22))           # BuiltIn FragDepth
        else:
            decos.extend(instr(71, var, 30, o.loc))        # Location
            if o.component:
                decos.extend(instr(71, var, 31, 0))        # Component 0
        variables.extend(instr(59, pointer(3, t), var, 3, *([null(t)] if o.init else [])))
        for use in o.uses:
            if use == 'whole':
                body.extend(instr(62, var, null(t)))       # OpStore
            elif use[0] in ('comp', 'load'):
                chain = new()
                if o.comps == 1:                           # a scalar has no chain: store or load the variable itself
                    body.extend(instr(62, var, zero_i if o.integer else zero_f) if use[0] == 'comp'
                                else instr(61, scalar, chain, var))
                    continue
                body.extend(instr(65, pointer(3, scalar), chain, var, index[use[1]]))   # OpAccessChain
                body.extend(instr(62, chain, zero_i if o.integer else zero_f) if use[0] == 'comp'
                            else instr(61, scalar, new(), chain))                        # OpStore / OpLoad
            elif use[0] == 'dyn':
                loaded, chain = new(), new()
                body.extend(instr(61, INT, loaded, DYN))
                body.extend(instr(65, pointer(3, scalar), chain, var, loaded))
                body.extend(instr(62, chain, zero_i if o.integer else zero_f))
            elif use[0] == 'modf':                         # GLSL.std.450 Modf writes its whole part through a pointer
                chain = new()
                body.extend(instr(65, pointer(3, FLOAT), chain, var, index[use[1]]))
                body.extend(instr(12, FLOAT, new(), GLSL, 35, zero_f, chain))
            elif use[0] == 'copy':
                private = new()
                variables.extend(instr(59, pointer(6, t), private, 6))
                body.extend(instr(63, var, private))       # OpCopyMemory
    w = [0x07230203, 0x00010300, 0, 0, 0]
    w += instr(17, 1)                                      # OpCapability Shader
    w += instr(11, GLSL, 0x4c534c47, 0x6474732e, 0x3035342e, 0)   # OpExtInstImport "GLSL.std.450"
    w += instr(14, 0, 1)                                   # OpMemoryModel Logical GLSL450
    w += instr(15, 4, MAIN, 0x6e69616d, 0, *interface)     # OpEntryPoint Fragment "main"
    w += instr(16, MAIN, 7)                                # OriginUpperLeft
    if any(o.builtin for o in outs):
        w += instr(16, MAIN, 12)                           # DepthReplacing
    w += decos
    w += instr(19, VOID) + instr(33, FN, VOID) + instr(22, FLOAT, 32) + instr(21, INT, 32, 1)
    w += instr(32, PTR_FN_INT, 7, INT)
    w += instr(43, FLOAT, zero_f, 0) + instr(43, INT, zero_i, 0)
    for c, i in enumerate(index):
        w += instr(43, INT, i, c)
    w += types + consts + variables
    w += instr(54, VOID, MAIN, 0, FN) + instr(248, ENTRY) + instr(59, PTR_FN_INT, DYN, 7)
    w += body + instr(253) + instr(56)                     # OpReturn, OpFunctionEnd
    w[3] = next_id[0]
    return w


WMASK_FIXTURE = r'''
#include <stdint.h>
#include <stdio.h>
typedef struct { struct { uint32_t mask; } chmask; const void *fs; } VkPipeState;
@WMASK@
int main(void) {
    static const int stage;
    unsigned failures = 0;
    for (uint32_t ch = 0; ch < 16; ch++)
        for (uint32_t oc = 0; oc < 16; oc++)
            for (int i = 0; i < 8; i++)
                for (int in_map = 0; in_map < 2; in_map++)
                    for (int fs = 0; fs < 2; fs++)
                        for (int src1 = 0; src1 < 2; src1++) {
                            // Every other target has the opposite bits, so a shift by the wrong target shows.
                            uint32_t others = ~(0xfu << 4 * i);
                            VkPipeState s = {{(ch << 4 * i) | (~(ch * 0x11111111u) & others)}, fs ? &stage : 0};
                            uint32_t comps = (oc << 4 * i) | (~(oc * 0x11111111u) & others);
                            uint32_t om = in_map ? 1u << i : ~(1u << i) & 0xffu;
                            uint32_t want = ch;
                            if (fs && !in_map) want = 0;
                            if (fs) want &= oc;
                            if (i == 1 && src1) want = 0;
                            uint32_t got = target_wmask_with(&s, i, om, comps, src1);
                            if (got != want && failures++ < 8)
                                fprintf(stderr, "FAIL ch %x oc %x target %d in_map %d fs %d src1 %d: %x, want %x\n",
                                        ch, oc, i, in_map, fs, src1, got, want);
                        }
    printf("target_wmask_with: %u failures\n", failures);
    return failures != 0;
}
'''


class OutComponents(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        args.out.mkdir(parents=True, exist_ok=True)
        harness = args.out / 'harness.c'
        harness.write_text(r'''#include <stdio.h>
#include <stdlib.h>
#include "spirv_out_components.h"
int main(int argc, char **argv) {
    if (argc != 2) return 2;
    static uint32_t w[1 << 20];
    FILE *f = fopen(argv[1], "rb");
    if (!f) return 2;
    size_t n = fread(w, 4, 1 << 20, f);
    fclose(f);
    printf("%08x\n", spirv_output_components(n ? w : NULL, n));
    return 0;
}
''', encoding='utf-8')
        cls.exe = args.out / 'harness.exe'
        subprocess.run([str(args.cc), '-O1', '-Wall', '-Wextra', '-Werror', '-I', str(ROOT / 'runtime'), str(harness),
                        str(ROOT / 'runtime/spirv_out_components.c'), '-o', str(cls.exe)], check=True,
                       capture_output=True, text=True, timeout=120)

    def scan(self, name, words, valid=True):
        src = args.out / (name + '.spv')
        src.write_bytes(struct.pack(f'<{len(words)}I', *words))
        if valid:
            check = subprocess.run([str(args.spirv_val), '--target-env', 'vulkan1.1', str(src)], capture_output=True,
                                   text=True, timeout=30)
            self.assertEqual(check.returncode, 0, name + ': ' + check.stdout + check.stderr)
        run = subprocess.run([str(self.exe), str(src)], capture_output=True, text=True, timeout=30)
        self.assertEqual(run.returncode, 0, run.stderr)
        return int(run.stdout, 16)

    def check(self, name, outs, want=None):
        if want is not None:
            self.assertEqual(f'{expected(outs):08x}', f'{want:08x}', name + ': the reference and the table disagree')
        self.assertEqual(f'{self.scan(name, module(outs)):08x}', f'{expected(outs):08x}', name)

    def test_a_whole_store_writes_every_component(self):
        self.check('whole', [Out(0, uses=['whole'])], ALL)

    def test_two_of_four_components(self):
        self.check('frost', [Out(0, uses=['whole']), Out(1, uses=[('comp', 1), ('comp', 2)])], 0xffffff6f)

    def test_four_component_stores_write_every_component(self):
        self.check('four', [Out(0, uses=[('comp', c) for c in (3, 1, 0, 2)])], ALL)

    def test_an_output_never_stored_writes_nothing(self):
        self.check('none', [Out(2)], 0xfffff0ff)
        self.check('loads', [Out(2, uses=[('load', 0), ('load', 3)])], 0xfffff0ff)

    def test_a_load_does_not_hide_a_store(self):
        self.check('mixed', [Out(0, uses=[('load', 1), ('comp', 3), ('load', 3)])], 0xfffffff8)

    def test_uses_the_scan_does_not_follow_count_as_written(self):
        self.check('dynamic', [Out(0, uses=[('dyn',)])], ALL)
        self.check('copy', [Out(0, uses=[('copy',)])], ALL)
        self.check('initializer', [Out(0, init=True)], ALL)
        self.check('component', [Out(0, comps=2, component=True, uses=[('comp', 0)])], ALL)
        self.check('partial_then_dynamic', [Out(3, uses=[('comp', 0), ('dyn',)])], ALL)
        self.check('modf', [Out(0, uses=[('modf', 2)])], ALL)

    def test_two_variables_at_one_location_count_as_written(self):
        self.assertEqual(self.scan('twice', module([Out(1), Out(1, uses=[('comp', 0)])]), valid=False), ALL)

    def test_small_types_keep_the_components_they_lack(self):
        self.check('vec2', [Out(0, comps=2, uses=[('comp', 0)])], 0xfffffffd)
        self.check('vec3_none', [Out(0, comps=3)], 0xfffffff8)
        self.check('scalar', [Out(0, comps=1, uses=[('comp', 0)])], ALL)
        self.check('scalar_none', [Out(0, comps=1)], 0xfffffffe)
        self.check('scalar_loaded', [Out(0, comps=1, uses=[('load', 0)])], 0xfffffffe)

    def test_integer_outputs(self):
        self.check('integer', [Out(4, integer=True, uses=[('comp', 0), ('comp', 3)])], 0xfff9ffff)

    def test_locations_past_the_targets_and_builtins_are_ignored(self):
        self.check('high', [Out(8), Out(31, uses=[('comp', 1)]), Out(7, uses=[('comp', 2)])], 0x4fffffff)
        self.check('depth', [Out(0, comps=1, builtin=True, uses=[('comp', 0)]), Out(0, uses=[('comp', 1)])], 0xfffffff2)

    def test_each_location_is_its_own(self):
        outs = [Out(loc, uses=[('comp', loc % 4)]) for loc in range(8)]
        self.check('eight', outs, 0x84218421)

    def test_modules_it_cannot_read_count_as_written(self):
        good = module([Out(0)])
        self.assertEqual(self.scan('good', good), 0xfffffff0)
        self.assertEqual(self.scan('empty', [], valid=False), ALL)
        self.assertEqual(self.scan('header_only', good[:5], valid=False), 0xffffffff)
        self.assertEqual(self.scan('magic', [0x03022307] + good[1:], valid=False), ALL)
        self.assertEqual(self.scan('bound_zero', good[:3] + [0] + good[4:], valid=False), ALL)
        self.assertEqual(self.scan('bound_huge', good[:3] + [1 << 21] + good[4:], valid=False), ALL)
        self.assertEqual(self.scan('truncated', good[:-3], valid=False), ALL)
        zero_len = list(good)
        zero_len[5] &= 0xffff                                  # the first instruction claims no words
        self.assertEqual(self.scan('zero_length', zero_len, valid=False), ALL)

    def test_a_literal_equal_to_an_id_is_not_a_use(self):
        # Enough outputs that their ids pass 32, the width literal of the scalar types, and the small index constants.
        outs = [Out(loc, uses=[('comp', 1), ('load', 0)]) for loc in range(8)]
        words = module(outs)
        self.assertGreater(words[3], 40)
        self.assertEqual(f"{self.scan('literals', words):08x}", '22222222')

    def test_ids_past_the_bound_are_not_read(self):
        words = module([Out(0, uses=[('comp', 1)])])
        words[3] = 12                                          # the variable's id is past this bound: no variable seen
        self.assertEqual(self.scan('low_bound', words, valid=False), ALL)

    def test_random_modules_match_their_description(self):
        rng = random.Random(524)
        for case in range(300):
            outs = []
            for loc in rng.sample(range(10), rng.randint(1, 6)):
                comps, integer = rng.choice((1, 2, 3, 4, 4, 4)), rng.random() < 0.2
                rare = ['whole', 'dyn', 'copy', 'modf'] if rng.random() < 0.15 else []
                kinds = ['comp', 'comp', 'comp', 'load', 'load'] + rare
                uses = []
                for _ in range(rng.randint(0, 6)):
                    kind = rng.choice(kinds)
                    if kind == 'whole':
                        uses.append('whole')
                    elif kind in ('dyn', 'copy'):
                        if comps > 1 or kind == 'copy':
                            uses.append((kind,))
                    elif kind == 'modf':
                        if comps > 1 and not integer:
                            uses.append((kind, rng.randrange(comps)))
                    else:
                        uses.append((kind, rng.randrange(comps)))
                outs.append(Out(loc, comps, uses, integer=integer, init=rng.random() < 0.05))
            got = self.scan('random', module(outs), valid=case < 40)
            self.assertEqual(f'{got:08x}', f'{expected(outs):08x}',
                             f'case {case}: ' + '; '.join(f'{o.loc}/{o.comps}: {o.uses} init {o.init}' for o in outs))

    def test_the_write_mask_takes_the_components(self):
        source = (ROOT / 'runtime/vk_pipeline.c').read_text(encoding='utf-8')
        fixture = args.out / 'wmask.c'
        wmask = function(source, 'static inline uint32_t target_wmask_with(')
        fixture.write_text(WMASK_FIXTURE.replace('@WMASK@', wmask), encoding='utf-8')
        exe = args.out / 'wmask.exe'
        subprocess.run([str(args.cc), '-O1', '-Wall', '-Wextra', '-Werror', str(fixture), '-o', str(exe)], check=True,
                       capture_output=True, text=True, timeout=120)
        run = subprocess.run([str(exe)], capture_output=True, text=True, timeout=30)
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cc', type=Path, required=True)
    parser.add_argument('--spirv-val', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args, rest = parser.parse_known_args()
    raise SystemExit(not unittest.main(argv=[__file__] + rest, exit=False).result.wasSuccessful())
