"""Compile the runtime's crash reporter and exercise the last lines a launcher receives."""

import argparse
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STUBS = r'''
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "platform/platform.h"

const int rt_game_version = 0;
const char rt_game_display[] = "3.2.0";
const char rt_port_version[] = "0.7.0+test";

void rt_logf(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
}
void rt_log_raw(const char *text, size_t size) { fwrite(text, 1, size, stderr); }
void rt_guest_dump(Cpu *cpu) {
    (void)cpu;
    for (int i = 0; i < 32; i++) rt_logf("  guest frame %d\n", i);
}
uint32_t plat_thread_id(void) { return 1; }
_Noreturn void plat_exit(int code) { exit(code); }
void plat_sleep_ms(uint32_t ms) { (void)ms; abort(); }
static int have_dump = 1;
const char *plat_crash_dump(void) { return have_dump ? "crash.dmp" : NULL; }
#ifdef _WIN32
uint32_t plat_mem_lazy_failure(uint64_t *addr) { (void)addr; return 0; }
#endif
Cpu *kern_cpu(void) { static Cpu cpu; return &cpu; }
static uint64_t lifted_function(uintptr_t rip) { (void)rip; return 0x5000; }
const char *ldr_describe(uint64_t addr, char *buf, int size) {
    snprintf(buf, size, "main+%#llx", (unsigned long long)addr);
    return buf;
}
'''
ENTRY = r'''
int main(int argc, char **argv) {
    int driver = argc > 1 && !strcmp(argv[1], "driver");
    have_dump = argc == 1 || strcmp(argv[1], "no-dump");
    PlatCrash crash = {
        .what = "access violation", .code = 0xc0000005u, .rip = 0x12345, .offset = 0x345,
        .access = 0, .addr = 0x38, .module = driver ? "driver.dll" : NULL,
    };
    crash_handler(&crash);
}
'''


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('--cc', required=True)
    args.add_argument('--out', type=Path, required=True)
    cfg = args.parse_args()
    cfg.out.mkdir(parents=True, exist_ok=True)
    source = (ROOT / 'runtime/main.c').read_text(encoding='utf-8')
    start = source.index('static void crash_handler(')
    stop = source.index('// ---- self-test:', start)
    c = cfg.out / 'crash_summary_test.c'
    c.write_text(STUBS + source[start:stop] + ENTRY, encoding='utf-8')
    exe = cfg.out / 'crash_summary_test.exe'
    subprocess.run([cfg.cc, '-std=gnu11', '-Wall', '-Wextra', '-Werror',
                    '-I', str(ROOT / 'runtime'), str(c), '-o', str(exe)], check=True)
    for flags, location, dump in (([], 'dkb+0x345, main+0x5000', True),
                                  (['driver'], 'driver.dll+0x345', True),
                                  (['no-dump'], 'dkb+0x345, main+0x5000', False)):
        result = subprocess.run([str(exe.resolve()), *flags], capture_output=True, text=True)
        assert result.returncode == 71, result
        lines = result.stderr.splitlines()
        assert lines[0].startswith('FATAL: access violation'), lines[0]
        expected = 'Crash summary: Bananza 3.2.0 (0.7.0+test), access violation (0xc0000005) at ' + location
        assert lines[-2 if dump else -1] == expected, lines[-4:]
        assert lines[-1].startswith('  minidump:') == dump, lines[-1]
    print('Crash code, build, module offset and lifted function survive a truncated log.')


if __name__ == '__main__':
    main()
