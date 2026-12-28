/* 우리 파일의 자리. versions\<이름>\에 넣은 게임은 두 단계 위의 diavo_lang을 쓴다 */
#include "test.h"
#include "folder.h"

static wchar_t base[MAX_PATH];

static const wchar_t *under(const wchar_t *rest) {
    static wchar_t paths[8][MAX_PATH]; static int next; wchar_t *p = paths[next++ % 8];
    swprintf(p, MAX_PATH, L"%ls%ls", base, rest); return p;
}
static void make(const wchar_t *rest) { CreateDirectoryW(under(rest), NULL); }

static void finds_everything_next_to_the_dll(void) {
    folder_at(under(L"game\\winmm.dll"));
    CHECK(!wcscmp(folder_here(L"a.txt"), under(L"game\\a.txt"))); CHECK(!wcscmp(folder_home(L"a.txt"), under(L"game\\a.txt")));
    CHECK(!wcscmp(folder_lang(L"log.txt"), under(L"game\\diavo_lang\\log.txt"))); CHECK(!wcscmp(folder_lang(L""), under(L"game\\diavo_lang\\")));
    CHECK(!folder_shelved());
}
static void uses_the_translations_two_levels_up_from_a_version(void) {
    folder_at(under(L"game\\versions\\0.15\\winmm.dll"));
    CHECK(folder_shelved());
    CHECK(!wcscmp(folder_here(L"a"), under(L"game\\versions\\0.15\\a"))); CHECK(!wcscmp(folder_home(L"a"), under(L"game\\a")));
    CHECK(!wcscmp(folder_lang(L"a"), under(L"game\\diavo_lang\\a")));
    folder_at(under(L"game\\Versions\\0.15\\winmm.dll")); CHECK(folder_shelved());
}
/* 번역이 있는 집 밑에서는 versions\own\diavo_lang이 있어도 자기 집이 되지 않는다. 집에 속한 버전이다 */
static void a_diavo_lang_in_a_version_is_no_home_under_a_translation(void) {
    folder_at(under(L"game\\versions\\own\\winmm.dll"));
    CHECK(folder_shelved()); CHECK(!wcscmp(folder_home(L"a"), under(L"game\\a")));
    CHECK(!wcscmp(folder_lang(L"a"), under(L"game\\diavo_lang\\a")));
}
/* 혼자 있는 일본어 0.17은 자기 diavo_lang을 쓰는 자기 집이다 */
static void alone_a_version_with_its_own_translations_is_its_own_home(void) {
    folder_at(under(L"bare\\versions\\own\\winmm.dll"));
    CHECK(!folder_shelved()); CHECK(!wcscmp(folder_lang(L"a"), under(L"bare\\versions\\own\\diavo_lang\\a")));
}
static void stays_put_anywhere_else(void) {
    static const wchar_t *const HERE[] = {L"game\\others\\y\\", L"bare\\versions\\x\\", L"game\\versions\\", L"game\\oldversions\\x\\"};
    for (int i = 0; i < 4; i++) {
        wchar_t dll[MAX_PATH]; swprintf(dll, MAX_PATH, L"%lswinmm.dll", under(HERE[i]));
        folder_at(dll);
        CHECK(!folder_shelved()); CHECK(!wcscmp(folder_home(L""), under(HERE[i])));
    }
}
static void gives_two_paths_at_once(void) {
    folder_at(under(L"game\\versions\\0.15\\winmm.dll"));
    CHECK(wcscmp(folder_here(L"f"), folder_home(L"f")));
    const wchar_t *one = folder_lang(L"1"), *two = folder_lang(L"2"); CHECK(wcscmp(one, two));
}
static void reads_its_own_place(void) {
    folder_find(NULL);                                    /* NULL은 이 시험 실행 파일이다 */
    CHECK(GetFileAttributesW(folder_here(L"test_folder.exe")) != INVALID_FILE_ATTRIBUTES);
}
/* 일본어 0.17은 모듈(sbr)만 있는 diavo_lang을 가질 수 있다. 번역 집이 되려면 번역 파일(.txt)이 있어야 하고, 모듈 문장(sbr-ko.txt)은 번역 파일이 아니다 */
static void a_folder_with_only_a_module_is_no_home(void) {
    folder_at(under(L"jp\\versions\\kr\\winmm.dll"));                                           /* 위의 jp에는 번역 파일이 없다 */
    CHECK(!folder_shelved()); CHECK(!wcscmp(folder_home(L""), under(L"jp\\versions\\kr\\")));
    CHECK(!wcscmp(folder_lang(L"ko.txt"), under(L"jp\\versions\\kr\\diavo_lang\\ko.txt")));
}
/* 빈 diavo_lang 아래의 versions\0.17은 혼자 선 일본어 0.17이고 자기 폴더가 집이다 */
static void an_empty_diavo_lang_above_is_no_home(void) {
    folder_at(under(L"emp\\versions\\0.17\\winmm.dll"));
    CHECK(!folder_shelved()); CHECK(!wcscmp(folder_home(L""), under(L"emp\\versions\\0.17\\")));
}
static void put_translation(const wchar_t *rel) {                                                    /* 번역 파일 한 줄짜리 */
    FILE *f = _wfopen(under(rel), L"wb"); CHECK(f != NULL);
    if (f) { fputs("# language: ko\n# name: 한국어\n# version: 2026.12.3\nあ\t나\n", f); fclose(f); }
}
static void put_module_text(const wchar_t *rel) {                                                    /* 모듈 문장 한 줄짜리 */
    FILE *f = _wfopen(under(rel), L"wb"); CHECK(f != NULL);
    if (f) { fputs("# module: ko\nあ\t나\n", f); fclose(f); }
}
static void prepare(void) {
    GetTempPathW(MAX_PATH, base); wcscat(base, L"diavo folder's 시험\\"); CreateDirectoryW(base, NULL);
    static const wchar_t *const ALL[] = {L"game", L"game\\diavo_lang", L"game\\versions", L"game\\versions\\0.15", L"game\\versions\\own", L"game\\versions\\own\\diavo_lang",
                                         L"game\\others", L"game\\others\\y", L"bare", L"bare\\versions", L"bare\\versions\\x", L"game\\oldversions", L"game\\oldversions\\x",
                                         L"bare\\versions\\own", L"bare\\versions\\own\\diavo_lang",
                                         L"jp", L"jp\\diavo_lang", L"jp\\diavo_lang\\sbr", L"jp\\versions", L"jp\\versions\\kr", L"jp\\versions\\kr\\diavo_lang",
                                         L"emp", L"emp\\diavo_lang", L"emp\\versions", L"emp\\versions\\0.17"};
    for (size_t i = 0; i < sizeof ALL / sizeof *ALL; i++) make(ALL[i]);
    put_translation(L"game\\diavo_lang\\ko.txt");                                                  /* 번역이 있는 집 */
    put_translation(L"bare\\versions\\own\\diavo_lang\\ko.txt");                                   /* 혼자 선 번역 있는 0.17 */
    put_translation(L"jp\\versions\\kr\\diavo_lang\\ko.txt");                                      /* jp 집 밑의 번역 버전 */
    put_module_text(L"jp\\diavo_lang\\sbr-ko.txt");                                                  /* jp에는 모듈 문장만 있다 */
}
TEST_MAIN(prepare(); RUN(finds_everything_next_to_the_dll) RUN(uses_the_translations_two_levels_up_from_a_version) RUN(a_diavo_lang_in_a_version_is_no_home_under_a_translation)
          RUN(alone_a_version_with_its_own_translations_is_its_own_home) RUN(a_folder_with_only_a_module_is_no_home) RUN(an_empty_diavo_lang_above_is_no_home)
          RUN(stays_put_anywhere_else) RUN(gives_two_paths_at_once) RUN(reads_its_own_place))
