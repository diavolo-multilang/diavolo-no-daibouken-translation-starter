/* 받은 압축 파일로 winmm.dll과 diavo_lang을 바꾼다. 게임이 켜진 채로 해도 되고, 실패하면 전부 되돌린다 */
#ifndef INSTALL_H
#define INSTALL_H
#include <stddef.h>
#include <wchar.h>

typedef enum { INSTALL_OK, INSTALL_BAD, INSTALL_CANNOT_WRITE } InstallStatus;
int install_name_ok(const char *name);                  /* 압축 파일 안의 이름으로 받아들이면 1 (번역 묶음: 게임 쪽 이름과 번역 문장) */
int install_module_name_ok(const char *name);           /* 스틸 볼 런 모듈 이름(diavo_lang/sbr/ 밑 파일 하나, 또는 폴더 하나 밑의 파일)이면 1 */
/* home은 '\'로 끝난다. INSTALL_OK가 아니면 있던 파일은 모두 그대로다(누가 잡고 있어 다 되돌리지 못하면 install_clean이 마저 한다).
   mine: diavo_lang\mine에 남긴, 플레이어가 고친 파일의 수 */
InstallStatus install_zip(const wchar_t *home, const unsigned char *zip, size_t size, int *mine);
int install_clean(const wchar_t *home);                 /* 켤 때마다. 바꾸고 남은 것을 지우고, 끝내지 못한 것은 옛 것으로 되돌린다. 성하면 1, 아직 못 되돌린 것이 있으면 0 */
/* 모듈 바꾸기: 같은 방식이지만 목록은 diavo_lang\sbr\version.txt이고 되돌리기 자리는 diavo_lang\update-sbr\ 이다. 번역 묶음과 따로 되돌린다 */
typedef struct { const char *name; const unsigned char *data; size_t size; } InstallFile;
InstallStatus install_module(const wchar_t *home, const InstallFile *files, int n, int *mine);  /* files에는 목록(diavo_lang/sbr/version.txt)이 있어야 한다. MODULE_FILES개를 넘으면 INSTALL_BAD */
int install_clean_module(const wchar_t *home);          /* 켤 때마다. 모듈 바꾸기가 끊겼으면 옛 것으로 되돌린다 */
/* <folder>winmm.dll을 from과 같게 한다. folder는 '\'로 끝난다. 같아졌으면 1, 하지 못했거나 우리 것이 아닌 winmm.dll이 있으면 0 */
int install_dll(const wchar_t *from, const wchar_t *folder);
void install_forget_old(const wchar_t *folder);        /* folder에 남은 winmm.old가 우리 로더이면 지운다. 쓰는 중이면 다음에 */
#endif
