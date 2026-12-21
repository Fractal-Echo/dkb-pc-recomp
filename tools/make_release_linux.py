"""Assemble the Linux release folder of docs/installer.md ("Linux release") and pack it as an AppImage.

    .venv/bin/python tools/make_release_linux.py --out build/release/TotK-Setup-linux \\
        [--appimage build/release/TotK-Setup-x86_64.AppImage]
    .venv/bin/python tools/make_release_linux.py --out build/release/TotK-Setup-linux --prove
    .venv/bin/python tools/make_release_linux.py --game dkb --out build/release/DKB-Setup-linux \\
        [--appimage build/release/DKB-Setup-x86_64.AppImage]

The same model as the Windows release (tools/make_release.py, whose download cache, unpacking and checks this reuses): the
folder carries the setup and a toolchain, never game code; the player's machine builds the game. Everything that runs on
the player's machine is built against the Steam Runtime 3 "sniper" SDK sysroot (glibc 2.31), so the AppImage and the
game it builds run on SteamOS and on any distribution at least as new. Needs network access on the first run, make,
the .NET 10 SDK and Python 3.12+ with Pillow (.venv). The folder holds:

    python/    python-build-standalone 3.14 (with tkinter) + the packages of tools/requirements-installer.txt; a .pth
               file puts the folder, tools/ and recomp/ on sys.path
    llvm/      LLVM 23 (clang, lld, llvm-ar, the clang resource headers) and llvm/sysroot: the files of the sniper SDK
               sysroot the game's compile and link read, nothing else (recorded while building the runtime library)
    runtime/   libdkbrt.a (build_game.py --make-runtime-lib --sysroot), the runtime headers, romfs.c, patches.c and
               ov_zstd.c (compiled per install), totk.png (the window icon), deps/ (Vulkan headers 1.4.363, VMA, zstd
               built static; SDL3, Opus and libvpx come from the sysroot)
    bin/       dkb_xlate (+ .id), hactool, ninja, libSDL3.so.0 (the sysroot's; the game finds it beside itself);
               --game dkb: spirv-as and spirv-dis (SPIRV-Tools, built here from the pinned source; needs cmake), with
               which setup makes the FSR 4 frame generation pack (installer/fsr4fi.py)
    recomp/, tools/, data/, installer/, licenses/, THIRD_PARTY_NOTICES.md, dkb.ini.example, VERSION
    AppRun, totk-setup.desktop, totk-setup.png   the AppImage entry: python/bin/python3 -m installer.gui
    setup.sh, play.sh                             the same entry for the unpacked folder (--tarball); play.sh = --play

--appimage packs the folder with appimagetool and the static type-2 runtime (no libfuse2 on the host). --tarball packs
the same folder as a .tar.gz, for a launcher that cannot mount an AppImage (a Flatpak sandbox, #402); the release
workflow no longer publishes it, only the AppImage. --prove compiles
the generated C and links build/release-linux-check/dkb with the folder's tools only, then runs the probes beside it.
Like tools/make_release.py, both need one game version extracted and lifted first (generated/v121, else v143).

The folder contains nothing derived from the game: check_content runs over it before the script finishes, then the
folder's own python runs a check-only installer pass and the window's --selftest.

The folder is built for the machine the script runs on: x86-64, or AArch64 (DKB-Setup-...-aarch64.AppImage, built on an
arm64 machine, the CI's ubuntu-24.04-arm). Valve publishes no sniper SDK for AArch64, so there the same glibc 2.31 comes
from Debian 11 (bullseye) arm64 (bullseye_sysroot): the packages of BULLSEYE_SEEDS and the libraries and headers they
depend on, from pinned archive.debian.org indexes, each .deb checked against its index; SDL3 (which bullseye lacks) built
from source into it; a link-time libvulkan.so in place of bullseye's 1.2.162 loader, which lacks the 1.3 core the runtime
calls. Adapted from mkw-recomp @ 5a970521 tools/build/sysroot.py (MIT, THIRD_PARTY_NOTICES.md).
"""
import argparse
import lzma
import os
import platform
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build_game  # noqa: E402
import make_release as mr  # noqa: E402

ROOT = mr.ROOT
MAIN_ROOT = mr.MAIN_ROOT
WORK = mr.WORK
CHECK = MAIN_ROOT / 'build' / 'release-linux-check'

# --game: two folders of the same model (python/, llvm/, the sysroot and the translator are shared); the entry and the
# runtime library differ. mr.GAMES (tools/make_release.py) has the lifted version and the name of each game.
GAMES = {'totk': dict(icon='totk', title='TotK Recomp Setup',
                      comment='Builds Tears of the Kingdom for this PC from your own game files'),
         'dkb': dict(icon='dkb', title='DKB Recomp Setup',
                     comment='Builds Donkey Kong Bananza for this PC from your own dump')}
GAME = 'totk'
STUB = False
STUB_GEN = None

# The machine the folder is built on and for: the pins below, the sysroot and every --target follow it.
ARCH = 'aarch64' if platform.machine().lower() in ('aarch64', 'arm64') else 'x86_64'
TRIPLE = f'{ARCH}-linux-gnu'
ARM = ARCH == 'aarch64'

LLVM_VERSION = '23.1.4'
LLVM_MAJOR = LLVM_VERSION.split('.')[0]
LLVM_TOP = f'LLVM-{LLVM_VERSION}-Linux-{"ARM64" if ARM else "X64"}'
SNIPER = '3.0.20261021.266025'
SNIPER_URL = 'https://repo.steampowered.com/steamrt-images-sniper/snapshots'
# spirv-as and spirv-dis for the FSR 4 frame generation pack (tools/fsr4fi/static.py): the release of the spirv-as the
# description in tools/fsr4fi/desc/ was made with, and the SPIRV-Headers commit that release's DEPS file names.
SPIRV_TOOLS_VERSION = '2026.1'
SPIRV_HEADERS_COMMIT = '04f10f650d514df88b76d25e83db360142c7b174'
PINS = {
    'llvm-linux': (f'https://github.com/llvm/llvm-project/releases/download/llvmorg-{LLVM_VERSION}/{LLVM_TOP}.tar.xz',
                   '9b27cf263d711aa6ebfd4045ab241d947bd09b3cd19ffa5728f48a80c9eb3a91' if ARM else
                   '25d814fda50d5fb0084b42be09605d8b1595d49d5e2e03a3345d7e112ff6f9f3'),
    'llvm-license': (f'https://raw.githubusercontent.com/llvm/llvm-project/llvmorg-{LLVM_VERSION}/llvm/LICENSE.TXT',
                     '8d85c1057d742e597985c7d4e6320b015a9139385cff4cbae06ffc0ebe89afee'),   # the binary release carries none
    'sniper-sdk': (f'{SNIPER_URL}/{SNIPER}/com.valvesoftware.SteamRuntime.Sdk-amd64%2Ci386-sniper-sysroot.tar.gz',
                   '8f71947035f97925a311b2ed753f22efcf2f13d6f1631945b8e537f8903ce2cf'),
    'python-linux': ('https://github.com/astral-sh/python-build-standalone/releases/download/20261026/'
                     f'cpython-3.14.10%2B20261026-{ARCH}-unknown-linux-gnu-install_only.tar.gz',
                     'dcc31ce7b9ddbbffac160da7fff0cc069054f43eca52382a7d0eebf94e985b88' if ARM else
                     '1b38024924eb7f4cf0cab45d7b871d1f1991354190fccd2625ac7529a43786e2'),
    # GitHub regenerated this tag's archive by 12 Dec 2026 with new compression: its files are byte for byte those of
    # git archive of core-9-0-4 (b68a3762), only the tarball's hash changed.
    'tcl-linux-src': ('https://github.com/tcltk/tcl/archive/refs/tags/core-9-0-4.tar.gz',
                      'fa2eb37e131e52bc8421d069f6ba755c81955b6bb8c42a2576369f0100c75c10'),
    'tk-linux-src': ('https://github.com/tcltk/tk/archive/refs/tags/core-9-0-4.tar.gz',
                     'ab9bd89fcff2e1248b7a9c097035f817fa0725285028c95686fdb92db65bc148'),
    'ninja-linux': ('https://github.com/ninja-build/ninja/releases/download/v1.13.2/'
                    + ('ninja-linux-aarch64.zip' if ARM else 'ninja-linux.zip'),
                    'fd2cacc8050a7f12a16a2e48f9e06fca5c14fc4c2bee2babb67b58be17a607fc' if ARM else
                    '5749cbc4e668273514150a80e387a957f933c6ed3f5f11e03fb30955e2bbead6'),
    'zstd-src': ('https://github.com/facebook/zstd/releases/download/v1.5.7/zstd-1.5.7.tar.gz',
                 'eb33e51f49a15e023950cd7825ca74a4a2b43db8354825ac24fc1b7ee09e6fa3'),
    'vulkan-headers-src': ('https://github.com/KhronosGroup/Vulkan-Headers/archive/refs/tags/v1.4.363.tar.gz',
                           'cbaf687d3c59b9666fe080e7f8396b6b4f4d344a768ee6b337c59852f4526b68'),
    'vma-header': build_game.VMA_FETCH,
    'spirv-tools-src': (f'https://github.com/KhronosGroup/SPIRV-Tools/archive/refs/tags/v{SPIRV_TOOLS_VERSION}.tar.gz',
                        '35dc16cf2dc64be5b6bbbe86d210e6f4a82b070cffd751605a3365cd8bce2d7e'),
    'spirv-headers-src': (f'https://github.com/KhronosGroup/SPIRV-Headers/archive/{SPIRV_HEADERS_COMMIT}.tar.gz',
                          '1b220e3eec1714f0451b0e3652979bd280edf10893f617837b88e6359a804ded'),
    # appimagetool and the type-2 runtime from release tags, not "continuous", whose uploads change under the same
    # URL and would stop the build at the hash check
    'appimagetool': (f'https://github.com/AppImage/appimagetool/releases/download/1.9.1/appimagetool-{ARCH}.AppImage',
                     'f0837e7448a0c1e4e650a93bb3e85802546e60654ef287576f46c71c126a9158' if ARM else
                     'ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0'),
    'appimage-runtime': (f'https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-{ARCH}',
                         '00cbdfcf917cc6c0ff6d3347d59e0ca1f7f45a6df1a428a0d6d8a78664d87444' if ARM else
                         '2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d'),
    # AArch64 only (bullseye_sysroot; its SDL3 is tools/make_release.py's sdl3-src): the Debian 11 arm64 package
    # indexes in their final state (11.11 and the last security updates)
    'bullseye-main-arm64': ('https://archive.debian.org/debian/dists/bullseye/main/binary-arm64/Packages.xz',
                            '71a52585dc5ca78e5d682e13fc702a077c2b14355bce020ab0ff94e4ef84107a'),
    'bullseye-security-arm64': ('https://archive.debian.org/debian-security/dists/bullseye-security/main/binary-arm64/'
                                'Packages.xz',
                                '5624f634ddd2daa0ac2c32dfd3baf289a1d7a5e46cee1edf58735b0d7340bdae'),
}
mr.PINS.update(PINS)   # one cache (toolchain/release-dl) and one fetch for both releases

# What clang, lld and the runtime build need from the LLVM release (the rest of its 8 GB stays packed).
LLVM_MEMBERS = [f'bin/clang-{LLVM_MAJOR}', 'bin/clang', 'bin/clang++', 'bin/lld', 'bin/ld.lld', 'bin/llvm-ar',
                'bin/llvm-ranlib', 'bin/llvm-objcopy', 'bin/llvm-strip', f'lib/clang/{LLVM_MAJOR}/include']
# The parts of the sniper SDK a C/C++ compile and link for x86_64 can read.
SNIPER_MEMBERS = ['usr/include', 'usr/share/pkgconfig', 'usr/lib/x86_64-linux-gnu', 'usr/lib/gcc/x86_64-linux-gnu',
                  'lib/x86_64-linux-gnu', 'lib64', 'usr/share/doc/libsdl3-0', 'usr/share/doc/libopus0',
                  'usr/share/doc/libvpx6', 'usr/share/doc/libc6', 'usr/share/doc/gcc-10-base',
                  'usr/share/doc/libvulkan1',
                  'usr/share/doc/libxft2', 'usr/share/doc/libxrender1']
# glibc's link libraries and their scripts (lib<name>.so, .a, _nonshared.a), and the GCC runtime pieces clang links.
GLIBC_LIBS = ['c', 'm', 'mvec', 'dl', 'pthread', 'rt', 'util']
GCC_LIBS = {'libgcc.a', 'libgcc_eh.a', 'libgcc_s.so', 'libstdc++.a', 'libsupc++.a'}
# The libraries of a release link (build_game.py LINK_LIBS with --deps: Opus, libvpx and zstd static).
RELEASE_LIBS = ['-lvulkan', '-lSDL3', '-l:libopus.a', '-l:libvpx.a', '-l:libzstd.a', '-l:libstdc++.a', '-lm',
                '-lpthread', '-ldl']


def run(cmd, **kw):
    return mr.run(cmd, **kw)


def tar_extract(name, dest, members, strip=0):
    """Extract only members (path prefixes inside the archive) of a pinned tarball with the system tar, once."""
    stamp = dest / '.unpacked'
    if stamp.is_file():
        return dest
    shutil.rmtree(dest, ignore_errors=True)
    dest.mkdir(parents=True)
    path = mr.fetch(name)
    t0 = time.time()
    run(['tar', '-xf', path, '-C', dest, f'--strip-components={strip}', '--wildcards', '--no-wildcards-match-slash',
         *members])
    print(f'{name}: unpacked in {time.time() - t0:.0f} s')
    stamp.write_text('')
    return dest


# ---- llvm/ and the sysroot -------------------------------------------------------------------------------------------

def build_llvm(out):
    src = tar_extract('llvm-linux', WORK / f'llvm-linux-{ARCH}', [f'{LLVM_TOP}/{m}' for m in LLVM_MEMBERS], strip=1)
    dst = out / 'llvm'
    shutil.copytree(src, dst, symlinks=True, ignore=shutil.ignore_patterns('.unpacked'))
    strip(dst / 'bin', dst / 'bin' / 'llvm-strip')
    r = subprocess.run([str(dst / 'bin' / 'clang'), '--version'], capture_output=True, text=True)
    if r.returncode:
        sys.exit(f'{dst / "bin" / "clang"} does not start:\n{r.stderr}')
    print(r.stdout.splitlines()[0])
    return dst


def strip(where, tool):
    """Drop the debug symbols of the ELF files under where (the LLVM and Python releases ship them: clang 270 MB)."""
    for p in sorted(where.rglob('*')):
        if p.is_file() and not p.is_symlink() and p.read_bytes()[:4] == b'\x7fELF':
            subprocess.run([str(tool), '--strip-unneeded', str(p)], check=True)


def full_sysroot(llvm):
    """The sniper SDK's x86_64 compile and link files in toolchain/release-work/sniper, absolute symlinks made relative
    (the SDK points some at /lib and /usr/lib, which outside its container are the host's). AArch64: bullseye_sysroot."""
    if ARM:
        return bullseye_sysroot(llvm)
    root = WORK / 'sniper'
    if (root / '.relinked').is_file() and (root / 'usr/share/doc/libxft2/copyright').is_file():
        return root
    # Older cached SDK extractions omitted the font libraries' architecture-independent pkg-config files and the
    # libXft and libXrender copyright files.
    (root / '.unpacked').unlink(missing_ok=True)
    tar_extract('sniper-sdk', root, SNIPER_MEMBERS)
    for p in root.rglob('*'):
        if p.is_symlink() and os.readlink(p).startswith('/'):
            target = root / os.readlink(p).lstrip('/')
            p.unlink()
            p.symlink_to(os.path.relpath(target, p.parent))
    (root / '.relinked').write_text('')
    return root


def sysroot_cc(llvm, sysroot):
    return f'{llvm / "bin" / "clang"} --target={TRIPLE} --sysroot={sysroot} -fuse-ld=lld'


# ---- AArch64: the Debian 11 sysroot ------------------------------------------------------------------------------------
# Adapted from mkw-recomp's tools/build/sysroot.py (MIT, THIRD_PARTY_NOTICES.md): the package closure, the .deb
# extraction, SDL3 built against it and the link-time Vulkan loader. Here it is built on the arm64 machine itself, so
# bullseye's own wayland-scanner runs directly.

# What a compile and link of the runtime, of SDL3 (which loads its libraries at run time: headers are enough) and of
# Tcl/Tk with Xft read, plus the packages whose copyright files collect_licenses copies (gcc-10-base holds
# libgcc's and libstdc++'s; the closure keeps only lib* and -dev dependencies, so it is named here).
BULLSEYE_SEEDS = ['libc6-dev', 'libgcc-10-dev', 'libstdc++-10-dev', 'gcc-10-base', 'libopus-dev', 'libvpx-dev', 'libvulkan-dev',
                  'libx11-dev', 'libxext-dev', 'libxrandr-dev', 'libxcursor-dev', 'libxi-dev', 'libxfixes-dev',
                  'libxss-dev', 'libxtst-dev', 'libxkbcommon-dev', 'libwayland-dev', 'wayland-protocols', 'libegl-dev',
                  'libpulse-dev', 'libasound2-dev', 'libpipewire-0.3-dev', 'libdbus-1-dev', 'libudev-dev', 'libdrm-dev',
                  'libgbm-dev', 'libxft-dev', 'libxrender-dev', 'libfontconfig1-dev', 'libfreetype-dev']
# What SDL3 may need at load time: it loads everything else itself (SDL_DEPS_SHARED).
SDL_NEEDED = {'libc.so.6', 'libm.so.6', 'libdl.so.2', 'libpthread.so.0', 'librt.so.1', 'ld-linux-aarch64.so.1'}
BULLSEYE_STAMP = f'bullseye-11.11-final-sdl3-{mr.SDL_VERSION}'


def deb_index(pin):
    """A Packages.xz index (pinned by hash) as {package: fields}."""
    out = {}
    archive = 'debian-security' if 'security' in pin else 'debian'
    for block in lzma.decompress(mr.fetch(pin).read_bytes()).decode().split('\n\n'):
        f, key = {}, None
        for line in block.splitlines():
            if line[:1] in (' ', '\t') and key:
                f[key] += '\n' + line
            elif ':' in line:
                key, v = line.split(':', 1)
                f[key] = v.strip()
        if 'Package' in f:
            f['archive'] = archive
            out[f['Package']] = f
    return out


def deb_closure(pk, seeds):
    """seeds and what they depend on: libraries, headers and data only (no interpreters or tools)."""
    provides = {}
    for name, f in pk.items():
        for p in f.get('Provides', '').split(','):
            provides.setdefault(p.split('(')[0].strip(), name)

    def keep(n):
        return ((n.startswith('lib') or n.endswith('-dev') or n in ('linux-libc-dev', 'wayland-protocols'))
                and not n.startswith(('libperl', 'libpython', 'libglib2.0-dev-bin', 'libc-dev-bin', 'libc-bin')))

    done, todo = set(), list(seeds)
    while todo:
        n = todo.pop()
        n = n if n in pk else provides.get(n, n)
        if n in done or n not in pk:
            continue
        done.add(n)
        for field in ('Pre-Depends', 'Depends'):
            for alt in pk[n].get(field, '').split(','):
                for choice in alt.split('|'):
                    d = choice.split('(')[0].split(':')[0].strip()
                    d = d if d in pk else provides.get(d, '')
                    if d:
                        if keep(d) or d in seeds:
                            todo.append(d)
                        break
    return sorted(done)


def deb_extract(deb, dst):
    """The data.tar of a .deb (an ar archive) into dst."""
    import io
    import tarfile
    data = deb.read_bytes()
    at = 8   # "!<arch>\n", then 60-byte member headers
    while at < len(data):
        name, size = data[at:at + 16].decode().strip().rstrip('/'), int(data[at + 48:at + 58])
        body = data[at + 60:at + 60 + size]
        if name.startswith('data.tar'):
            with tarfile.open(fileobj=io.BytesIO(body)) as t:
                t.extractall(dst, filter='tar')
            return
        at += 60 + size + (size & 1)
    sys.exit(f'{deb}: no data.tar')


def deb_install(pk, names, dst):
    for n in names:
        f = pk[n]
        pin = f'deb-{n}'
        mr.PINS[pin] = (f'https://archive.debian.org/{f["archive"]}/{f["Filename"]}', f['SHA256'])
        deb_extract(mr.fetch(pin), dst)
    print(f'bullseye: {len(names)} packages into {dst}')


def bullseye_sysroot(llvm):
    """Debian 11 arm64 in toolchain/release-work/bullseye-arm64: glibc 2.31 and GCC 10's libstdc++ as in the sniper
    SDK, SDL3 (mr.SDL_VERSION, as on Windows) built into it, and a link-time libvulkan.so for the 1.3 core."""
    root = WORK / 'bullseye-arm64'
    if (root / f'.{BULLSEYE_STAMP}').is_file():
        return root
    shutil.rmtree(root, ignore_errors=True)
    root.mkdir(parents=True)
    pk = deb_index('bullseye-main-arm64')
    pk.update(deb_index('bullseye-security-arm64'))   # bullseye-security's newer builds over main
    deb_install(pk, deb_closure(pk, BULLSEYE_SEEDS), root)
    # wayland-scanner 1.18 for SDL's Wayland code: a newer one writes calls bullseye's libwayland lacks
    # (wl_proxy_marshal_flags). Its packages go to host/ without libc6, and it runs on this machine's C library.
    deb_install(pk, [n for n in deb_closure(pk, ['libwayland-bin']) if n != 'libc6'], root / 'host')
    for p in root.rglob('*'):   # absolute links point into this machine: made relative
        if p.is_symlink() and os.readlink(p).startswith('/'):
            base = root / 'host' if (root / 'host') in p.parents else root
            target = base / os.readlink(p).lstrip('/')
            p.unlink()
            p.symlink_to(os.path.relpath(target, p.parent))
    vulkan_stub(llvm, root)
    build_sdl3(llvm, root)
    (root / f'.{BULLSEYE_STAMP}').write_text('')
    return root


def vulkan_stub(llvm, root):
    """A link-time libvulkan.so exporting every function the pinned vulkan_core.h declares, in place of bullseye's
    1.2.162 loader, which lacks the 1.3 core the runtime calls. Only links read it: the player's own loader runs the
    game, and bullseye's libvulkan1 copyright still goes into licenses/."""
    vk = tar_extract('vulkan-headers-src', WORK / 'vulkan-headers', ['Vulkan-Headers-1.4.363/include',
                                                                     'Vulkan-Headers-1.4.363/LICENSE.md'], strip=1)
    names = sorted(set(re.findall(r'VKAPI_ATTR \S+ VKAPI_CALL (vk\w+)\(',
                                  (vk / 'include' / 'vulkan' / 'vulkan_core.h').read_text())))
    src = WORK / 'vulkan_stub.c'
    src.write_text(''.join(f'void {n}(void) {{}}\n' for n in names))
    lib = root / 'usr' / 'lib' / TRIPLE
    for p in lib.glob('libvulkan.so*'):
        p.unlink()
    run([llvm / 'bin' / 'clang', f'--target={TRIPLE}', f'--sysroot={root}', '-fuse-ld=lld', '-shared', '-nostdlib',
         '-fPIC', '-Wl,-soname,libvulkan.so.1', '-o', lib / 'libvulkan.so.1', src])
    (lib / 'libvulkan.so').symlink_to('libvulkan.so.1')
    print(f'vulkan stub: {len(names)} functions')


def build_sdl3(llvm, root):
    """SDL3 into the sysroot's usr (libSDL3.so.0 beside the other libraries, as in the sniper SDK), loading X11,
    Wayland, PulseAudio, PipeWire, ALSA and the rest at run time so that it needs only glibc."""
    src = mr.unpack('sdl3-src') / f'SDL3-{mr.SDL_VERSION}'
    build = WORK / 'sdl3-build-arm64'
    shutil.rmtree(build, ignore_errors=True)
    host = root / 'host'
    scanner = WORK / 'wayland-scanner-arm64'
    scanner.write_text(f'#!/bin/sh\nLD_LIBRARY_PATH="{host}/usr/lib/{TRIPLE}:{host}/lib/{TRIPLE}" '
                       f'exec "{host}/usr/bin/wayland-scanner" "$@"\n')
    scanner.chmod(0o755)
    # A scanner that does not run is not an error to SDL's configure: it only leaves Wayland out.
    run([scanner, '--version'], capture_output=True)
    ninja = mr.unpack('ninja-linux') / 'ninja'
    ninja.chmod(0o755)
    pc = [root / 'usr' / 'lib' / TRIPLE / 'pkgconfig', root / 'usr' / 'share' / 'pkgconfig']
    env = dict(os.environ, PKG_CONFIG_SYSROOT_DIR=str(root), PKG_CONFIG_PATH='',
               PKG_CONFIG_LIBDIR=os.pathsep.join(map(str, pc)))
    run(['cmake', '-S', src, '-B', build, '-G', 'Ninja', f'-DCMAKE_MAKE_PROGRAM={ninja}', '-DCMAKE_BUILD_TYPE=Release',
         f'-DCMAKE_C_COMPILER={llvm / "bin" / "clang"}', f'-DCMAKE_C_COMPILER_TARGET={TRIPLE}',
         '-DCMAKE_SYSTEM_NAME=Linux', f'-DCMAKE_SYSTEM_PROCESSOR={ARCH}', f'-DCMAKE_SYSROOT={root}',
         f'-DCMAKE_AR={llvm / "bin" / "llvm-ar"}', f'-DCMAKE_RANLIB={llvm / "bin" / "llvm-ranlib"}',
         '-DCMAKE_SHARED_LINKER_FLAGS=-fuse-ld=lld', '-DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=lld',
         # headers and libraries only from the sysroot
         '-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY', '-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY',
         '-DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=ONLY', '-DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER',
         f'-DCMAKE_INSTALL_PREFIX={root / "usr"}', f'-DCMAKE_INSTALL_LIBDIR=lib/{TRIPLE}', '-DSDL_STATIC=OFF',
         '-DSDL_TEST_LIBRARY=OFF', '-DSDL_TESTS=OFF', '-DSDL_EXAMPLES=OFF', '-DSDL_RPATH=OFF', '-DSDL_DEPS_SHARED=ON',
         f'-DWAYLAND_SCANNER={scanner}'], env=env, stdout=subprocess.DEVNULL)
    run(['cmake', '--build', build], stdout=subprocess.DEVNULL)
    run(['cmake', '--install', build], stdout=subprocess.DEVNULL)
    # the sysroot's own paths in its pkg-config file, as for the Debian packages (PKG_CONFIG_SYSROOT_DIR adds the root)
    sdl_pc = root / 'usr' / 'lib' / TRIPLE / 'pkgconfig' / 'sdl3.pc'
    sdl_pc.write_text(sdl_pc.read_text().replace(str(root), ''))
    doc = root / 'usr' / 'share' / 'doc' / 'libsdl3-0'   # where the sniper SDK has it (collect_licenses)
    doc.mkdir(parents=True, exist_ok=True)
    shutil.copy2(src / 'LICENSE.txt', doc / 'copyright')
    lib = (root / 'usr' / 'lib' / TRIPLE / 'libSDL3.so.0').resolve()
    dyn = subprocess.run(['readelf', '-d', str(lib)], capture_output=True, text=True, check=True).stdout
    extra = {line.split('[', 1)[1].rstrip(']') for line in dyn.splitlines() if '(NEEDED)' in line} - SDL_NEEDED
    if extra:
        sys.exit(f'{lib} links {" ".join(sorted(extra))}: their SDL_*_SHARED options are off')
    # The video back ends it loads at run time: SDL_WAYLAND and SDL_X11 stay ON in the cache when configure drops one.
    body = lib.read_bytes()
    lost = [so for so in ('libwayland-client.so.0', 'libX11.so.6') if so.encode() not in body]
    if lost:
        sys.exit(f'{lib} does not load {" ".join(lost)}: SDL\'s configure left that video back end out')
    print(f'SDL3 {mr.SDL_VERSION}: {lib.name}, X11 and Wayland loaded at run time')


# ---- runtime/deps, bin/ --------------------------------------------------------------------------------------------

def build_deps(out, llvm, sysroot):
    d = out / 'runtime' / 'deps'
    (d / 'include' / 'vma').mkdir(parents=True, exist_ok=True)
    (d / 'lib').mkdir(parents=True, exist_ok=True)
    vk = tar_extract('vulkan-headers-src', WORK / 'vulkan-headers', ['Vulkan-Headers-1.4.363/include',
                                                                     'Vulkan-Headers-1.4.363/LICENSE.md'], strip=1)
    for sub in ('vulkan', 'vk_video'):
        shutil.copytree(vk / 'include' / sub, d / 'include' / sub)
    shutil.copy2(mr.fetch('vma-header'), d / 'include' / 'vma' / 'vk_mem_alloc.h')
    zs = tar_extract('zstd-src', WORK / 'zstd', ['zstd-1.5.7'], strip=1)
    lib = zs / 'lib'
    if not (lib / 'libzstd.a').is_file():
        run(['make', '-C', lib, f'-j{os.cpu_count() or 4}', 'libzstd.a', f'CC={sysroot_cc(llvm, sysroot)}',
             f'AR={llvm / "bin" / "llvm-ar"}', 'ZSTD_LEGACY_SUPPORT=0', 'MOREFLAGS=-O2'], stdout=subprocess.DEVNULL)
    shutil.copy2(lib / 'libzstd.a', d / 'lib' / 'libzstd.a')
    for name in ('zstd.h', 'zstd_errors.h'):
        shutil.copy2(lib / name, d / 'include' / name)


def build_bin(out, llvm, sysroot):
    b = out / 'bin'
    b.mkdir(parents=True, exist_ok=True)
    zip_dir = mr.unpack('ninja-linux')
    shutil.copy2(zip_dir / 'ninja', b / 'ninja')
    (b / 'ninja').chmod(0o755)
    if GAME == 'totk':   # the Bananza installer extracts a .nup with its own tools, not hactool
        hac = WORK / 'hactool-linux'
        run([sys.executable, ROOT / 'tools' / 'build_hactool.py', '--src', WORK / 'hactool-src', '--out', hac,
             '--cc', sysroot_cc(llvm, sysroot)])
        shutil.copy2(hac / 'hactool', b / 'hactool')
    xl = WORK / 'xlate-linux'
    run([sys.executable, ROOT / 'tools' / 'build_xlate.py', '--out', xl, '--llvm', llvm, '--sysroot', sysroot])
    shutil.copy2(xl / 'dkb_xlate', b / 'dkb_xlate')
    shutil.copy2(xl / 'dkb_xlate.id', b / 'dkb_xlate.id')
    sdl = (sysroot / 'usr' / 'lib' / TRIPLE / 'libSDL3.so.0').resolve()
    shutil.copy2(sdl, b / 'libSDL3.so.0')
    if GAME == 'dkb':
        for tool in build_spirv_tools(llvm, sysroot, b / 'ninja'):
            shutil.copy2(tool, b / tool.name)


SPIRV_PROGRAMS = ('spirv-as', 'spirv-dis')


def spirv_tools_dirs():
    """(SPIRV-Tools source, SPIRV-Headers source, build folder) under toolchain/release-work. Each name carries its
    pin, so another pin is unpacked and built afresh instead of taken for the old one's stamp."""
    return (WORK / f'spirv-tools-{SPIRV_TOOLS_VERSION}', WORK / f'spirv-headers-{SPIRV_HEADERS_COMMIT[:12]}',
            WORK / f'spirv-tools-{SPIRV_TOOLS_VERSION}-{SPIRV_HEADERS_COMMIT[:12]}-build')


def spirv_tools_configure(src, headers, build, llvm, sysroot, ninja):
    """The cmake command that configures SPIRV-Tools for the release: the release's clang against the sniper sysroot
    (glibc 2.31) and libstdc++ linked in, so the two programs need no more of the player's system than the game."""
    target = f'--target={TRIPLE} --sysroot={sysroot}'
    return ['cmake', '-S', src, '-B', build, '-G', 'Ninja', f'-DCMAKE_MAKE_PROGRAM={ninja}', '-DCMAKE_BUILD_TYPE=Release',
            f'-DCMAKE_C_COMPILER={llvm / "bin" / "clang"}', f'-DCMAKE_CXX_COMPILER={llvm / "bin" / "clang++"}',
            f'-DCMAKE_C_FLAGS={target}', f'-DCMAKE_CXX_FLAGS={target}',
            '-DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=lld -static-libstdc++ -static-libgcc',
            f'-DSPIRV-Headers_SOURCE_DIR={headers}', '-DSPIRV_SKIP_TESTS=ON', '-DSPIRV_WERROR=OFF',
            '-DSPIRV_TOOLS_BUILD_STATIC=ON', '-DBUILD_SHARED_LIBS=OFF']


def build_spirv_tools(llvm, sysroot, ninja):
    """Builds spirv-as and spirv-dis from the pinned sources and returns their paths (stripped). Built once: the stamp
    is written after both programs are there, in a folder named by both pins (spirv_tools_dirs)."""
    src, headers, build = spirv_tools_dirs()
    programs = [build / 'tools' / name for name in SPIRV_PROGRAMS]
    if (build / '.built').is_file() and all(p.is_file() for p in programs):
        return programs
    if not shutil.which('cmake'):
        sys.exit('cmake is needed to build spirv-as and spirv-dis (SPIRV-Tools) for the release')
    tar_extract('spirv-tools-src', src, [f'SPIRV-Tools-{SPIRV_TOOLS_VERSION}'], strip=1)
    tar_extract('spirv-headers-src', headers, [f'SPIRV-Headers-{SPIRV_HEADERS_COMMIT}'], strip=1)
    shutil.rmtree(build, ignore_errors=True)
    run(spirv_tools_configure(src, headers, build, llvm, sysroot, ninja), stdout=subprocess.DEVNULL)
    run([ninja, '-C', build, *SPIRV_PROGRAMS], stdout=subprocess.DEVNULL)
    for p in programs:
        run([llvm / 'bin' / 'llvm-strip', '--strip-unneeded', p])
    (build / '.built').write_text('')
    return programs


# ---- runtime/ ----------------------------------------------------------------------------------------------------------

def runtime_lib(out, llvm, sysroot):
    build = CHECK / f'rtlib-{GAME}'
    shutil.rmtree(build, ignore_errors=True)
    if STUB:
        version = 'dkb100'
        gen = STUB_GEN
    else:
        version = mr.lifted_version()
        gen = MAIN_ROOT / 'generated' / version
    expected = ['--expected', ROOT / 'tools' / 'data' / f'expected-{version}.json'] if GAME == 'dkb' else []
    run([sys.executable, ROOT / 'tools' / 'build_game.py', '--make-runtime-lib', '--toolchain', llvm, '--sysroot', sysroot,
         '--deps', out / 'runtime' / 'deps', '--ninja', out / 'bin' / 'ninja', '--version', version, *expected,
         '--gen', gen, '--out', build])
    rt = out / 'runtime'
    shutil.copy2(build / 'libdkbrt.a', rt / 'libdkbrt.a')
    for p in sorted((ROOT / 'runtime').rglob('*')):
        if p.suffix in mr.RUNTIME_SUFFIXES and p.is_file():
            (rt / p.relative_to(ROOT / 'runtime')).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(p, rt / p.relative_to(ROOT / 'runtime'))
    for name in build_game.INSTALL_SIDE:
        shutil.copy2(ROOT / 'runtime' / name, rt / name)
    from PIL import Image   # Tk loads no .ico off Windows: the window and the AppImage take a PNG
    with Image.open(ROOT / 'runtime' / 'dkb.ico') as ico:
        ico.size = max(ico.ico.sizes())
        ico.convert('RGBA').save(rt / f'{GAMES[GAME]["icon"]}.png')
    return build


def used_sysroot_files(out, llvm, sysroot, rtlib_build):
    """The sysroot files a game build reads: the headers of the runtime's compile (its .d files), of the install-side
    sources and of hostcheck, and every library and object of a link (lld --trace) of the runtime library with the
    flags and libraries build_game.py uses, its references to the generated code left unresolved."""
    used = set()
    for dep in rtlib_build.rglob('*.d'):
        used.update(re.findall(r'\S+', dep.read_text(encoding='utf-8', errors='replace').replace('\\\n', ' ')))
    probe = CHECK / 'sysroot-probe'
    shutil.rmtree(probe, ignore_errors=True)
    probe.mkdir(parents=True)
    cc = [llvm / 'bin' / 'clang', f'--target={TRIPLE}', f'--sysroot={sysroot}', '-I', out / 'runtime',
          '-I', out / 'runtime' / 'deps' / 'include', '-I', CHECK / 'rtlib']
    for i, src in enumerate([*(out / 'runtime' / n for n in sorted(build_game.INSTALL_SIDE)),
                             ROOT / 'installer' / 'hostcheck.c']):
        # romfs.c needs the per-install romfs_config.h: whatever it reads up to there still lands in the .d file
        subprocess.run([str(c) for c in [*cc, '-fsyntax-only', '-MD', '-MF', probe / f'{i}.d', src]],
                       capture_output=True)
        if (probe / f'{i}.d').is_file():
            used.update(re.findall(r'\S+', (probe / f'{i}.d').read_text().replace('\\\n', ' ')))
    trace = subprocess.run([str(c) for c in [
        llvm / 'bin' / 'clang', f'--target={TRIPLE}', f'--sysroot={sysroot}', *build_game.LINK_FLAGS[:3],
        '-Wl,--trace', '-Wl,--unresolved-symbols=ignore-all', '-Wl,--whole-archive', out / 'runtime' / 'libdkbrt.a',
        '-Wl,--no-whole-archive', '-L', out / 'runtime' / 'deps' / 'lib',
        *RELEASE_LIBS, '-o', probe / 'trace.out']],
        capture_output=True, text=True)
    if trace.returncode:
        sys.exit(f'sysroot trace link failed:\n{trace.stderr[-3000:]}')
    used.update(line.split('(')[0] for line in trace.stdout.splitlines())
    root = str(sysroot.resolve())
    files = set()
    for p in used:
        path = Path(p)
        if not path.is_absolute():
            continue
        for q in (path, path.resolve()):   # the name read and, through symlinks, the file
            if str(q).startswith(root + '/') and q.exists():
                files.add(q)
    # The C library and kernel headers whole: which of them a compile reads depends on its flags (at -O1 glibc's inline
    # variants pull in bits/stdio.h and others), and the setup compiles the generated code, hostcheck and the
    # install-side sources with flags of its own
    inc = sysroot / 'usr' / 'include'
    arch = inc / TRIPLE
    files.update(p for p in [*inc.glob('*.h'), *arch.glob('*.h')] if p.is_file())
    for d in (arch / 'bits', arch / 'sys', arch / 'gnu', arch / 'asm', inc / 'linux', inc / 'asm-generic'):
        files.update(p for p in d.rglob('*') if p.is_file() or p.is_symlink())
    # The C runtime whole, for PIE links (hostcheck) as well as the game's: lld's trace names the libraries a link
    # script loads but not the script (libc.so, libm.so, libgcc_s.so), and clang's GCC detection needs the crt objects
    lib = sysroot / 'usr' / 'lib' / TRIPLE
    for name in GLIBC_LIBS:
        files.update(p for p in lib.glob(f'lib{name}[._]*') if p.suffix in ('.so', '.a') or '.so' in p.name)
        files.update(p for p in (sysroot / 'lib' / TRIPLE).glob(f'lib{name}.so*'))
    files.update(lib.glob('*crt*.o'))
    files.update((sysroot / 'lib64').glob('ld-linux*'))   # x86-64; AArch64's loader is in lib/
    if ARM:   # the sniper SDK's lib/ also holds i386's ld-linux.so.2, which the x86-64 folder does not ship
        files.update((sysroot / 'lib').glob('ld-linux*'))
    files.update((sysroot / 'lib' / TRIPLE).glob('ld-linux*'))
    files.update((sysroot / 'lib' / TRIPLE).glob('libgcc_s.so*'))
    gcc = next((sysroot / 'usr' / 'lib' / 'gcc' / TRIPLE).iterdir())
    files.update(p for p in gcc.iterdir() if p.name.startswith('crt') or p.name in GCC_LIBS)
    return files


def link_chain(path):
    """path and every link on the way to its file: libvulkan.so -> libvulkan.so.1 -> libvulkan.so.1.4.309."""
    hops = [path]
    while hops[-1].is_symlink() and len(hops) < 16:
        hops.append(hops[-1].parent / os.readlink(hops[-1]))
    return hops


def build_sysroot(out, sysroot, files):
    dst = out / 'llvm' / 'sysroot'
    files = {Path(os.path.normpath(h)) for f in files for h in link_chain(f)}
    for f in sorted(files):
        rel = f.relative_to(sysroot)
        (dst / rel).parent.mkdir(parents=True, exist_ok=True)
        if f.is_symlink():
            if not (dst / rel).is_symlink():
                (dst / rel).symlink_to(os.readlink(f))
        elif not (dst / rel).exists():
            shutil.copy2(f, dst / rel)
    # a symlink copied above may name a file the build reads only through it
    for link in [p for p in dst.rglob('*') if p.is_symlink()]:
        target = (sysroot / link.relative_to(dst)).resolve()
        mirrored = dst / target.relative_to(sysroot.resolve())
        if not mirrored.exists():
            mirrored.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(target, mirrored)
    print(f'sysroot: {sum(1 for p in dst.rglob("*") if p.is_file())} files, {mr.mib(mr.dir_size(dst))}')


# ---- python/ ---------------------------------------------------------------------------------------------------------

def build_tk_xft(out, llvm, sysroot):
    """Replace standalone Python's no-Xft Tcl/Tk with the same version using system TrueType fonts (#227)."""
    prefix = WORK / 'tcltk-xft'
    env = dict(os.environ, CC=sysroot_cc(llvm, sysroot),
               PKG_CONFIG_SYSROOT_DIR=str(sysroot),
               PKG_CONFIG_LIBDIR=os.pathsep.join(str(sysroot / p) for p in
                   (f'usr/lib/{TRIPLE}/pkgconfig', 'usr/share/pkgconfig')),
               PKG_CONFIG_PATH='')
    sources = {}
    for name in ('tcl', 'tk'):
        src = mr.unpack(f'{name}-linux-src') / f'{name}-core-9-0-4'
        sources[name] = src
        build = src / 'unix'
        options = [f'--prefix={prefix}', '--enable-shared', '--disable-zipfs', '--disable-rpath']
        if name == 'tk':
            options += [f'--with-tcl={prefix / "lib"}', '--enable-xft', '--disable-libcups', '--disable-xss']
        run([build / 'configure', *options], cwd=build, env=env)
        run(['make', f'-j{os.cpu_count() or 4}'], cwd=build, env=env)
        run(['make', 'install'], cwd=build, env=env)
    lib = prefix / 'lib'
    # A successful GUI selftest alone did not catch missing glyphs. Reject a no-Xft build before packaging it.
    symbols = subprocess.run(['nm', '-D', str(lib / 'libtcl9tk9.0.so')],
                             capture_output=True, text=True, check=True).stdout
    if not re.search(r'\bU Xft', symbols):
        sys.exit('Tcl/Tk build has no Xft font rendering')
    dst = out / 'python' / 'lib'
    for name in ('libtcl9.0.so', 'libtcl9tk9.0.so'):
        shutil.copy2(lib / name, dst / name)
    # libXft is not on every desktop (the old Tk did not need it) and without it _tkinter fails to import, so the
    # window would not open at all. python's RPATH ($ORIGIN/../lib) finds these beside the Tk library.
    sys_lib = sysroot / 'usr' / 'lib' / TRIPLE
    for pattern in ('libXft.so.2*', 'libXrender.so.1*'):
        for f in sys_lib.glob(pattern):
            shutil.copy2(f, dst / f.name, follow_symlinks=False)
    for name in ('tcl9.0', 'tk9.0'):
        shutil.rmtree(dst / name)
        shutil.copytree(lib / name, dst / name, symlinks=True)
    licenses = out / 'licenses'
    licenses.mkdir(exist_ok=True)
    for name, src in sources.items():
        shutil.copy2(src / 'license.terms', licenses / f'{name}-license.terms')


def build_python(out, llvm, sysroot):
    src = mr.unpack('python-linux') / 'python'
    py = out / 'python'
    shutil.copytree(src, py, symlinks=True,
                    ignore=shutil.ignore_patterns('test', 'idlelib', 'turtledemo', '__pycache__', '*.a'))
    exe = py / 'bin' / 'python3'
    env = dict(os.environ, PIP_DISABLE_PIP_VERSION_CHECK='1')
    run([exe, '-m', 'pip', 'install', '--no-compile', '--only-binary', ':all:', '-r',
         ROOT / 'tools' / 'requirements-installer.txt'], env=env, stdout=subprocess.DEVNULL)
    run([exe, '-m', 'pip', 'uninstall', '-y', 'pip'], stdout=subprocess.DEVNULL)   # the setup installs nothing
    build_tk_xft(out, llvm, sysroot)
    strip(py, out / 'llvm' / 'bin' / 'llvm-strip')
    site = next(py.glob('lib/python3.*/site-packages'))
    # The release folder, tools/ and recomp/ on sys.path, as the Windows python's ._pth does: `python -m installer` and
    # the tools importing their siblings work from any directory
    (site / 'totk-release.pth').write_text('../../../..\n../../../../tools\n../../../../recomp\n', encoding='utf-8')
    check = subprocess.run([str(exe), '-c', 'import tkinter, numpy, lz4.block, cryptography, cffi, pycparser; '
                            'print("python ok: Tcl", tkinter.Tcl().eval("info patchlevel"), "numpy", numpy.__version__)'],
                           cwd='/', capture_output=True, text=True)
    if check.returncode:
        sys.exit('bundled python check failed:\n' + check.stderr)
    print(check.stdout.strip())


# ---- licences, AppImage entry ------------------------------------------------------------------------------------------

def collect_licenses(out, sysroot):
    lic = out / 'licenses'
    lic.mkdir(parents=True, exist_ok=True)
    doc = sysroot / 'usr' / 'share' / 'doc'
    pairs = [
        (mr.fetch('llvm-license'), 'llvm-LICENSE.txt'),
        (doc / 'libsdl3-0' / 'copyright', 'SDL3-copyright.txt'),
        (doc / 'libopus0' / 'copyright', 'opus-copyright.txt'),
        (doc / 'libvpx6' / 'copyright', 'libvpx-copyright.txt'),
        (doc / 'libc6' / 'copyright', 'glibc-copyright.txt'),
        (doc / 'gcc-10-base' / 'copyright', 'libstdc++-copyright.txt'),
        (doc / 'libvulkan1' / 'copyright', 'vulkan-loader-copyright.txt'),
        (doc / 'libxft2' / 'copyright', 'libXft-copyright.txt'),
        (doc / 'libxrender1' / 'copyright', 'libXrender-copyright.txt'),
        (WORK / 'vulkan-headers' / 'LICENSE.md', 'vulkan-headers-LICENSE.txt'),
        (WORK / 'zstd' / 'LICENSE', 'zstd-LICENSE.txt'),
        (out / 'python' / 'lib' / f'python{sys_version(out)}' / 'LICENSE.txt', 'python-LICENSE.txt'),
        (ROOT / 'runtime' / 'shaders' / 'ffx' / 'LICENSE.txt', 'FidelityFX-FSR-LICENSE.txt'),
    ]
    if GAME == 'totk':
        pairs += [(WORK / 'hactool-linux' / 'LICENSE', 'hactool-LICENSE.txt'),
                  (MAIN_ROOT / 'refs' / 'MacNativeGames' / 'LICENSE', 'MacNativeGames-LICENSE.txt')]
    else:
        src, headers, _ = spirv_tools_dirs()
        pairs += [(src / 'LICENSE', 'SPIRV-Tools-LICENSE.txt'), (headers / 'LICENSE', 'SPIRV-Headers-LICENSE.txt')]
        pairs += [(ROOT / 'tools' / 'xlate' / 'LICENSE', 'dkb_xlate-LICENSE.txt'),
                  (ROOT / 'tools' / 'vendor' / 'macnativegames' / 'LICENSE', 'MacNativeGames-LICENSE.txt')]
    for src, name in pairs:
        shutil.copy2(src, lic / name)
    import tarfile   # Debian's libvpx copyright carries no patent grant: the WebM PATENTS text from the pinned source tag
    with tarfile.open(mr.fetch('libvpx-src')) as t:
        (lic / 'libvpx-PATENTS.txt').write_bytes(t.extractfile('libvpx-1.17.0/PATENTS').read())
    head = (out / 'runtime' / 'deps' / 'include' / 'vma' / 'vk_mem_alloc.h').read_text(encoding='utf-8').split('*/')[0]
    (lic / 'vulkan-memory-allocator-LICENSE.txt').write_text(head.lstrip('/*') + '\n', encoding='utf-8')


def sys_version(out):
    return next((out / 'python' / 'lib').glob('python3.*')).name.removeprefix('python')


APPRUN = '''#!/bin/sh
# The AppImage entry: the setup window, run by the bundled Python from the read-only mount (no bytecode written there).
HERE="$(dirname "$(readlink -f "$0")")"
export PYTHONDONTWRITEBYTECODE=1
export TCL_LIBRARY="$HERE/python/lib/tcl9.0"
export TK_LIBRARY="$HERE/python/lib/tk9.0"
exec "$HERE/python/bin/python3" -m installer.gui "$@"
'''

# The folder's own entries, for the --tarball copy: the AppRun the AppImage runs, from wherever the folder was unpacked.
SETUP_SH = '''#!/bin/sh
exec "$(dirname "$(readlink -f "$0")")/AppRun" "$@"
'''
PLAY_SH = '''#!/bin/sh
# The finished game in DIR, started and waited for: play.sh DIR (the install folder the setup built).
exec "$(dirname "$(readlink -f "$0")")/AppRun" --play "$@"
'''

DESKTOP = '''[Desktop Entry]
Type=Application
Name={title}
Comment={comment}
Exec=AppRun
Icon={icon}-setup
Categories=Game;
Terminal=false
'''


def build_entry(out):
    icon = GAMES[GAME]['icon']
    (out / 'AppRun').write_text(APPRUN, encoding='utf-8')
    (out / 'AppRun').chmod(0o755)
    for name, text in (('setup.sh', SETUP_SH), ('play.sh', PLAY_SH)):
        (out / name).write_text(text, encoding='utf-8')
        (out / name).chmod(0o755)
    (out / f'{icon}-setup.desktop').write_text(DESKTOP.format_map(GAMES[GAME]), encoding='utf-8')
    shutil.copy2(out / 'runtime' / f'{icon}.png', out / f'{icon}-setup.png')
    (out / '.DirIcon').symlink_to(f'{icon}-setup.png')


def write_appimage(out, path):
    tool = mr.fetch('appimagetool')
    tool.chmod(0o755)
    runtime = mr.fetch('appimage-runtime')
    path.parent.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, ARCH=ARCH, APPIMAGE_EXTRACT_AND_RUN='1')
    run([tool, '--no-appstream', '--runtime-file', runtime, out, path], env=env)
    print(f'{path}: {mr.mib(path.stat().st_size)}')


def write_tarball(out, path):
    """The folder as path (.tar.gz), under one top folder named like the archive; symlinks and modes kept."""
    import tarfile
    path.parent.mkdir(parents=True, exist_ok=True)
    top = path.name.removesuffix('.tar.gz')
    with tarfile.open(path, 'w:gz', compresslevel=6) as t:
        t.add(out, arcname=top)
    print(f'{path}: {mr.mib(path.stat().st_size)}')


# ---- payload audit + zsync ------------------------------------------------------------------------------------------

GAME_DERIVED = {'.nso', '.nca', '.xci', '.nsp', '.bin'}
GAME_DERIVED_NAMES = {'main', 'sdk', 'rtld', 'subsdk0', 'subsdk1', 'romfs.bin', 'exefs', 'romfs'}


def required_payload(game):
    """The files a release folder of game must have. Bananza's: also what setup makes the FSR 4 frame generation pack
    with (installer/fsr4fi.py): the pack maker, the description of AMD's file, and spirv-as and spirv-dis."""
    required = ['AppRun', 'VERSION', 'python/bin/python3', 'llvm/bin/clang', 'bin/ninja',
                'runtime/libdkbrt.a', 'bin/dkb_xlate', 'bin/dkb_xlate.id', 'bin/libSDL3.so.0']
    icon = GAMES[game]['icon']
    required += [f'{icon}-setup.desktop', f'{icon}-setup.png', 'runtime/' + icon + '.png']
    if game == 'dkb':
        required += [f'bin/{name}' for name in SPIRV_PROGRAMS]
        required += ['tools/fsr4fi/static.py', 'licenses/SPIRV-Tools-LICENSE.txt', 'licenses/SPIRV-Headers-LICENSE.txt']
    return required


def check_payload(out):
    """Audit the release folder as a shippable artifact: a required payload list and a deny list of game-derived files."""
    required = required_payload(GAME)
    missing = [r for r in required if not (out / r).exists()]
    denied = []
    for p in out.rglob('*'):
        if not p.is_file():
            continue
        if p.suffix in GAME_DERIVED or p.name in GAME_DERIVED_NAMES:
            denied.append(str(p.relative_to(out)))
    if missing or denied:
        sys.exit('payload audit failed:\n' + '\n'.join(['missing: ' + m for m in missing] +
                                                       ['game-derived: ' + d for d in denied]))
    print(f'payload audit: {len(required)} required files present, no game-derived files')


def write_zsync(path):
    """Write a .zsync next to the AppImage for delta downloads, if zsyncmake is available."""
    tool = shutil.which('zsyncmake')
    if tool is None:
        print('zsync: zsyncmake not found, skipping .zsync')
        return
    run([tool, str(path)], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    zs = path.with_suffix(path.suffix + '.zsync')
    if zs.is_file():
        print(f'{zs}: {mr.mib(zs.stat().st_size)}')


# ---- checks -------------------------------------------------------------------------------------------------------------

# The newest glibc any program or library in the folder may need: the official LLVM binaries and the cryptography
# wheel are built against 2.34 (Ubuntu 22.04, Debian 12, SteamOS 3 have it); the game itself links the sysroot's 2.31.
GLIBC_FLOOR = (2, 34)


def check_glibc(out):
    """Every ELF file in the folder (llvm/sysroot aside: glibc itself, read by the link) needs glibc GLIBC_FLOOR or
    older; prints which files set the floor."""
    newest, by = (0, 0), []
    for p in sorted(out.rglob('*')):
        if not p.is_file() or p.is_symlink() or out / 'llvm' / 'sysroot' in p.parents:
            continue
        with open(p, 'rb') as f:
            if f.read(4) != b'\x7fELF':
                continue
        text = subprocess.run(['readelf', '-V', str(p)], capture_output=True, text=True).stdout
        need = max((tuple(map(int, v.split('.'))) for v in re.findall(r'GLIBC_(\d+\.\d+(?:\.\d+)?)', text)),
                   default=(0, 0))
        if need > newest:
            newest, by = need, []
        if need == newest:
            by.append(str(p.relative_to(out)))
    floor = '.'.join(map(str, GLIBC_FLOOR))
    if newest > GLIBC_FLOOR:
        sys.exit(f'glibc check: {", ".join(by[:8])} need glibc {".".join(map(str, newest))}, above {floor}')
    print(f'glibc check: the folder needs glibc {".".join(map(str, newest))} (floor {floor}), set by '
          f'{", ".join(by[:6])}{" and others" if len(by) > 6 else ""}')


def check_bundle(out):
    """The folder's own python runs the installer without game files and the window's selftest."""
    import json
    chk = CHECK / f'bundle-{GAME}'
    shutil.rmtree(chk, ignore_errors=True)
    py = out / 'python' / 'bin' / 'python3'
    env = dict(os.environ, PYTHONDONTWRITEBYTECODE='1')
    command = [str(py), '-m', 'installer', *(['--game', 'bananza'] if GAME == 'dkb' else []), '--lang', 'en-US',
               '--dest', str(chk / 'install'), '--temp', str(chk / 'temp'), '--root', str(out)]
    r = subprocess.run(command, cwd='/', env=env, capture_output=True, text=True, timeout=600)
    events = [json.loads(line) for line in r.stdout.splitlines() if line.startswith('{')]
    errors = [e['id'] for e in events if e['type'] == 'error']
    stopped = 'dkb.need_folders' if GAME == 'dkb' else 'check.inputs_needed'
    if errors != [stopped]:
        sys.exit(f'bundle check: exit {r.returncode}, errors {errors}\n{r.stdout[-2000:]}\n{r.stderr[-2000:]}')
    if GAME == 'totk':
        started = any(e['type'] == 'start' and e.get('release') == (out / 'VERSION').read_text().strip() for e in events)
        steps = [e['phase'] for e in events if e['type'] == 'progress']
        if not started or 'inputs' not in steps:
            sys.exit(f'bundle check: release read {started}, steps {steps}\n{r.stdout[-2000:]}\n{r.stderr[-2000:]}')
    print(f'bundle check: the installer ran the {"Bananza tool" if GAME == "dkb" else "host"} check from the folder and '
          f'stopped at the game files (exit {r.returncode})')
    # The Cyrillic glyph check needs a display; under CI (no $DISPLAY) run it under Xvfb, which the Docker image ships.
    tk_cmd = [py, '-c', 'import tkinter as tk; from tkinter import font; '
               'root = tk.Tk(); root.withdraw(); '
               'fonts = [font.nametofont("TkDefaultFont"), font.Font(family="DejaVu Sans"), '
               'font.Font(family="DejaVu Sans Mono")]; '
               'missing = [(f.actual("family"), c) for f in fonts for c in "УстановкаЁёЙй" if f.measure(c) <= 0]; '
               'root.destroy(); assert not missing, f"Cyrillic glyphs missing: {missing}"']
    if not env.get('DISPLAY') and shutil.which('xvfb-run'):
        tk_cmd = ['xvfb-run', '-a'] + tk_cmd
    run(tk_cmd, cwd='/', env=env)
    gui_cmd = [str(py), '-m', 'installer.gui', '--selftest', '--root', str(out)]
    if not env.get('DISPLAY') and shutil.which('xvfb-run'):
        gui_cmd = ['xvfb-run', '-a'] + gui_cmd
    r = subprocess.run(gui_cmd, cwd='/', env=env, capture_output=True, text=True, timeout=300)
    if r.returncode:
        sys.exit(f'bundle check: window selftest exit {r.returncode}\n{r.stdout[-2000:]}\n{r.stderr[-2000:]}')
    print('bundle check: the window built every screen in both languages and closed')


def prove(out):
    """Compile the generated C and link the game with the folder's tools only, then run the probes beside it."""
    if STUB:
        sys.exit('--prove needs a real game (generated/dkb100); not available with --stub')
    out = out.resolve()
    version = mr.lifted_version()
    gen = MAIN_ROOT / 'generated' / version
    ext = MAIN_ROOT / 'build' / 'extracted' / version
    chk = CHECK / ('game' if GAME == 'totk' else 'game-dkb')
    exe = chk / 'dkb'
    env = dict(os.environ, PATH=os.pathsep.join([str(out / 'llvm' / 'bin'), str(out / 'bin'), '/usr/bin', '/bin']))
    t0 = time.time()
    args = [out / 'python' / 'bin' / 'python3', out / 'tools' / 'build_game.py', '--toolchain', out / 'llvm',
            '--sysroot', out / 'llvm' / 'sysroot', '--deps', out / 'runtime' / 'deps', '--runtime', out / 'runtime',
            '--runtime-lib', out / 'runtime' / 'libdkbrt.a', '--ninja', out / 'bin' / 'ninja', '--version', version,
            '--gen', gen, '--out', chk, '--exefs', ext / 'exefs', '--romfs', ext / 'romfs', '--profile', chk / 'profile']
    if GAME == 'dkb':
        args += ['--expected', out / 'tools' / 'data' / f'expected-{version}.json', '--modules', 'main,sdk']
    run(args, env=env)
    print(f'prove: build {time.time() - t0:.0f} s')
    shutil.copy2(out / 'bin' / 'libSDL3.so.0', chk / 'libSDL3.so.0')
    needed = subprocess.run(['readelf', '-d', str(exe)], capture_output=True, text=True).stdout
    print('prove: needs', ', '.join(re.findall(r'\[(lib[^\]]+)\]', needed)))
    glibc = sorted(set(re.findall(r'GLIBC_(\d+\.\d+)', subprocess.run(['readelf', '-V', str(exe)],
                                                                         capture_output=True, text=True).stdout)),
                   key=lambda v: tuple(map(int, v.split('.'))))
    print(f'prove: newest glibc symbol version {glibc[-1] if glibc else "none"}')
    failed = []
    for probe in (mr.PROBES if GAME == 'dkb' else ['--selftest', *mr.PROBES]):
        r = subprocess.run([str(exe), probe], cwd=chk, capture_output=True, text=True, timeout=900)
        tail = (r.stdout.strip().splitlines() or [''])[-1]
        print(f'{probe}: exit {r.returncode}: {tail}')
        if r.returncode:
            failed.append(probe)
    if failed:
        sys.exit(f'probes failed: {failed}')


def main():
    global GAME, STUB, STUB_GEN
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--game', choices=('totk', 'dkb'), default='totk',
                    help='totk (default) or dkb: generated/dkb100, the Bananza installer, DKB-Setup and no hactool')
    ap.add_argument('--out', type=Path, required=True, help='release folder (replaced)')
    ap.add_argument('--appimage', type=Path, help='also pack the folder as this AppImage')
    ap.add_argument('--tarball', type=Path, help='also pack the folder as this .tar.gz (setup.sh and play.sh at the top)')
    ap.add_argument('--prove', action='store_true', help='only run the compile-and-probe check on an existing folder')
    ap.add_argument('--stub', action='store_true',
                    help='dkb only: build the runtime library against tools/ci/stub/dkb100 instead of a real game, so the '
                         'image builds in CI without a dump')
    ap.add_argument('--fetch-toolchain', action='store_true',
                    help='download the pinned LLVM and sniper sysroot, build runtime/deps into --out, then stop (CI cache)')
    ap.add_argument('--ci-container', action='store_true',
                    help='build tools/linux/Dockerfile and re-run this script inside it (needs Docker)')
    ap.add_argument('--no-rmtree', action='store_true',
                    help='do not rmtree --out at the start (it is a clean, host-prepared bind mount)')
    args = ap.parse_args()
    GAME = args.game
    mr.GAME = GAME   # mr.build_sources and mr.lifted_version read the game from there
    if args.stub:
        if GAME != 'dkb':
            ap.error('--stub is only supported with --game dkb')
        STUB = True
        STUB_GEN = ROOT / 'tools' / 'ci' / 'stub' / 'dkb100'
    out = args.out.resolve()
    if args.fetch_toolchain:
        out.mkdir(parents=True, exist_ok=True)
        llvm = build_llvm(out)
        sysroot = full_sysroot(llvm)
        build_deps(out, llvm, sysroot)
        # Mirror the full sysroot into the toolchain dir so CI can cache one tree.
        dst = out / 'llvm' / 'sysroot'
        if not dst.exists():
            shutil.copytree(sysroot, dst, symlinks=True)
        print(f'toolchain ready in {out}')
        return
    if args.ci_container:
        import subprocess as _sp
        dockerfile = ROOT / 'tools' / 'linux' / 'Dockerfile'
        image = 'dkb-release:ci'
        _sp.run(['docker', 'build', '-t', image, '-f', str(dockerfile), str(ROOT / 'tools' / 'linux')], check=True)
        # Create and clean the output folder on the host first: Docker creates a missing bind target as root, and the
        # container runs as the invoking user (valentderah PR #656, commit 0f7e166). Clean it here so the container
        # does not have to rmtree a bind-mounted (busy) mount point.
        out.parent.mkdir(parents=True, exist_ok=True)
        if out.exists():
            shutil.rmtree(out)
        out.mkdir(parents=True)
        cmd = ['docker', 'run', '--rm', '-u', f'{os.getuid()}:{os.getgid()}',
               '-e', 'HOME=/tmp', '-e', 'DOTNET_ROOT=/usr/share/dotnet',
               '-v', f'{MAIN_ROOT}:{MAIN_ROOT}', '-v', f'{out}:{out}', '-w', str(MAIN_ROOT),
               image, 'python3', str(ROOT / 'tools' / 'make_release_linux.py'),
               '--game', GAME, '--out', str(out), '--no-rmtree'] + (['--stub'] if STUB else []) + (['--appimage', str(args.appimage)] if args.appimage else []) + (['--tarball', str(args.tarball)] if args.tarball else [])
        _sp.run(cmd, check=True)
        return
    if args.prove:
        prove(out)
        return
    if args.no_rmtree or os.path.ismount(out):
        # Host already cleaned this (CI container bind mount); do not rmtree a mount point.
        pass
    elif out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True, exist_ok=True)
    llvm = build_llvm(out)
    sysroot = full_sysroot(llvm)
    build_deps(out, llvm, sysroot)
    build_bin(out, llvm, sysroot)
    rtlib = runtime_lib(out, llvm, sysroot)
    build_sysroot(out, sysroot, used_sysroot_files(out, llvm, sysroot, rtlib))
    build_python(out, llvm, sysroot)
    mr.build_sources(out, setup_program='setup.sh')
    collect_licenses(out, sysroot)
    build_entry(out)
    mr.check_folder(out)
    check_glibc(out)
    check_bundle(out)
    check_payload(out)
    mr.sizes(out)
    if args.appimage:
        write_appimage(out, args.appimage.resolve())
        write_zsync(args.appimage.resolve())
    if args.tarball:
        write_tarball(out, args.tarball.resolve())


if __name__ == '__main__':
    main()
