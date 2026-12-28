/* 알려진 버전 표(빌드 때 docs/versions.tsv에서 만든 builds.inc), versions 폴더 목록, 버전 고르기 창 */
#ifndef SHELF_H
#define SHELF_H
#include <windows.h>

typedef struct { unsigned char md5[16]; const char *version, *date; int translated; } Build;   /* date는 모르면 "" */
const Build *build_known(const unsigned char md5[16]);                                          /* 표에 없으면 NULL */
typedef struct { wchar_t path[MAX_PATH], name[64]; const Build *build; unsigned built; } ShelfEntry;   /* path: exe의 전체 경로. name: 창에 보이는 이름. build: 모르면 NULL. built: PE 빌드 시각 */
int shelf_list(const wchar_t *home, ShelfEntry *out, int cap);                                   /* home은 \로 끝난다. 찾은 수. cap을 넘지 않는다 */
int shelf_run(void);                                                                             /* 다른 버전을 켰거나 창을 닫았으면 1(끝낸다). 지금 게임을 켜면 0 */
/* 0.17인가: The Run의 실행 파일이고 자기 폴더에 diavo_lang\sbr\sbr.dll이 있는 것(own_module 1). The Run은 MD5가 표에 있는 것으로만 알아본다(built는 쓰지 않는다) */
int shelf_is_0_17(const Build *b, unsigned built, int own_module);
const Build *shelf_recognise(const wchar_t *exe);                                               /* 실행 파일의 MD5가 표에 있으면 그 항목, 아니면 NULL */
/* 0.17 줄의 판: dir의 앞 n글자 폴더 안 diavo_lang\sbr\version.txt의 "version: X"에서 X(숫자와 점). 없거나 이상하면 0이고 out은 빈 글자 */
int shelf_module_version(const wchar_t *dir, size_t n, wchar_t out[24]);
/* 줄 이름. 모든 줄 이름은 이 함수가 만든다. 0.17 줄은 판 + " " + 제목이고(판이 비었으면 0.17), folder가 NULL이 아니면 " (folder)"를 붙인다(같은 0.17이 여럿일 때).
   일반 줄은 base 그대로. 64칸에 들도록 폴더 이름을 줄인다 */
void shelf_row_name(wchar_t out[64], const wchar_t *base, int is_0_17, const wchar_t *version, const wchar_t *title, const wchar_t *folder);
/* 줄마다 괄호 이름(tags)을 정한다. 같은 폴더 이름의 0.17 줄이 둘 이상이면 실행 파일 이름(exes, .exe 없이)을 덧붙인다. 0.17이 아니거나 exes가 비었으면 폴더 이름 그대로 */
void shelf_0_17_tags(int n, const int *is17, wchar_t (*folders)[64], wchar_t (*exes)[64], wchar_t (*tags)[64]);
#endif
