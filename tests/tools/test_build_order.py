import common  # 먼저여야 한다: tools를 찾는 길에 넣기 전에 build를 부르면 build 폴더가 잡힌다
import unittest
from unittest import mock

import build


class BuildOrder(unittest.TestCase):
    """묶음의 version.txt는 0.17 문장 파일의 해시도 싣는다. 그러니 그 파일을 먼저 만들어야 한다.
    컴파일은 하지 않고, 부르는 순서만 본다."""

    def test_texts_are_made_before_the_package_lists_them(self):
        calls = []
        with mock.patch.object(build, 'run', lambda *a, **k: calls.append('windres')), \
             mock.patch.object(build, 'cc', lambda *a, **k: calls.append('link')), \
             mock.patch.object(build, 'objects', lambda *a, **k: []), \
             mock.patch.object(build, 'core_sources', lambda: []), \
             mock.patch.object(build, 'build_sbr', lambda: calls.append('sbr')), \
             mock.patch.object(build, 'build_files', lambda: calls.append('files')):
            build.build_dll()
        self.assertEqual(calls, ['windres', 'link', 'sbr', 'files'])


if __name__ == '__main__':
    unittest.main()
