/* 언어를 바꿀 수 없을 때 켜면서 한 번 보여 주는 안내. 한국어, 일본어, 영어 중 Windows 언어로 나온다 */
#ifndef NOTICE_H
#define NOTICE_H
#include <wchar.h>
/* LOADER_JAPANESE_ONLY는 번역 없이 일본어로 올라가는 0.17이다. 안내창이 없다 */
typedef enum { LOADER_OK, LOADER_OLD_KOREAN_PATCH, LOADER_UNKNOWN_EXE, LOADER_NO_TRANSLATION, LOADER_JAPANESE_ONLY } LoaderStatus;
const wchar_t *notice_text(LoaderStatus status, unsigned short windows_language);      /* LOADER_OK와 LOADER_JAPANESE_ONLY면 NULL */
const wchar_t *notice_title(unsigned short windows_language);
#endif
