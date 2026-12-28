/* 스틸 볼 런 모듈을 올리고, 모듈이 빌려 쓰는 것을 건넨다. */
#include <windows.h>
#include <string.h>
#include <wchar.h>
#include "codes.h"
#include "folder.h"
#include "guard.h"
#include "hooks.h"
#include "lang.h"
#include "log.h"
#include "pictures.h"
#include "sbr_load.h"
#include "sbr_saves.h"
#include "strings.h"

static wchar_t state_file[MAX_PATH];

static void host_log(const char *line) { log_line("%s", line); }
/* 모듈은 일본어 0, 영어 1, 한국어 2로 고른다. 다른 언어는 영어를 본다 */
static int host_language(void) { int lang = lang_current(); return !lang ? 0 : !strcmp(lang_code(lang), "ko") ? 2 : 1; }
static const wchar_t *host_translate(const wchar_t *ja) {
    static wchar_t outs[4][256]; static int turn;
    wchar_t *out = outs[turn++ & 3];
    char bytes[256];
    int lang = lang_current(), key;
    if (!lang || codes_from_wide(ja, bytes, sizeof bytes) < 0 || (key = strings_find(bytes)) < 0) return NULL;
    const char *text = strings_text(lang, key);
    if (text == strings_text(0, key)) return NULL;
    codes_to_wide(text, -1, out, 256);
    return out;
}
static int host_same_text(const char *shown, const char *original) {
    int key = strings_key_of(original);
    return shown == original || (key >= 0 && strings_key_of(shown) == key);
}
static int host_draw_text(int x, int y, const wchar_t *text, unsigned color, int font, unsigned edge, int vertical) {
    char bytes[512];
    return codes_from_wide(text, bytes, sizeof bytes) < 0 ? -1 : guard_draw(x, y, bytes, color, font, edge, vertical);
}

static int host_encode(const wchar_t *text, char *out, int size) {
    char bytes[512];
    if (size < 1 || codes_from_wide(text, bytes, sizeof bytes) < 0) return 0;
    guard_copy(out, size, bytes);
    return (int)strlen(out);
}

static int host_decode(const char *text, wchar_t *out, int cap) { return codes_to_wide(text, -1, out, cap); }
static int host_read_picture(int (__cdecl *load)(const char *, int), const char *path, unsigned *xrgb, int cap, int *w, int *h) {
    return pictures_ready() && pictures_read(load, pictures_release, path, xrgb, cap, w, h);      /* 놓아줄 수 없으면 읽지도 않는다 */
}

const SbrHost *sbr_host(void) {
    static const SbrHost host = {SBR_API_VERSION, state_file, host_log, host_language, host_translate, host_same_text, host_draw_text, guard_text_font, host_encode, host_decode, host_read_picture, pictures_new};
    return &host;
}

/* 판마다 모듈 파일 이름: The Run은 sbr.dll, 0.16-10은 참고용 sbr-0.16-10.dll. 다른 판은 NULL. 모듈은 자기 게임 폴더에 있다 */
static const wchar_t *module_file(unsigned built) {
    if (built == SBR_RUN_BUILT) return L"sbr.dll";
    if (built == SBR_010_BUILT) return L"sbr-0.16-10.dll";
    return NULL;
}
/* 있는지만 묻는다. 게임 폴더가 길면 경로가 MAX_PATH를 넘으니 \\?\(네트워크 폴더는 \\?\UNC\)로 묻는다 */
static int file_exists_long(const wchar_t *full) {
    wchar_t path[1024];
    if (full[0] == L'\\' && full[1] == L'\\') swprintf(path, 1024, L"\\\\?\\UNC\\%ls", full + 2);
    else swprintf(path, 1024, L"\\\\?\\%ls", full);
    return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}
int sbr_wanted(unsigned built) {
    const wchar_t *file = module_file(built);
    wchar_t rel[64];
    if (!file) return 0;
    swprintf(rel, 64, L"diavo_lang\\sbr\\%ls", file);
    return file_exists_long(folder_here(rel));          /* 없으면 아무 말도 않는다. 있으면 올리고(또는 창으로 알린다) */
}
/* 세이브 임시 이름이 가장 긴 이름이다. 그 경로가 MAX_PATH에 들어가야 올리고 적는다 */
int sbr_folder_fits(const wchar_t *folder) { return wcslen(folder) + wcslen(L"diavo_lang\\sbr\\saves\\01n.dat.tmp") < MAX_PATH; }
int sbr_version_ok(int version) { return version >= SBR_API_MIN && version <= SBR_API_VERSION; }

SbrState sbr_load(unsigned built) {
    wchar_t path[MAX_PATH], rel[64];
    if (!sbr_wanted(built)) return SBR_NOT_WANTED;                  /* 다른 판이거나 모듈 파일이 없다: 아무 말도 하지 않는다 */
    /* 잘린 경로로는 올리지도 적지도 않는다. 모듈은 있으니 창으로 알린다 */
    if (!sbr_folder_fits(folder_here(L""))) { log_line("sbr: the folder path is too long, module not loaded"); return SBR_NOT_INSTALLED; }
    swprintf(rel, 64, L"diavo_lang\\sbr\\%ls", module_file(built));
    lstrcpynW(path, folder_here(rel), MAX_PATH);
    lstrcpynW(state_file, folder_here(L"diavo_lang\\sbr\\state.ini"), MAX_PATH);
    HMODULE dll = LoadLibraryW(path);
    DWORD error = dll ? 0 : GetLastError();           /* 기록을 쓰면 지워지므로 곧바로 받아 둔다 */
    SbrStart start = dll ? (SbrStart)(void *)GetProcAddress(dll, SBR_START) : NULL;
    if (dll && !start) error = GetLastError();
    const SbrModule *module = start ? start(sbr_host()) : NULL;
    if (!module) { log_line("sbr: module not installed (%lu)", error); if (dll) FreeLibrary(dll); return SBR_NOT_INSTALLED; }
    /* 게임에 이미 손댔을 수 있어 내리지는 않는다. 모양을 모르는 것은 부르지 않는다 */
    if (!sbr_version_ok(module->version)) { log_line("sbr: module version %d, expected %d to %d", module->version, SBR_API_MIN, SBR_API_VERSION); return SBR_UNKNOWN_SHAPE; }
    lang_extend(folder_lang(L"sbr-"));                    /* 모듈의 번역 문장은 번역 폴더의 sbr-<코드>.txt. 없으면(일본어만) 아무것도 더하지 않는다 */
    /* folder_here는 같은 자리를 다시 쓰므로 두 폴더를 따로 옮겨 둔다. 올라왔으니 세이브는 모듈 폴더로 간다 */
    wchar_t saves_folder[MAX_PATH], game_folder[MAX_PATH];
    lstrcpynW(saves_folder, folder_here(L"diavo_lang\\sbr\\saves\\"), MAX_PATH);
    lstrcpynW(game_folder, folder_here(L""), MAX_PATH);
    sbr_saves_arm(saves_folder, game_folder);
    return SBR_INSTALLED;
}
