"""The installer window without Tk: text catalogs, the form, the event model and the CLI subprocess.

gui.py draws; everything it decides lives here so tests/installer_gui_test.py runs it headless.

    Catalog      text of an id in the window language (installer/text/<lang>.json), English when that lacks it
    Form         what the player entered; command() and problems() build and check the CLI call
    Model        folds the CLI's JSON events (events.py) into step states, progress, space, errors and the result
    Process      runs `python -m installer ...`, cancels it with Ctrl+Break and feeds lines to a queue
"""
import ctypes
import json
import os
import queue
import re
import signal
import subprocess
import sys
import threading
import time
from dataclasses import dataclass
from pathlib import Path

from . import ini
from . import state as statefile
from .events import render

TEXT = Path(__file__).resolve().parent / 'text'
# Every language the game ships: 'zh' is Simplified Chinese, 'pt-BR' Brazilian Portuguese. The first four came first and
# keep their codes, which settings files already hold.
UI_LANGUAGES = ('en', 'ru', 'zh', 'it', 'ja', 'fr', 'de', 'es', 'nl', 'ko', 'zh-Hant', 'pl', 'th', 'pt-BR')
# Each window language under its own name, for the language list.
UI_LANGUAGE_NAMES = {'en': 'English', 'ru': 'Русский', 'zh': '简体中文', 'it': 'Italiano', 'ja': '日本語', 'fr': 'Français',
                     'de': 'Deutsch', 'es': 'Español', 'nl': 'Nederlands', 'ko': '한국어', 'zh-Hant': '繁體中文', 'pl': 'Polski',
                     'th': 'ไทย', 'pt-BR': 'Português (Brasil)'}
NUP_SEP = '|'   # between the files of the .nup field: not a character a Windows file name can hold
STEP_ORDER = ('check', 'extract', 'lift', 'compile', 'prepare', 'cleanup')
DKB_STEP_ORDER = ('check', 'dkb_data', 'dkb_aoc_folder', 'dkb_translator', 'lift', 'compile', 'dkb_shaders', 'dkb_wide', 'dkb_prompts',
                  'dkb_fsr4', 'dkb_fsr4fi', 'dkb_dlss', 'dkb_renhdrum', 'dkb_verify', 'cleanup')
# message parameter -> catalog id prefix of the names that replace its raw values
PARAM_NAMES = {'lang': 'lang.', 'known': 'lang.', 'step': 'step.', 'input': 'param.input.'}
LANG_RU = 0x19   # primary language id of Russian in a Windows LANGID
LANG_ZH = 0x04   # primary language id of Chinese, Simplified or Traditional, in a Windows LANGID
LANG_IT = 0x10   # primary language id of Italian in a Windows LANGID


def load_texts(lang):
    path = TEXT / f'{lang}.json'
    return json.loads(path.read_text(encoding='utf-8')) if path.is_file() else {}


class Catalog:
    """Window text: ids from text/<lang>.json, then text/en.json, then the id itself."""

    def __init__(self, lang='en', game='totk'):
        self.game = game
        self.english = load_texts('en')
        self.set_language(lang)

    def set_language(self, lang):
        self.lang = lang if lang in UI_LANGUAGES else 'en'
        self.texts = load_texts(self.lang)

    def has(self, id):
        return id in self.texts or id in self.english

    def __call__(self, id, **params):
        if self.game == 'bananza' and self.has('dkb.' + id):
            id = 'dkb.' + id
        text = self.texts.get(id) or self.english.get(id)
        if text is None:
            return id
        values = {k: self.param(k, v) for k, v in params.items()}
        if self.game == 'bananza':
            values['game_exe'] = 'dkb.exe' if os.name == 'nt' else 'dkb'
        return render({id: text}, id, values)

    def param(self, name, value):
        """A message parameter as the player should read it: language codes, step ids and input names become the
        catalog's names (the ones the pickers and the step list show); the rest stays as it is."""
        prefix = PARAM_NAMES.get(name)
        if prefix:
            if isinstance(value, (list, tuple)):
                return ', '.join(self.param(name, v) for v in value)
            ident = prefix + str(value)
            if self.has(ident):
                return self(ident)
            if name == 'known':
                return ', '.join(self(prefix + c) if self.has(prefix + c) else c for c in str(value).split(', '))
        return flat(value)


def flat(value):
    return ', '.join(str(v) for v in value) if isinstance(value, (list, tuple)) else value


def ui_language_of(tag):
    """The window language for a locale tag or name ('pt_BR.UTF-8', 'zh-TW', 'Japanese_Japan'), else None."""
    tag = (tag or '').lower().replace('_', '-')
    if tag.startswith(('zh', 'chinese')):
        return 'zh-Hant' if any(s in tag for s in ('hant', '-tw', '-hk', '-mo', 'taiwan', 'hong kong', 'traditional')) else 'zh'
    names = {'russian': 'ru', 'italian': 'it', 'japanese': 'ja', 'french': 'fr', 'german': 'de', 'spanish': 'es',
             'dutch': 'nl', 'korean': 'ko', 'polish': 'pl', 'thai': 'th', 'portuguese': 'pt-BR'}
    for name, code in names.items():
        if tag.startswith(name):
            return code
    primary = tag.split('-')[0].split('.')[0]
    if primary == 'pt':
        return 'pt-BR'
    return primary if primary in UI_LANGUAGES and len(primary) == 2 else None


# Windows primary language ids (the low 10 bits of a LANGID) of the window languages.
WINDOWS_PRIMARY = {LANG_RU: 'ru', LANG_IT: 'it', 0x11: 'ja', 0x0c: 'fr', 0x07: 'de', 0x0a: 'es', 0x13: 'nl', 0x12: 'ko',
                   0x15: 'pl', 0x1e: 'th', 0x16: 'pt-BR'}


def windows_ui_language():
    """The window language for the display language (Windows; elsewhere LC_ALL, LC_MESSAGES or LANG): one of
    UI_LANGUAGES, 'en' when the display language is none of them. Chinese is 'zh-Hant' for Taiwan, Hong Kong and Macao,
    'zh' otherwise."""
    if os.name != 'nt':
        loc = os.environ.get('LC_ALL') or os.environ.get('LC_MESSAGES') or os.environ.get('LANG') or ''
        return ui_language_of(loc) or 'en'
    try:
        langid = ctypes.windll.kernel32.GetUserDefaultUILanguage()
    except (AttributeError, OSError):
        return 'en'
    primary, sub = langid & 0x3ff, langid >> 10
    if primary == LANG_ZH:
        return 'zh-Hant' if sub in (0x01, 0x03, 0x05) else 'zh'   # SUBLANG_CHINESE_TRADITIONAL, _HONGKONG, _MACAU
    return WINDOWS_PRIMARY.get(primary, 'en')


def default_game_language(ui):
    return {'zh': 'zh-Hans', 'pt-BR': 'pt-BR'}.get(ui, ui if ui in ('ru', 'it', 'ja', 'fr', 'de', 'es', 'nl', 'ko', 'zh-Hant') else 'en-US')   # pl, th: update 3.2.0 only


def gib(n):
    """Bytes as decimal gigabytes with one digit, the unit the check.disk_space message uses."""
    return f'{n / 1e9:.1f}'


def amount(cat, done, total, unit):
    """'6.0 / 16.0 GB', '120 / 4000 files'..., the progress of a phase whose size is known."""
    if unit == 'bytes':
        return cat('ui.amount_bytes', done=gib(done or 0), total=gib(total))
    id = f'ui.amount_{unit}'
    return cat(id if cat.has(id) else 'ui.amount_other', done=done or 0, total=total, unit=unit or '')


# ---- the form ----------------------------------------------------------------------------------------------------

@dataclass
class Form:
    base: str = ''
    update: str = ''
    keys: str = ''
    lang: str = ''
    dest: str = ''
    game: str = 'totk'
    exefs: str = ''
    romfs: str = ''
    package: str = ''
    dlc: str = ''   # Bananza: --dlc, an extracted add-on content folder (optional)
    nup: str = ''
    romfs_in_place: bool = False   # Bananza: --romfs-in-place, the game reads the RomFS folder where it is
    dlss: str = ''   # Bananza: the same for NVIDIA DLSS
    renhdrum: str = ''   # Bananza: 'off' when the RenHDrum box is cleared, '' otherwise (on is the default)
    wide_layouts: bool = True   # Bananza: build the optional UltraWide and 16:10 RomFS overlays
    fsr4: str = ''   # Bananza: 'accept' (the user accepted AMD's license in the window), 'off', or '' to keep the record
    fsr4fi: str = ''   # Bananza, Linux: the same for the FSR 4 frame generation pack

    def installed_state(self):
        """The recorded state of the install folder (totk-install.json), or None. Never raises."""
        if not self.dest.strip():
            return None
        try:
            return statefile.load(Path(self.dest.strip()), 'dkb-install.json' if self.game == 'bananza' else statefile.NAME)
        except statefile.StateError:
            return None

    def nup_files(self):
        """The .nup field as paths: one, or the base, update and add-on files joined with NUP_SEP."""
        return [f.strip() for f in self.nup.split(NUP_SEP) if f.strip()]

    def update_mode(self):
        return self.installed_state() is not None

    def problems(self):
        """Ids of the entries that are missing or wrong, in screen order. A folder with totk-install.json needs only
        itself; the CLI asks for the game files when it must extract again."""
        found = []
        update = self.update_mode()
        if not self.dest.strip():
            found.append('ui.need_dest')
        if self.game == 'bananza':
            nup = self.nup.strip()
            if nup:   # a .nup replaces both folders
                if not all(Path(f).is_file() for f in self.nup_files()):
                    found.append('dkb.need_nup')
                if self.exefs.strip() or self.romfs.strip():
                    found.append('dkb.nup_and_folders')
            for name in ('exefs', 'romfs'):
                value = getattr(self, name).strip()
                if not value and not update and not nup:
                    found.append('dkb.need_' + name)
                elif value and not Path(value).is_dir():
                    found.append('dkb.need_' + name)
            if self.package.strip() and not Path(self.package.strip()).is_dir():
                found.append('dkb.need_package')
            if self.dlc.strip() and not Path(self.dlc.strip()).is_dir():
                found.append('dkb.need_dlc')
            return found
        if not update:
            for name in ('base', 'update', 'keys'):
                value = getattr(self, name).strip()
                if not value:
                    found.append(f'ui.need_{name}')
                elif not Path(value).is_file():
                    found.append(f'ui.missing_{name}')
            if self.lang not in ini.LANGUAGES:
                found.append('ui.need_lang')
        else:
            for name in ('base', 'update', 'keys'):
                value = getattr(self, name).strip()
                if value and not Path(value).is_file():
                    found.append(f'ui.missing_{name}')
        return found

    def command(self, python, root=None, temp=None, verify=False, tools=None):
        cmd = [str(python), '-m', 'installer']
        fields = (('--base', self.base), ('--update', self.update), ('--keys', self.keys),
                  ('--lang', self.lang), ('--dest', self.dest))
        if self.game == 'bananza':
            cmd += ['--game', 'bananza']
            fields = (*(('--nup', f) for f in self.nup_files()), ('--exefs', self.exefs), ('--romfs', self.romfs), ('--package', self.package),
                      ('--dlc', self.dlc), ('--lang', self.lang), ('--dest', self.dest))
        for flag, value in fields:
            if value.strip():
                cmd += [flag, value.strip()]
        if root:
            cmd += ['--root', str(root)]
        if temp:
            cmd += ['--temp', str(temp)]
        if verify:
            cmd.append('--verify')
        # With a RomFS folder the game reads it in place; with .nup files (not .nx, which keep files in blocks) it reads
        # them in place through the map setup writes (runtime/romfs.c .nup mode).
        nups = self.nup_files()
        if self.game == 'bananza' and self.romfs_in_place and (
                self.romfs.strip() or (nups and not any(f.strip().lower().endswith('.nx') for f in nups))):
            cmd.append('--romfs-in-place')
        if self.game == 'bananza' and self.fsr4:
            cmd += ['--fsr4', self.fsr4]
        if self.game == 'bananza' and self.fsr4fi:
            cmd += ['--fsr4fi', self.fsr4fi]
        if self.game == 'bananza' and self.dlss:
            cmd += ['--dlss', self.dlss]
        if self.game == 'bananza' and self.renhdrum:
            cmd += ['--renhdrum', self.renhdrum]
        if self.game == 'bananza':
            cmd += ['--wide-layouts', 'on' if self.wide_layouts else 'off']
        if self.game == 'bananza':
            for flag, value in (tools or {}).items():
                if value is not None:
                    cmd += ['--' + flag.replace('_', '-'), str(value)]
        return cmd


# ---- dkb.ini settings of the launcher's Settings page ----------------------------------------------------------

# (key, section, default, choices, editable): the keys dkb.ini.example documents under these sections, with its default
# and the values it lists. A fixed choice is a readonly list; an editable one offers common values and takes others.
INI_KEYS = (
    ('window_mode', 'display', 'windowed', ('windowed', 'borderless', 'fullscreen'), False),
    ('output_res', 'display', '1920x1080', ('1280x720', '1920x1080', '2560x1440', '3840x2160'), True),
    ('scene_res', 'display', 'auto', ('auto', 'full', '1.5', '2.0', '3.0'), True),
    ('upscaler', 'display', 'fsr', ('fsr', 'bilinear', 'dlss', 'fsr3', 'fsr4'), False),
    ('aspect', 'display', 'fit', ('fit', 'stretch'), False),
    ('fps_limit', 'frame rate', '60', ('30', '40', '45', '60', '90', '120', '144', 'display', 'unlimited'), True),
    ('volume', 'audio', '100', ('0', '25', '50', '75', '100'), True),
    ('rumble', 'input', '1', ('0', '1'), False),
    ('rumble_strength', 'input', '130', ('0', '50', '100', '130', '200', '300'), True),
    ('trigger_threshold', 'input', '50', ('5', '25', '50', '75', '95'), True),
)


def ini_values(text):
    """The value of each INI_KEYS key: the active line of dkb.ini's text (ini.get_value), else the example's default."""
    return {key: ini.get_value(text, key) or default for key, _s, default, _c, _e in INI_KEYS}


def ini_changes(text, old, new):
    """text with the keys whose value differs between old and new written (ini.set_value); the others stay as they
    are, commented or not. An emptied value counts as unchanged."""
    for key, section, _d, _c, _e in INI_KEYS:
        value = new.get(key, '').strip()
        if value and value != old.get(key):
            text = ini.set_value(text, key, value, section)
    return text


# ---- the launcher ------------------------------------------------------------------------------------------------

SETTINGS = 'launcher.json'
GAME_EXE = 'dkb.exe' if os.name == 'nt' else 'dkb'


@dataclass
class Launcher:
    """How installer/launcher/launcher.c started the window: its base folder (DKB-Recomp), the launcher exe, and
    whether an older version just handed over after an update (installer/update.py start_version)."""
    base: Path
    exe: Path | None = None
    after_update: bool = False
    allow_downgrade: bool = False

    @property
    def temp(self):
        """The installer's work folder: one for every version, so an update reuses the generated code and objects."""
        return self.base / 'temp'

    @property
    def log(self):
        return self.base / 'logs' / 'launcher.log'

    def note(self, text):
        """One line of the update log (what was checked, downloaded, verified, started); never fails."""
        try:
            self.log.parent.mkdir(parents=True, exist_ok=True)
            with open(self.log, 'a', encoding='utf-8') as f:
                f.write(time.strftime('%Y-%m-%d %H:%M:%S ') + text + '\n')
        except OSError:
            pass


@dataclass
class Settings:
    """launcher.json in the base folder: the install folder and whether to look for a new release at start."""
    dest: str = ''
    check_updates: bool = True
    skip_tag: str = ''   # the release the player chose "Skip this version" for: the window stops asking about that one

    @classmethod
    def load(cls, base):
        try:
            data = json.loads((Path(base) / SETTINGS).read_text(encoding='utf-8'))
        except (OSError, ValueError):
            return cls()
        if not isinstance(data, dict):
            return cls()
        return cls(dest=data['dest'] if isinstance(data.get('dest'), str) else '',
                   check_updates=data.get('check_updates') is not False,
                   skip_tag=data['skip_tag'] if isinstance(data.get('skip_tag'), str) else '')

    def save(self, base):
        path = Path(base) / SETTINGS
        tmp = path.with_name(SETTINGS + '.tmp')
        try:
            path.parent.mkdir(parents=True, exist_ok=True)
            tmp.write_text(json.dumps({'dest': self.dest, 'check_updates': self.check_updates,
                                  'skip_tag': self.skip_tag}, indent=1, ensure_ascii=False) + '\n', encoding='utf-8')
            os.replace(tmp, path)
        except OSError:
            pass


def default_dest(base):
    """The install folder the form proposes on a first start: beside the launcher's folder, never inside it, so that
    deleting the launcher's tools never deletes the saves."""
    return str(Path(base).parent / 'DKB-Bananza')


VERIFY_INPUTS = ('compile', 'dkb_translator')   # the steps whose keys make up dkb_verify's (installer/bananza.py Prepare.key)


def install_state(dest):
    """'ready' when dest holds a finished Bananza install, 'unfinished' when it holds a started one, None when it holds
    none. Finished: the game exe is there and the check (dkb_verify, which runs the exe's self-test) is newer than the
    steps it checks, VERIFY_INPUTS. A setup run that stopped after one of them reran (an update's compile that put a new
    dkb.exe in place) leaves a record newer than the check, so Play waits for the setup to finish; one that stopped
    earlier left the old game as it was (the runner records a step only once it is done). Other steps (the shaders, the
    wide layouts, the prompts) do not count: the runner itself does not run the check again after them, so a record
    of theirs newer than the check is a finished setup run, not a stopped one."""
    if not dest or not dest.strip():
        return None
    try:
        state = statefile.load(Path(dest.strip()), 'dkb-install.json')
    except statefile.StateError:
        return None
    if state is None:
        return None
    steps = state.get('steps', {})
    check = steps.get('dkb_verify')
    if not isinstance(check, dict) or not (Path(dest.strip()) / GAME_EXE).is_file():
        return 'unfinished'
    newest = max((str(steps[s].get('finished', '')) for s in VERIFY_INPUTS if isinstance(steps.get(s), dict)), default='')
    return 'ready' if str(check.get('finished', '')) >= newest else 'unfinished'


def update_status(offer, error, allow_downgrade=False):
    """The home screen's update line as (id, params), and whether its Update button shows."""
    from . import update
    if error is not None:
        return ('ui.update_offline', {'detail': error}), False
    if offer is None:
        return ('ui.update_off', {}), False
    if offer.direction > 0:
        return (('ui.update_offer' if offer.manifest else 'ui.update_page_only'), {'tag': offer.tag}), \
            update.may_install(offer, allow_downgrade)
    if offer.direction < 0:
        return ('ui.update_older', {'tag': offer.tag}), update.may_install(offer, allow_downgrade)
    return ('ui.update_none', {}), False


def next_check_ms(error):
    """Milliseconds until the launcher's next release check: 15 minutes after a check that failed (offline, so the
    next one soon finds the network back), 6 hours after one that was answered."""
    return 15 * 60 * 1000 if error else 6 * 3600 * 1000


def should_ask(offer, offered, skip_tag, asked_tag):
    """True when the window should ask the player about this check's answer: an installable release newer than this
    one (offered, from update_status) whose tag is neither the skipped one (saved) nor the one already asked in this
    window (asked_tag)."""
    return bool(offered and offer is not None and offer.direction > 0 and offer.tag not in (skip_tag, asked_tag))


def release_page(url):
    """url when it is a page on https://github.com/ (where every release page is), else None: the home screen opens
    no other link it was handed"""
    return url if isinstance(url, str) and url.startswith('https://github.com/') and '\\' not in url else None


def previous_version(base, own):
    """The tag the home screen can go back to: versions/previous.txt's, when it is not `own` (the running version) and
    its folder still holds its Python; else None."""
    from . import update
    tag = update.read_pointer(base, 'previous')
    if not tag or tag == own or not update.version_python(Path(base) / 'versions' / tag).is_file():
        return None
    return tag


def play_command(dest):
    return [str(Path(dest) / GAME_EXE)]


def play_env(layout):
    """The environment the game starts with: ours plus DKB_TOOLS_VERSION, the setup tools' release, so the game can warn
    when it was built by a different version (runtime/main.c rt_stale_tools). No layout: unchanged."""
    env = dict(os.environ)
    if layout is not None:
        env['DKB_TOOLS_VERSION'] = layout.release
    return env


WARM_PROGRESS_RE = re.compile(r'^warm-shaders:\s*(\d+)\s*/\s*(\d+)\s*$')


def parse_warm_progress(line):
    """'up-to-date', (done, total) from a --warm-shaders[-if-needed] stdout line, else None."""
    s = line.strip()
    if s == 'warm-shaders: up-to-date':
        return 'up-to-date'
    m = WARM_PROGRESS_RE.match(s)
    if m:
        return int(m.group(1)), int(m.group(2))
    return None


def warm_command(dest, if_needed=True):
    return [str(Path(dest) / GAME_EXE), '--warm-shaders-if-needed' if if_needed else '--warm-shaders']


def translate_command(dest):
    return [str(Path(dest) / GAME_EXE), '--translate-shaders']


def libraries_failed(dest):
    """True when setup recorded dkb_shaders.libraries = False (installer/bananza.py Shaders.run): the driver crashed
    building the pipeline libraries, so the automatic warm is not retried. The record holds no driver information, so a
    changed GPU or driver does not clear it; the player runs --warm-shaders by hand then."""
    try:
        state = statefile.load(Path(dest), 'dkb-install.json')
    except statefile.StateError:
        return False
    record = (state or {}).get('steps', {}).get('dkb_shaders')
    return isinstance(record, dict) and record.get('libraries') is False


def needs_legacy_warm(dest):
    """For an older dkb.exe without --warm-shaders-if-needed: True if lib-warm.progress remains (an interrupted warm)
    and setup did not record dkb_shaders.libraries = False."""
    p = Path(dest)
    return (p / 'shader-prepared.bin').is_file() and (p / 'lib-warm.progress').is_file() and not libraries_failed(p)


def can_translate_shaders(dest, layout):
    """True when shader-prepared.bin is missing and extracted romfs/index.json + census tool exist to generate it."""
    p = Path(dest)
    return (p / 'romfs' / 'index.json').is_file() and layout is not None and (layout.tools / 'dkb_shader_census.py').is_file()


def record_libraries_warmed(dest):
    """Best-effort atomic update of dkb-install.json recording steps.dkb_shaders.libraries = True."""
    p = Path(dest)
    try:
        state = statefile.load(p, 'dkb-install.json')
        if not isinstance(state, dict):
            return
        record = state.get('steps', {}).get('dkb_shaders')
        if isinstance(record, dict) and record.get('libraries') is not True:
            record['libraries'] = True
            statefile.save(p, state, 'dkb-install.json')
    except (OSError, statefile.StateError):
        pass


def _kill_proc_tree(proc):
    if proc.poll() is not None:
        return
    if os.name == 'nt':
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(proc.pid)], creationflags=CREATE_NO_WINDOW,
                       capture_output=True)
        if proc.poll() is None:
            proc.kill()
        return
    try:
        os.killpg(proc.pid, signal.SIGKILL)
    except OSError:
        proc.kill()


def _run_precompile_proc(cmd, cwd, on_line=None, cancelled=None):
    if cancelled is not None and cancelled.is_set():
        return None, []
    env = dict(os.environ, PYTHONIOENCODING='utf-8', PYTHONUTF8='1', PYTHONUNBUFFERED='1')
    group = {'creationflags': CREATE_NEW_PROCESS_GROUP | CREATE_NO_WINDOW} if os.name == 'nt' else {'start_new_session': True}
    proc = subprocess.Popen(list(map(str, cmd)), cwd=str(cwd), env=env, stdin=subprocess.DEVNULL,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding='utf-8',
                            errors='replace', bufsize=1, **group)
    done = threading.Event()
    if cancelled is not None:
        def watch():
            while not done.wait(0.1):
                if cancelled.is_set():
                    _kill_proc_tree(proc)
                    return
        threading.Thread(target=watch, daemon=True).start()
    tail = []
    try:
        for line in proc.stdout:
            s = line.rstrip()
            if s:
                tail = (tail + [s])[-10:]
            if on_line:
                on_line(line)
        rc = proc.wait()
    finally:
        done.set()
        if proc.stdout:
            proc.stdout.close()
    if cancelled is not None and cancelled.is_set():
        return None, tail
    return rc, tail


def _run_warm(dest, if_needed, on_phase, on_progress, cancelled):
    state = {'up_to_date': False, 'phase_sent': False}

    def on_line(line):
        parsed = parse_warm_progress(line)
        if parsed == 'up-to-date':
            state['up_to_date'] = True
        elif isinstance(parsed, tuple):
            if not state['phase_sent'] and on_phase:
                state['phase_sent'] = True
                on_phase('warm')
            if on_progress:
                on_progress(parsed[0], parsed[1])

    rc, tail = _run_precompile_proc(warm_command(dest, if_needed=if_needed), dest, on_line=on_line, cancelled=cancelled)
    return rc, tail, state['up_to_date']


def _translate_and_warm(dest, layout, on_phase, on_progress, cancelled):
    if not can_translate_shaders(dest, layout):
        return ('ready', None)
    dest_path = Path(dest)
    try:
        state = statefile.load(dest_path, 'dkb-install.json')
    except statefile.StateError:
        state = None
    game = (state or {}).get('game') or 'dkb100'
    pack = dest_path / 'seed-nvn2.bin'
    try:
        if on_phase:
            on_phase('census')
        if on_progress:
            on_progress(None, None)
        rc, tail = _run_precompile_proc(
            [layout.python, layout.tools / 'dkb_shader_census.py', '--version', game, '--romfs',
             dest_path / 'romfs', '--out', dest_path],
            layout.root, cancelled=cancelled)
        if rc is None:
            return ('cancelled', None)
        if rc != 0:
            detail = '\n'.join(tail[-5:]) or f'exit code {rc}'
            return ('failed', detail)

        if on_phase:
            on_phase('translate')
        if on_progress:
            on_progress(None, None)
        rc, tail = _run_precompile_proc(translate_command(dest_path), dest_path, cancelled=cancelled)
        if rc is None:
            return ('cancelled', None)
        if rc != 0:
            detail = '\n'.join(tail[-5:]) or f'exit code {rc}'
            return ('failed', detail)
    finally:
        pack.unlink(missing_ok=True)

    pack_script = layout.tools / 'pack_shader_cache.py'
    if pack_script.is_file() and (dest_path / 'shader-cache').is_dir():
        if on_phase:
            on_phase('pack')
        if on_progress:
            on_progress(None, None)
        rc, _ = _run_precompile_proc([layout.python, pack_script, dest_path / 'shader-cache'], layout.root,
                                     cancelled=cancelled)
        if rc is None:
            return ('cancelled', None)
        if rc != 0:
            return ('failed', f'pack_shader_cache.py exit code {rc}')

    if libraries_failed(dest_path):
        return ('ok', None)
    if on_phase:
        on_phase('warm')
    if on_progress:
        on_progress(None, None)
    rc, tail, _ = _run_warm(dest_path, if_needed=False, on_phase=None, on_progress=on_progress, cancelled=cancelled)
    if rc is None:
        return ('cancelled', None)
    if rc != 0:
        detail = '\n'.join(tail[-5:]) or f'exit code {rc}'
        return ('failed', detail)
    record_libraries_warmed(dest_path)
    return ('ok', None)


def run_precompile(dest, layout=None, on_phase=None, on_progress=None, cancelled=None):
    """Ensure shaders and driver pipeline libraries in dest are precompiled before launch.

    Returns one of ('ready', None), ('ok', None), ('cancelled', None), or ('failed', detail).
    """
    dest_path = Path(dest)
    try:
        if (dest_path / 'shader-prepared.bin').is_file():
            if libraries_failed(dest_path):
                return ('ready', None)
            rc, tail, up_to_date = _run_warm(dest_path, if_needed=True, on_phase=on_phase, on_progress=on_progress,
                                             cancelled=cancelled)
            if rc is None:
                return ('cancelled', None)
            if rc == 0:
                if not up_to_date:
                    record_libraries_warmed(dest_path)
                return ('ready' if up_to_date else 'ok', None)
            if rc == 2 and any('unknown option' in line for line in tail):
                if needs_legacy_warm(dest_path):
                    if on_phase:
                        on_phase('warm')
                    if on_progress:
                        on_progress(None, None)
                    rc2, tail2, _ = _run_warm(dest_path, if_needed=False, on_phase=None, on_progress=on_progress,
                                              cancelled=cancelled)
                    if rc2 is None:
                        return ('cancelled', None)
                    if rc2 == 0:
                        record_libraries_warmed(dest_path)
                        return ('ok', None)
                    detail = '\n'.join(tail2[-5:]) or f'exit code {rc2}'
                    return ('failed', detail)
                return ('ready', None)
            if rc == 3:
                return _translate_and_warm(dest_path, layout, on_phase, on_progress, cancelled)
            detail = '\n'.join(tail[-5:]) or f'exit code {rc}'
            return ('failed', detail)
        return _translate_and_warm(dest_path, layout, on_phase, on_progress, cancelled)
    except OSError as e:
        return ('failed', str(e))


# ---- events -> state ---------------------------------------------------------------------------------------------

PENDING, RUNNING, DONE, SKIPPED, FAILED = 'pending', 'running', 'done', 'skipped', 'failed'


def parse_line(line):
    """The event dict of a stdout line, or None when it is not a JSON event (a traceback line, noise)."""
    line = line.strip()
    if not line.startswith('{'):
        return None
    try:
        event = json.loads(line)
    except ValueError:
        return None
    return event if isinstance(event, dict) and isinstance(event.get('type'), str) else None


class Model:
    """What the window shows, folded from events. apply() takes one event; nothing else mutates it."""

    def __init__(self, steps=None):
        self.steps = list(steps or STEP_ORDER)
        self.states = {s: PENDING for s in self.steps}
        self.mode = ''
        self.release = ''
        self.log_path = ''
        self.dest = ''
        self.current = None          # step id running
        self.phase = None
        self.done = self.total = None
        self.unit = None
        self.space = None            # the space event
        self.warnings = []           # (id, params)
        self.error = None            # (id, params, step)
        self.result = None           # ok | failed | cancelled once the end event arrived
        self.seconds = None
        self.exit_code = None

    def apply(self, e):
        kind = e['type']
        if kind == 'start':
            self.__init__()   # a new run: nothing of an earlier one stays
            self.steps = list(e.get('steps') or STEP_ORDER)
            self.states = {s: PENDING for s in self.steps}
            self.mode, self.release = e.get('mode', ''), e.get('release', '')
            self.log_path, self.dest = e.get('log', ''), e.get('dest', '')
        elif kind == 'plan':
            for s, reason in (e.get('skip') or {}).items():
                if s in self.states and self.states[s] == PENDING:
                    self.states[s] = SKIPPED
        elif kind == 'step':
            s, state = e.get('step'), e.get('state')
            if s not in self.states:
                self.states[s] = PENDING
                self.steps.append(s)
            if state == 'started':
                self.states[s], self.current = RUNNING, s
                self.phase = self.done = self.total = self.unit = None
            elif state == 'done':
                self.states[s] = DONE
                self.current = None if self.current == s else self.current
            elif state == 'skipped':
                self.states[s] = SKIPPED
        elif kind == 'progress':
            if e.get('step') in self.states and self.states[e['step']] == PENDING:
                self.states[e['step']] = RUNNING
            self.current = e.get('step', self.current)
            self.phase = e.get('phase')
            self.done, self.total, self.unit = e.get('done'), e.get('total'), e.get('unit')
        elif kind == 'space':
            self.space = e
        elif kind == 'warning':
            self.warnings.append((e.get('id', ''), e.get('params') or {}))
        elif kind == 'error':
            self.error = (e.get('id', ''), e.get('params') or {}, e.get('step'))
            if e.get('step') in self.states:
                self.states[e['step']] = FAILED
        elif kind == 'end':
            self.result = e.get('result')
            self.seconds = e.get('seconds')
            self.current = None

    def fraction(self):
        """0..1 of the current phase, or None when its size is unknown."""
        if self.total:
            return max(0.0, min(1.0, (self.done or 0) / self.total))
        return None

    def finish(self, exit_code):
        """The process ended. A missing end event (the process died) counts as failed, or cancelled on exit code 3."""
        self.exit_code = exit_code
        if self.result is None:
            self.result = 'cancelled' if exit_code == 3 else 'failed'
        if self.result == 'failed' and self.error is None:
            self.error = ('ui.process_died', {'code': exit_code}, self.current)
        for s, state in self.states.items():
            if state == RUNNING:
                self.states[s] = FAILED if self.result == 'failed' else PENDING

    def need_text(self, cat):
        """The space line, or '' before the check step reported."""
        sp = self.space
        if not sp:
            return ''
        key = 'ui.space_one' if sp.get('same_disk') or not sp.get('temp_need') else 'ui.space_two'
        return cat(key, path=sp.get('dest', ''), need=gib(sp.get('need', 0)), free=gib(sp.get('free', 0)),
                   temp=sp.get('temp', ''), temp_need=gib(sp.get('temp_need', 0)),
                   temp_free=gib(sp.get('temp_free', 0)))


def describe_event(cat, e):
    """One log line for an event, in the window language."""
    kind = e['type']
    if kind == 'step':
        text = f'{cat("step." + e["step"])}: {cat("ui.state_" + e["state"])}'
        if 'seconds' in e:
            text += f' ({cat("ui.seconds", n=format(e["seconds"], ".1f"))})'
        elif e.get('reason'):
            text += f' ({e["reason"]})'
        return text
    if kind == 'info':
        return cat(e['id'], **(e.get('params') or {}))
    if kind == 'progress':
        text = cat(f'phase.{e["step"]}.{e["phase"]}')
        if e.get('total'):
            text += '  ' + amount(cat, e.get('done'), e['total'], e.get('unit'))
        return text
    if kind in ('warning', 'error'):
        return f'{cat("ui.log_" + kind)}: {cat(e["id"], **(e.get("params") or {}))}'
    if kind == 'space':
        return cat('ui.log_space', need=gib(e.get('need', 0)), free=gib(e.get('free', 0)))
    if kind == 'end':
        return f'{cat("ui.log_end")}: {cat("ui.result_" + str(e.get("result")))}'
    return ''


# ---- the CLI subprocess ------------------------------------------------------------------------------------------

CREATE_NEW_PROCESS_GROUP = 0x200
CREATE_NO_WINDOW = 0x08000000

_BREAK = """
import ctypes, sys, time
k = ctypes.windll.kernel32
pid = int(sys.argv[1])
k.FreeConsole()
if k.AttachConsole(pid):
    k.SetConsoleCtrlHandler(None, True)
    k.GenerateConsoleCtrlEvent(1, pid)
    time.sleep(1)
    k.FreeConsole()
else:
    sys.exit(1)
"""


def send_break(proc, python=None):
    """Ctrl+Break to the process group of proc (started with CREATE_NEW_PROCESS_GROUP). The window itself may have no
    console (pythonw), so a short helper process attaches to the child's console and sends it. Elsewhere SIGTERM to
    proc's session (Process starts it in one of its own), which installer/cli.py handles as Ctrl+Break."""
    if os.name != 'nt':
        try:
            os.killpg(proc.pid, signal.SIGTERM)
            return True
        except OSError:
            return False
    helper = [str(python or sys.executable), '-c', _BREAK, str(proc.pid)]
    flags = CREATE_NO_WINDOW if os.name == 'nt' else 0
    r = subprocess.run(helper, creationflags=flags, capture_output=True)
    return r.returncode == 0


class Process:
    """`python -m installer ...` with its stdout lines going to self.lines (a queue).

    poll() returns the exit code once the process ended and its output is drained, else None."""

    def __init__(self, command, cwd=None, helper_python=None, creationflags=None):
        self.command = command
        self.helper_python = helper_python
        self.lines = queue.Queue()
        env = dict(os.environ, PYTHONIOENCODING='utf-8', PYTHONUTF8='1', PYTHONUNBUFFERED='1')
        if os.name == 'nt':
            flags = (CREATE_NEW_PROCESS_GROUP | CREATE_NO_WINDOW) if creationflags is None else creationflags
            group = {'creationflags': flags}
        else:
            group = {'start_new_session': True}
        self.proc = subprocess.Popen(command, cwd=cwd, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, **group)
        self.cancelled_at = None
        self.reader = threading.Thread(target=self.read, daemon=True)
        self.reader.start()

    def read(self):
        for raw in iter(self.proc.stdout.readline, b''):
            self.lines.put(raw.decode('utf-8', errors='replace'))
        self.proc.stdout.close()

    def cancel(self):
        if self.cancelled_at is None and self.proc.poll() is None:
            self.cancelled_at = time.monotonic()
            send_break(self.proc, self.helper_python)

    def poll(self):
        code = self.proc.poll()
        if code is not None and not self.reader.is_alive() and self.lines.empty():
            return code
        return None

    def kill(self):
        if self.proc.poll() is None:
            self.proc.kill()
