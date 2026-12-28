"""처음 켤 때의 언어 창: 게임보다 먼저 뜨고, 멈추고, 그리고, 마우스와 Esc로 다루고, 업데이트 확인을 켜고 끈다.
F9는 창을 열지 않는다. 타이틀과 던전에서 F9를 창으로 넣어도 언어는 그대로고, 게임은 F9를 키 상태로 읽고 계속 돈다."""
import configparser
import ctypes as C
import ctypes.wintypes as W
import sys
import time

from harness import LANG_WINDOW, LANGS, MENU, VK, Check, Game, available, ini_text, u32

check = Check()
BUILD = sys.argv[1] if len(sys.argv) > 1 else '10'
F9 = 0x43                       # DIK_F9. 게임이 키 상태를 읽는 자리(inj)의 바이트
ROWS = len(LANGS)               # 언어 줄. 그 아래에 선을 긋고 업데이트 확인 한 줄
if not available(BUILD):
    print('건너뜀: 원본 게임이 없음'); sys.exit(0)


def height(g):
    r = W.RECT(); u32.GetWindowRect(g.window(LANG_WINDOW), C.byref(r)); return r.bottom - r.top


def saved(g):
    path = g.dir / 'diavo_lang' / 'settings.ini'; ini = configparser.ConfigParser()
    if path.exists():
        ini.read_string(ini_text(path)[0])
    return {s: dict(ini[s]) for s in ini.sections()}


def told(g, section, key, value):
    return g.wait(lambda: saved(g).get(section, {}).get(key) == value, 5, 0.02)


def y_of(row):
    """줄의 가운데 y. 언어 줄과 업데이트 확인 줄 사이에는 선이 있어 업데이트 확인은 13 더 내려간다"""
    return 44 + 28 * row + (13 if row >= ROWS else 0) + 14


def mouse(g, message, y, x=60):
    u32.PostMessageW(g.window(LANG_WINDOW), message, 0, y << 16 | x)


def reached(g):
    """F9를 게임의 키 상태에 넣고, 게임이 읽어 0으로 되돌릴 때까지 기다린다. 읽지 않으면 False"""
    key = g.inj + F9; g.write_at(key, b'\1')
    ok = g.wait(lambda: g.read_at(key, 1) == b'\0', 2, 0.005)
    if not ok and g.alive():
        g.write_at(key, b'\0')
    return ok


def first_window():
    with Game(BUILD, 'window-first', first=True) as g:
        g.start()
        check(g.wait(lambda: g.window(LANG_WINDOW), 40, 0.05), '처음 켜면 언어 창이 뜬다')
        check(g.title(LANG_WINDOW) == '언어 / 言語 / Language', '창 제목: ' + g.title(LANG_WINDOW))
        time.sleep(0.2); before = g.frames(); time.sleep(0.5)
        check(g.frames() == before, '창이 떠 있는 동안 게임이 멈춘다')
        check(height(g) == 44 + 28 * ROWS + 13 + 28 + 42, f'언어 줄 아래에는 업데이트 확인 한 줄뿐이다 (높이 {height(g)})')
        g.shot('window-first', LANG_WINDOW)

        mouse(g, 0x201, 44 + 28 * ROWS + 6); mouse(g, 0x202, 44 + 28 * ROWS + 6); time.sleep(0.3)
        check(g.window(LANG_WINDOW) and not saved(g).get('update'), '줄 사이의 선을 눌러도 아무 일이 없다')
        mouse(g, 0x201, y_of(ROWS)); mouse(g, 0x202, y_of(0)); time.sleep(0.3)
        check(g.window(LANG_WINDOW) and not saved(g).get('update'), '누른 줄과 다른 줄에서 놓으면 아무 일이 없다')
        mouse(g, 0x202, y_of(ROWS)); time.sleep(0.3)
        check(g.window(LANG_WINDOW) and not saved(g).get('update'), '누르지 않고 놓기만 해도 아무 일이 없다')
        mouse(g, 0x201, y_of(ROWS)); mouse(g, 0x202, y_of(ROWS))
        check(told(g, 'update', 'check', 'off') and g.window(LANG_WINDOW), '업데이트 확인 줄을 누르고 놓으면 끔으로 적고 창은 열려 있다')
        mouse(g, 0x201, y_of(ROWS)); mouse(g, 0x202, y_of(ROWS))
        check(told(g, 'update', 'check', 'on') and g.window(LANG_WINDOW), '한 번 더 누르면 켬으로 적는다')

        g.press('ESC')
        check(g.wait(lambda: not g.window(LANG_WINDOW) and g.window(), 30, 0.02), 'Esc로 닫으면 게임이 켜진다')
        check(g.wait(lambda: saved(g).get('loader', {}).get('language') in ('ja', 'en', 'ko'), 5, 0.02) and 'language: ' in g.log(),
              f'고르지 않고 닫으면 Windows 언어로 정해 적는다 {saved(g)}')
        check(g.quit() == 0, '정상으로 끝난다')


def f9_opens_nothing():
    with Game(BUILD, 'window-f9') as g:
        g.start().wait_menu()
        languages = g.log().count('language: ')
        g.post_key(VK['F9']); time.sleep(0.8)
        g.post_key(VK['F9']); time.sleep(0.8)
        check(not g.window(LANG_WINDOW) and g.state() == MENU and g.log().count('language: ') == languages,
              '타이틀에서 F9를 창으로 넣어도 아무 창도 열리지 않고 언어도 그대로다')
        check(reached(g) and not g.window(LANG_WINDOW), '타이틀에서 F9는 게임이 키 상태로 읽는다')
        n = g.frames()
        check(g.wait(lambda: g.frames() > n + 5, 3, 0.02) and g.alive(), '타이틀에서 F9를 눌러도 게임은 계속 돈다')
        g.begin()
        n = g.frames(); g.post_key(VK['F9']); time.sleep(0.8)
        check(not g.window(LANG_WINDOW) and g.wait(lambda: g.frames() > n + 5, 3, 0.02), '던전에서 F9를 창으로 넣어도 아무 창도 열리지 않고 게임은 계속 돈다')
        check(reached(g) and not g.window(LANG_WINDOW), '던전에서 F9는 게임이 키 상태로 읽는다')
        check(g.alive() and g.quit() == 0, '정상으로 끝난다')


first_window()
f9_opens_nothing()
check.done()
