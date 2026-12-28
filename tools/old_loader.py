"""옛 로더가 이번 묶음을 받는지 본다. 게임 안 업데이트가 있는 배포판(2026.12.5부터)의 태그에서 그 판의 설치·소식 코드를 꺼내
그대로 빌드하고, 그 판을 깐 폴더를 흉내 낸 곳에 묶음을 깐다. 이미 깐 사람은 옛 코드로 업데이트하므로, 지금 코드의 시험으로는 알 수 없다.
package.py가 묶을 때마다 부른다.    python tools/old_loader.py <묶음.zip> [update.txt]"""
import io
import re
import subprocess
import sys
import tarfile
import tempfile
import zipfile
from pathlib import Path

import build
import devenv
from devenv import ROOT

SINCE = '2026.12.5'                                        # 게임 안 업데이트가 처음 들어간 판
KNOWN = ('2026.12.5', '2026.12.6', '2026.12.7')            # 적어도 있어야 하는 태그. 얕게 복제한 곳에는 없다
SOURCES = ('install.c', 'crypt.c', 'file.c', 'news.c', 'zip.c', 'source.c')
PLAYERS = {'diavo.exe': b'game', '01.dat': b'save', 'diavo_lang/settings.ini': b'[loader]\r\nlanguage=ko\r\n', 'diavo_lang/my-ko.txt': b'mine'}


def order(tag):
    return [int(n) for n in tag.split('.')]


def git(*args):
    return subprocess.run(['git', *args], cwd=ROOT, capture_output=True, check=True).stdout


def releases():
    """SINCE부터의 배포판 태그. git이 없으면 빈 목록"""
    try:
        names = git('tag', '--list').decode().split()
    except (OSError, subprocess.CalledProcessError):
        return []
    return sorted((n for n in names if re.fullmatch(r'\d{4}\.\d+\.\d+', n) and order(n) >= order(SINCE)), key=order)


def missing():
    have = releases()
    return [t for t in KNOWN if t not in have]


def compiled(tag, folder):
    """그 태그의 로더 코드로 만든 old_loader.c"""
    with tarfile.open(fileobj=io.BytesIO(git('archive', '--format=tar', tag, 'loader/src'))) as t:
        t.extractall(folder, filter='data')
    src, exe = folder / 'loader' / 'src', folder / 'old.exe'
    build.run(build.CC, '-std=c11', '-O1', '-w', '-D_WIN32_WINNT=0x0A00', '-DWIN32_LEAN_AND_MEAN', '-municode', '-static', '-I', src,
              '-o', exe, ROOT / 'tools' / 'old_loader.c', *(src / n for n in SOURCES), '-lbcrypt')
    return exe


def old_install(home, tag):
    """그 판을 깔아 둔 게임 폴더: 플레이어의 것과, 그 판의 묶음이 실은 파일(내용은 대신하는 것)과 그 목록. 깐 파일의 이름을 돌려준다"""
    names = re.search(r'(?ms)^FILES = \((.*?)\)$', git('show', f'{tag}:tools/package.py').decode('utf-8'))[1]
    files = {name: f'{tag} {name}'.encode() for name in re.findall(r"'([^']+)'", names)}
    for name, data in {**PLAYERS, **files, 'diavo_lang/version.txt': build.version_txt(tag, files)}.items():
        (home / name).parent.mkdir(parents=True, exist_ok=True)
        (home / name).write_bytes(data)
    return files


def upgrade(tag, zip_path, update, key, folder):
    """tag의 로더로 zip_path를 깐다. 잘못된 것을 적은 글. 없으면 빈 글"""
    exe, home = compiled(tag, folder), folder / '게임 폴더'
    old = old_install(home, tag)
    command = [exe, f'{home}\\', zip_path, update or '-', tag, *([key] if key else [])]
    done = subprocess.run([str(c) for c in command], capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=60)
    if done.returncode:
        return done.stdout.strip() or f'꺼졌다({done.returncode})'
    with zipfile.ZipFile(zip_path) as z:
        wrong = [n for n in z.namelist() if not (home / n).is_file() or (home / n).read_bytes() != z.read(n)]
        left = [n for n in old if n not in z.namelist() and (home / n).exists()]
    touched = [n for n, data in PLAYERS.items() if not (home / n).is_file() or (home / n).read_bytes() != data]
    extra = [n for n in ('diavo_lang/mine', 'diavo_lang/update') if (home / n).exists()]
    problems = {'묶음과 다르다': wrong, '옛 파일이 남았다': left, '플레이어의 것이 바뀌었다': touched, '남은 폴더': extra}
    return '; '.join(f'{what}: {names}' for what, names in problems.items() if names)


def check(zip_path, update=None, key=None):
    """{태그: 잘못된 것}. update는 같이 낼 update.txt, key는 그것을 서명한 시험 열쇠의 공개 열쇠(없으면 그 판의 진짜 열쇠)"""
    found = {}
    with zipfile.ZipFile(zip_path) as z:
        this = order(z.read('diavo_lang/version.txt').decode().split('\n')[0].strip().removeprefix('version: '))
    for tag in (t for t in releases() if order(t) < this):       # 같은 판을 다시 묶을 때 그 판의 태그는 옛 로더가 아니다
        with tempfile.TemporaryDirectory(prefix='diavo-old-') as folder:
            found[tag] = upgrade(tag, zip_path, update, key and key.hex(), Path(folder))
    return found


def guard(zip_path, release):
    """package.py가 묶은 뒤에 부른다. 받지 못하는 판이 있으면 만든 것을 지우고 멈춘다. 태그가 없으면 배포(release)일 때만 멈춘다"""
    update = zip_path.with_name('update.txt')
    absent = missing()
    if absent:
        why = f'옛 로더 시험을 하지 못했다: git에 태그 {", ".join(absent)}이(가) 없다(얕은 복제면 git fetch --tags)'
        if not release:
            return print('알림:', why)
    else:
        try:
            found = check(zip_path, update if update.exists() else None)
        except BaseException:                             # 시험하지 못한 묶음도 남기지 않는다
            zip_path.unlink(missing_ok=True); update.unlink(missing_ok=True)
            raise
        for tag, problem in found.items():
            print(f'옛 로더 {tag}:', problem or '받는다')
        if not any(found.values()):
            return
        why = '옛 로더가 받지 못하는 묶음이다'
    zip_path.unlink(missing_ok=True); update.unlink(missing_ok=True)
    raise SystemExit(f'{why}. 배포 묶음을 만들지 않는다')


if __name__ == '__main__':
    devenv.use_venv()
    path = Path(sys.argv[1]).resolve()
    result = check(path, Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else None)
    for name, what in result.items():
        print(name, what or '받는다')
    sys.exit(1 if missing() or any(result.values()) else 0)
