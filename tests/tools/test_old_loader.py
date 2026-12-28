"""이미 깐 사람은 옛 로더로 업데이트한다. 그 판들의 코드가 이번 묶음과 update.txt를 받아야 한다(tools/old_loader.py)"""
import contextlib
import io
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest import mock

import common  # 먼저여야 한다: tools를 찾는 길에 넣기 전에 build를 부르면 build 폴더가 잡힌다
import build
import old_loader
import package
import sign


class OldLoaders(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        absent = old_loader.missing()
        if absent:
            raise unittest.SkipTest(f'git 태그 {absent}가 없다(얕은 복제). 배포할 때는 package.py가 멈춘다')
        folder = tempfile.TemporaryDirectory(); cls.addClassCleanup(folder.cleanup); cls.folder = Path(folder.name)
        cls.zip = package.make(scan=False, folder=cls.folder)
        secret = sign.new()                                             # 시험에만 쓰고 버리는 열쇠
        cls.key = sign.public(secret)
        cls.update = cls.folder / 'update.txt'
        cls.update.write_bytes(package.said(cls.zip, secret))

    def test_every_release_since_the_updater_takes_it(self):
        found = old_loader.check(self.zip, self.update, self.key)
        self.assertEqual({tag: what for tag, what in found.items() if what}, {})
        self.assertGreaterEqual(set(found), set(old_loader.KNOWN))

    def refused(self, path):
        """이번 묶음에 빗금이 하나 더 있는 이름 하나를 더한 것. 옛 로더는 묶음을 통째로 거절한다"""
        with zipfile.ZipFile(self.zip) as old, zipfile.ZipFile(path, 'w') as new:
            files = {name: old.read(name) for name in old.namelist() if name != 'diavo_lang/version.txt'}
            files['diavo_lang/deeper/x.txt'] = b'x'
            for name, data in {**files, 'diavo_lang/version.txt': build.version_txt('2099.1.1', files)}.items():
                new.writestr(name, data)
        return path

    def test_notices_a_name_the_old_loaders_refuse(self):
        """이 시험이 그런 이름을 놓치지 않는지"""
        found = old_loader.check(self.refused(self.folder / 'bad.zip'))
        self.assertEqual([tag for tag, what in found.items() if 'BAD' not in what], [])

    def guarded(self, make, release, tags=True, update=False):
        """make(경로)로 만든 묶음을 guard에 넘긴다. (멈췄는가, 남은 파일, 알린 글). tags가 아니면 태그가 없는 곳에서 돌린다"""
        with tempfile.TemporaryDirectory() as tmp:
            path, said = Path(tmp) / self.zip.name, io.StringIO()
            make(path)
            if update:
                (path.parent / 'update.txt').write_bytes(self.update.read_bytes())     # 시험 열쇠로 서명해 옛 로더는 믿지 않는다
            with mock.patch.object(old_loader, 'ROOT', old_loader.ROOT if tags else Path(tmp)), contextlib.redirect_stdout(said):
                try:
                    old_loader.guard(path, release)
                    stopped = False
                except SystemExit:
                    stopped = True
            return stopped, sorted(p.name for p in path.parent.iterdir()), said.getvalue()

    def test_package_py_stops_and_leaves_nothing_behind(self):
        """package.py는 guard가 멈추면 끝이다. 만든 것이 남으면 그대로 올라갈 수 있다"""
        good = lambda path: path.write_bytes(self.zip.read_bytes())
        stopped, left, said = self.guarded(self.refused, release=False)                   # 열쇠가 없는 곳에서도 거절되는 묶음은 만들지 않는다
        self.assertEqual((stopped, left, 'BAD' in said), (True, [], True), said)
        stopped, left, said = self.guarded(good, release=True, update=True)              # 옛 로더가 안 믿는 update.txt
        self.assertEqual((stopped, left, 'update.txt' in said), (True, [], True), said)
        stopped, left, said = self.guarded(good, release=True, tags=False, update=True)  # 태그가 없으면 배포는 멈춘다
        self.assertEqual((stopped, left), (True, []), said)
        stopped, left, said = self.guarded(good, release=False, tags=False)              # 배포가 아니면(CI의 얕은 복제) 알리기만 한다
        self.assertEqual((stopped, left, '알림' in said), (False, [self.zip.name], True), said)

    def test_own_tag_is_not_an_old_loader(self):
        """배포해서 태그가 생긴 판을 다시 묶어도 멈추지 않는다"""
        with zipfile.ZipFile(self.zip) as z:
            this = z.read('diavo_lang/version.txt').decode().split('\n')[0].removeprefix('version: ')
        with mock.patch.object(old_loader, 'releases', lambda: ['2026.12.7', this, '2099.1.1']), \
             mock.patch.object(old_loader, 'upgrade', lambda *a: ''):
            self.assertEqual(list(old_loader.check(self.zip)), ['2026.12.7'])

    def test_a_check_that_breaks_leaves_nothing_behind(self):
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(old_loader, 'upgrade', side_effect=OSError('x')):
            path = Path(tmp) / self.zip.name; path.write_bytes(self.zip.read_bytes())
            (Path(tmp) / 'update.txt').write_bytes(b'x')
            self.assertRaises(OSError, old_loader.guard, path, True)
            self.assertEqual(list(Path(tmp).iterdir()), [])


if __name__ == '__main__':
    unittest.main()
