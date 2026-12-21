"""Offline unit tests for Reflex 2 math/ABI (runtime/reflex2_math.h) and Reflex 1/2 exclusion (runtime/vk_reflex.c).

Usage: python tests/reflex2_test.py --cc <clang>
"""
import argparse
import os
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def check_reflex_mutual_exclusion(cc, out):
    src = (ROOT / 'runtime/vk_reflex.c').read_text(encoding='utf-8')
    m = re.search(r'(static\s+int\s+wanted_mode\s*\(\s*void\s*\)\s*\{.*?\n\})', src, flags=re.S)
    assert m, 'wanted_mode(void) not found in runtime/vk_reflex.c'
    harness = (
        '#include <assert.h>\n'
        '#include <string.h>\n'
        'static int g_cfg_reflex, g_r2, g_logs;\n'
        'static int cfg_int(const char *k) { assert(strcmp(k, "DKB_REFLEX") == 0); return g_cfg_reflex; }\n'
        'static int vk_reflex2_wanted(void) { return g_r2; }\n'
        'static void rt_log(const char *fmt, ...) { (void)fmt; g_logs++; }\n'
        + m.group(1) + '\n'
        'int main(void) {\n'
        '    g_cfg_reflex = 0; g_r2 = 0; assert(wanted_mode() == 0);\n'
        '    g_cfg_reflex = 1; g_r2 = 0; assert(wanted_mode() == 1);\n'
        '    g_cfg_reflex = 2; g_r2 = 0; assert(wanted_mode() == 2);\n'
        '    g_cfg_reflex = 5; g_r2 = 0; assert(wanted_mode() == 2);\n'
        '    g_cfg_reflex = -1; g_r2 = 0; assert(wanted_mode() == 0);\n'
        '    g_cfg_reflex = 1; g_r2 = 1; assert(wanted_mode() == 0);\n'
        '    g_cfg_reflex = 2; g_r2 = 1; assert(wanted_mode() == 0);\n'
        '    assert(g_logs == 1);\n'
        '    return 0;\n'
        '}\n'
    )
    c_path = out / 'wanted_mode_test.c'
    exe_path = out / 'wanted_mode_test.exe'
    c_path.write_text(harness, encoding='utf-8')
    subprocess.run([cc, '-std=gnu11', '-O2', '-Wall', '-Wextra', '-Werror', str(c_path), '-o', str(exe_path)],
                   check=True)
    subprocess.run([str(exe_path)], check=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--cc', required=True)
    args = ap.parse_args()
    out = ROOT / 'build/tests/reflex2'
    out.mkdir(parents=True, exist_ok=True)
    check_reflex_mutual_exclusion(args.cc, out)
    extra = [] if os.name == 'nt' else ['-lm']
    for opt in ('-O0', '-O2'):
        exe = out / f'reflex2-{opt[1:]}.exe'
        subprocess.run([args.cc, '-std=gnu11', opt, '-Wall', '-Wextra', '-Werror', '-I', str(ROOT / 'runtime'),
                        str(ROOT / 'tests/reflex2_test.c'), *extra, '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
