"""Command line: python -m installer --nup FILE --dest DIR [--package DIR] (Bananza 1.0.0 or 3.2.0)
              or python -m installer --exefs DIR --romfs DIR --dest DIR [--package DIR]

Legacy TotK: --base FILE --update FILE --keys FILE --lang CODE --dest DIR [--root DIR]
                                     [--temp DIR] [--verify]

A first install needs every option. On a folder with totk-install.json (resume after a cancel or failure, or update
with a newer release) only --dest is needed: --lang defaults to the recorded language, and the game files are needed
only when the extraction has to run again. Prints JSON events on stdout (events.py), or with --prepare the `progress`
lines RecompLauncher reads. Exit code: 0 done, 1 failed, 2 bad command line, 3 cancelled (Ctrl+C or Ctrl+Break).
"""
import argparse
import hashlib
import os
import re
import signal
import sys
import time
from pathlib import Path

from . import dlss
from . import fsr4
from . import layout as layouts
from . import state as statefile
from . import update
from .events import Reporter, ensure_utf8_stdio, load_catalog, render
from .runner import Context, run_steps

EXIT = {'ok': 0, 'failed': 1, 'cancelled': 3}


class Parser(argparse.ArgumentParser):
    prepare = False   # --prepare is on the command line: RecompLauncher reads plain lines, not JSON events

    def error(self, message, wrong_input=None):
        if self.prepare:
            # The launcher shows the last lines a failed step printed: the reason goes out as a plain line, after
            # `wrong-input <id> <reason>` when it is about one of the files the player picked
            text = ' '.join(render(load_catalog(), 'cli.usage', {'detail': message}).split())
            if wrong_input:
                print(f'wrong-input {wrong_input} {text}')
            print(text, flush=True)
        else:
            Reporter().error('cli.usage', {'detail': message})
        sys.exit(2)


# The temp folder inside the install folder when the layout names none (the Linux release); the check step does not
# count it when it requires an empty install folder
TEMP_IN_DEST = '.setup-temp'


def temp_folder(base, dest):
    """One temp folder per install folder, so two installs never share generated files."""
    tag = hashlib.sha256(str(dest).lower().encode()).hexdigest()[:8]
    return base / f'{dest.name or "root"}-{tag}'


def cancel(signum, frame):
    raise KeyboardInterrupt


def child_dir(folder, name):
    """folder/name as a folder, whatever the case of its name (dump tools write exefs, ExeFS or EXEFS)."""
    for p in folder.iterdir():
        if p.is_dir() and p.name.lower() == name:
            return p
    return None


AOC_MAX = 32   # runtime/aoc_romfs.c looks at aoc-0 .. aoc-31 (tools/extract_nup.py)


def dlc_folder(path):
    """--dlc folder as (RomFS root, aoc index, why): the root is its romfs/ folder if it has one, else the folder; the
    index is the number runtime/aoc_romfs.c looks for as aoc-<index>. An add-on's title id is the application id plus
    0x1000 plus the index, and the application id's low 12 bits are clear, so the index is the low 12 bits of a
    16-digit title id in the folder's path. An id whose low 12 bits are 0 (the base game's, or an index 0 nobody can
    tell from it) is passed over; with none, the index is 1, the first add-on. ValueError names what is wrong."""
    root = child_dir(path, 'romfs') or path
    if not any(not n.startswith('.') for _, _, names in os.walk(root) for n in names):
        raise ValueError(f'--dlc {path}: no files in it')
    for part in reversed(path.resolve().parts):
        for found in re.finditer(r'(?<![0-9A-Fa-f])[0-9A-Fa-f]{16}(?![0-9A-Fa-f])', part):
            index = int(found.group(), 16) & 0xFFF
            if not index:
                continue
            if index >= AOC_MAX:
                raise ValueError(f'--dlc {path}: the title id {found.group()} gives add-on index {index}, outside '
                                 f'0..{AOC_MAX - 1}')
            return root, index, f'title id {found.group()} in the folder name'
    return root, 1, 'no title id in the folder name, so the first add-on'


def source_inputs(source):
    """--source as (nup, exefs, romfs): a file is a .nup, a folder holds exefs/ and romfs/. RecompLauncher hands over
    the player's copy as one path of either kind. None when it is neither."""
    if source.is_file():
        return source, None, None
    if not source.is_dir():
        return None
    exefs, romfs = child_dir(source, 'exefs'), child_dir(source, 'romfs')
    if exefs is None or romfs is None:
        return None
    return None, exefs, romfs


def forget_prepared(argv):
    """A --prepare run removes RecompLauncher's prepare.done marker (installer/bananza.py PREPARE_DONE) before it reads
    the rest of the command line: a run refused here, by argparse or by Parser.error, must not leave the marker of an
    older build, or the launcher counts the game as set up and Play starts that build. --dest is read by hand because
    the full parse can be what fails; like argparse, the last one counts. bananza.main removes the marker again and
    reports it when that fails."""
    dest = None
    for i, arg in enumerate(argv):
        if arg == '--dest' and i + 1 < len(argv):
            dest = argv[i + 1]
        elif arg.startswith('--dest='):
            dest = arg[len('--dest='):]
    if dest:
        from .bananza import PREPARE_DONE
        try:
            (Path(dest) / PREPARE_DONE).unlink(missing_ok=True)
        except OSError:
            pass


def main(argv=None):
    ensure_utf8_stdio()
    # No abbreviated options: forget_prepared and the --prepare check below read the command line by the full names,
    # so `--des X` or `--prep` is refused instead of running as --dest or --prepare with the old marker left in place
    ap = Parser(prog='python -m installer', description=__doc__.splitlines()[0], allow_abbrev=False)
    ap.prepare = '--prepare' in (sys.argv[1:] if argv is None else argv)
    if ap.prepare:
        forget_prepared(sys.argv[1:] if argv is None else list(argv))
    ap.add_argument('--base', type=Path, help='base game, XCI or NSP')
    ap.add_argument('--update', type=Path,
                    help='Bananza: a separately dumped 3.2.0 update .nup for the game given with --source, or with no '
                         '--source the one already built in --dest. TotK (with --base or --keys): the update NSP, '
                         '1.1.1, 1.2.1 or 1.4.3')
    ap.add_argument('--dlc', type=Path,
                    help='Bananza: a separately dumped add-on content .nup, like --update, or the add-on content extracted '
                         'to a folder (its romfs/ folder, or the files themselves); it works beside a game .nup and '
                         'beside exefs/ and romfs/ folders')
    ap.add_argument('--keys', type=Path, help='prod.keys')
    ap.add_argument('--lang', help='game language, a Switch language code (en-US, en-GB, ja, de, ru, ...)')
    ap.add_argument('--dest', type=Path, required=True, help='install folder')
    ap.add_argument('--root', type=Path, help='release folder or repository (default: the folder above installer/)')
    ap.add_argument('--temp', type=Path, help='temp folder (default for Bananza: .dkb-setup beside the install folder, '
                                              'or inside it for the AppImage; for TotK .setup-temp in the install '
                                              'folder; build/install-temp in a Windows checkout)')
    ap.add_argument('--verify', action='store_true', help='hash every kept file, also those this release made')
    ap.add_argument('--clean', action='store_true',
                    help='Bananza: delete the kept build files (generated C, objects, logs) of the install in --dest')
    ap.add_argument('--uninstall', action='store_true',
                    help='Bananza: remove the install in --dest and its build files; keeps profile/ and dkb.ini')
    ap.add_argument('--delete-saves', action='store_true', help='with --uninstall: also delete profile/ and dkb.ini')
    ap.add_argument('--game', choices=('bananza', 'totk'), help='game profile (.nup and folder inputs select Bananza)')
    ap.add_argument('--nup', type=Path, action='append',
                    help='Bananza .nup container (base 1.0.0, with or without update 3.2.0). Repeat it to give the base, '
                         'the update and the add-on content as separate files')
    ap.add_argument('--nup-package', choices=('latest', 'base'),
                    help='what to install from the .nup: latest (default: the newest update, as Eglantine runs it) '
                         'or base (1.0.0 even when the container also holds an update)')
    ap.add_argument('--exefs', type=Path, help='Bananza 1.0.0 or 3.2.0 ExeFS folder')
    ap.add_argument('--romfs', type=Path, help='Bananza loose RomFS folder or packed romfs.bin/index.json folder')
    ap.add_argument('--romfs-in-place', action='store_true',
                    help='Bananza: the game reads the --romfs folder where it is instead of a 9 GB packed copy in the '
                         'install; the folder must stay there (romfs_dir in dkb.ini). With --nup the game reads the files out '
                         'of the .nup files, which must stay there (romfs_nup in dkb.ini; not for .nx)')
    ap.add_argument('--source', type=Path,
                    help='Bananza: a .nup file or a folder containing exefs/ and romfs/. With a file, '
                         'add --nup for each separately dumped update or add-on')
    ap.add_argument('--prepare', action='store_true',
                    help='for RecompLauncher (recomplauncher.json): print "progress <0..1> <text>" lines instead of '
                         'JSON events')
    ap.add_argument('--package', type=Path, help='tool package with llvm/, runtime/deps/ and bin/')
    ap.add_argument('--toolchain', type=Path, help='LLVM toolchain directory')
    ap.add_argument('--deps', type=Path, help='build dependency directory with include/ and lib/')
    ap.add_argument('--ninja', type=Path, help='Ninja executable')
    ap.add_argument('--dll-dir', type=Path, help='runtime DLL directory (Windows)')
    ap.add_argument('--translator', type=Path, help='prebuilt translator, with matching .id beside it')
    ap.add_argument('--dotnet', type=Path, help='portable .NET 10 dotnet executable, when building the translator')
    ap.add_argument('--fsr4', choices=('accept', 'off'),
                    help='Bananza: accept: fetch AMD FSR 4 (FidelityFX SDK, installer/fsr4.py) next to dkb.exe, having '
                         f'read and accepted AMD\'s license of that release, {fsr4.PAGE}; off: stop fetching it')
    ap.add_argument('--fsr4fi', choices=('accept', 'off'),
                    help='Bananza, Linux: accept: fetch AMD\'s frame generation library (installer/fsr4.py) into the '
                         'work folder and make the FSR 4 frame generation pack fsr4fi-pack next to the game from it '
                         '(installer/fsr4fi.py), having read and accepted AMD\'s license of that release, '
                         f'{fsr4.PAGE}; off: stop making it (the pack stays)')
    ap.add_argument('--fsr4fi-pack', action='store_true',
                    help='Bananza: make the FSR 4 frame generation pack fsr4fi-pack in --dest from '
                         'amd_fidelityfx_framegeneration_vk.dll put in the fsr_dir folder or beside the game, as the '
                         'launcher does before play (installer/fsr4fi.py), and exit: 0 when the pack is ready or '
                         'there is nothing to make it from')
    ap.add_argument('--dlss', choices=('accept', 'off'),
                    help='Bananza: accept: fetch NVIDIA DLSS (installer/dlss.py; Windows and Linux) next to the game, having '
                         f'read and accepted NVIDIA\'s license of that release, {dlss.PAGE}; off: stop fetching it')
    ap.add_argument('--renhdrum', choices=('on', 'off'),
                    help='Bananza: off: do not fetch RenHDrum (its library, installer/renhdrum.py) and leave files already next '
                         'to the game alone; on (the default): fetch it. A later setup keeps the choice')
    ap.add_argument('--wide-layouts', choices=('on', 'off'),
                    help='Bananza: off: skip generating the UltraWide and 16:10 RomFS layout folders without changing existing ones; '
                         'on (the default): generate them. A later setup keeps the choice')
    ap.add_argument('--add-mod', type=Path, action='append',
                    help='copy a mod .zip into <dest>/mods/ and unpack it (repeatable); nothing is rebuilt')
    ap.add_argument('--jobs', type=int, default=6, help='Bananza worker limit (default 6)')
    ap.add_argument('--no-update-check', action='store_true',
                    help='do not ask GitHub for a newer release (also DKB_NO_UPDATE_CHECK=1)')
    args = ap.parse_args(argv)
    # Bananza's separately dumped update and add-on content, each its own option so a failure can name the file the
    # player picked (recomplauncher.json passes --update={input:update} and --dlc={input:dlc}). --update with --base or
    # --keys, for TotK or on a TotK install folder stays TotK's update NSP.
    totk = args.game == 'totk' or args.base or args.keys or (args.dest / statefile.NAME).is_file()
    args.addons, args.dlc_dirs = [], []
    if args.update and not totk:
        args.addons.append(('update', args.update))
        args.update = None
    if args.dlc:
        if totk:
            ap.error('--dlc is for Bananza')
        if args.dlc.is_dir():   # a folder is packed by its own step; a .nup goes with the game's
            try:
                args.dlc_dirs.append(dlc_folder(args.dlc))
            except ValueError as error:
                ap.error(str(error), wrong_input='dlc')
        else:
            args.addons.append(('dlc', args.dlc))
    # Checked here only beside the copy. Without --source the launcher builds again from what the install kept
    # (prepare.keeps_copy) and still passes the files the player picked once, which may be deleted along with the
    # copy: bananza.py preflight drops those the kept build already holds and refuses the others.
    for name, path in args.addons if args.source else ():
        if not path.is_file():
            ap.error(f'--{name} {path}: no such file', wrong_input=name)
    # The launcher input each file came from, for `wrong-input` lines; a plain --nup beside the copy is none
    args.input_files = {**{str(p.resolve()): None for p in (args.nup or [])},
                        **{str(p.resolve()): name for name, p in args.addons}}
    if args.source:
        if args.exefs or args.romfs:
            ap.error('--source replaces --exefs and --romfs')
        found = source_inputs(args.source)
        if found is None:
            ap.error(f'--source {args.source}: neither a .nup file nor a folder with exefs/ and romfs/ in it',
                     wrong_input='game')
        archive, args.exefs, args.romfs = found
        if archive:
            args.nup = [archive, *(args.nup or []), *(p for _, p in args.addons)]
            args.addons = []
        elif args.addons:
            name = args.addons[0][0]
            ap.error(f'--{name}: separate update and DLC files go with a .nup, not with a folder of exefs/ and romfs/',
                     wrong_input=name)

    if args.fsr4fi_pack:
        from .fsr4fi import pack_main
        return pack_main(args)
    if args.delete_saves and not args.uninstall:
        ap.error('--delete-saves needs --uninstall')
    if args.add_mod:
        from .bananza import add_mod_main
        return add_mod_main(args)
    if args.uninstall:
        from .bananza import uninstall_main
        return uninstall_main(args)
    if args.clean:
        from .bananza import clean_main
        return clean_main(args)

    # Only for a person at a terminal: the window checks by itself, and its CLI subprocess and the tests are not a tty.
    if sys.stdout.isatty() and not update.disabled(args.no_update_check):
        found = update.newer_release(layouts.find(args.root).release)
        if found:
            Reporter().warning('warn.update_available', tag=found[0], url=found[1])

    # --prepare is RecompLauncher's step, which only Bananza's recomplauncher.json declares: a run without the copy
    # (prepare.keeps_copy) on a folder that has no finished state yet is the Bananza setup asking for the copy too
    if (args.game == 'bananza' or args.nup or args.addons or args.dlc_dirs or args.nup_package or args.exefs or args.romfs or
            (args.game is None and (args.dest / 'dkb-install.json').is_file()) or (args.prepare and not totk)):
        if args.game == 'totk':
            ap.error('--nup/--exefs/--romfs require --game bananza')
        from .bananza import main as bananza_main
        return bananza_main(args)

    from .steps import all_steps   # legacy extraction needs Python 3.14; folder installs do not import it

    # The window cancels with Ctrl+Break to the installer's process group (CREATE_NEW_PROCESS_GROUP), which also reaches
    # the tools it runs; Python's default for it ends the process without recording anything.
    for name in ('SIGBREAK', 'SIGTERM'):
        if hasattr(signal, name):
            signal.signal(getattr(signal, name), cancel)
    layout = layouts.find(args.root)
    dest = args.dest.resolve()
    base = args.temp or layout.temp
    temp = temp_folder(base.resolve(), dest) if base else dest / TEMP_IN_DEST
    log = temp / 'logs' / time.strftime('install-%Y%m%d-%H%M%S.log')
    rep = Reporter(log_path=log)
    t0 = time.monotonic()
    try:
        state = statefile.load(dest)
    except statefile.StateError as e:
        rep.error(e.id, {'path': str(e.path)})
        rep.emit('end', result='failed', seconds=0)
        return 1
    ctx = Context(layout, dest, temp, rep, args, state=state, verify=args.verify)
    steps = all_steps()
    rep.emit('start', release=layout.release, mode=ctx.mode, dev=layout.dev, dest=str(dest), log=str(log),
             steps=[s.id for s in steps])
    result = run_steps(steps, ctx)
    rep.emit('end', result=result, seconds=round(time.monotonic() - t0, 1))
    rep.close()
    return EXIT[result]
