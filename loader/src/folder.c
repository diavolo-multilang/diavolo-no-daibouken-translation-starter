#include "folder.h"
#include "file.h"
#include "textfile.h"
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

static wchar_t here[1024], home[1024];          /* 끝에 \ */
static int shelved;

static const wchar_t *join(const wchar_t *folder, const wchar_t *middle, const wchar_t *name) {
    static wchar_t paths[8][1024]; static int next;
    wchar_t *p = paths[next++ % 8];
    _snwprintf(p, 1023, L"%ls%ls%ls", folder, middle, name); p[1023] = 0;
    return p;
}
/* folder(끝에 \)의 diavo_lang\ 안에 번역 파일이 있으면 1. lang_load_all과 같은 기준: .txt 가운데 log.txt가 아니고,
   머리말을 읽고 줄이 하나라도 있는 것(모듈 문장은 아니다). 모듈(sbr)만 있는 diavo_lang은 번역 집이 아니다. 한 번만 부르므로 읽은 결과는 그대로 둔다 */
static int has_translations(const wchar_t *folder) {
    wchar_t dir[1024], pattern[1024];
    swprintf(dir, 1024, L"%lsdiavo_lang\\", folder);
    swprintf(pattern, 1024, L"%ls*.txt", dir);
    WIN32_FIND_DATAW found;
    HANDLE h = FindFirstFileW(pattern, &found);
    if (h == INVALID_HANDLE_VALUE) return 0;
    int any = 0;
    do {
        if (wcslen(found.cFileName) >= 64 || !_wcsicmp(found.cFileName, L"log.txt")) continue;
        wchar_t path[1100]; swprintf(path, 1100, L"%ls%ls", dir, found.cFileName);
        size_t size = 0; void *bytes = file_read(path, &size);
        TextFile *f = bytes ? textfile_parse(bytes, size) : NULL;
        any = f && f->count > 0 && !f->module;
        free(bytes);
    } while (!any && FindNextFileW(h, &found));
    FindClose(h);
    return any;
}
/* a\b\c\ → a\b\. 더 올라갈 곳이 없으면 0 */
static int up(wchar_t *path) {
    size_t n = wcslen(path);
    if (n < 2) return 0;
    for (n--; n && path[n - 1] != L'\\'; n--) {}
    path[n] = 0;
    return n > 0;
}

void folder_at(const wchar_t *module) {
    wcsncpy(here, module, 1023); here[1023] = 0;
    wchar_t *slash = wcsrchr(here, L'\\');
    if (slash) slash[1] = 0; else here[0] = 0;
    wcscpy(home, here); shelved = 0;
    /* versions\X\ 아래에 번역(diavo_lang)이 있으면 X는 그 번역을 쓰는 버전이다. X에 diavo_lang(모듈 폴더)이 있어도 X가 home이 되지 않는다 */
    wchar_t above[1024]; wcscpy(above, here);
    if (up(above) && wcslen(above) >= 10 && !_wcsicmp(above + wcslen(above) - 10, L"\\versions\\") && up(above) && has_translations(above)) {
        wcscpy(home, above); shelved = 1; return;
    }
    /* 그 밖의 폴더(혼자 선 0.17 일본어만 포함)는 자기가 home이다 */
}
void folder_find(HINSTANCE self) {
    wchar_t module[1024]; module[GetModuleFileNameW(self, module, 1023)] = 0;
    folder_at(module);
}
const wchar_t *folder_here(const wchar_t *name) { return join(here, L"", name); }
const wchar_t *folder_home(const wchar_t *name) { return join(home, L"", name); }
const wchar_t *folder_lang(const wchar_t *name) { return join(home, L"diavo_lang\\", name); }
int folder_shelved(void) { return shelved; }
