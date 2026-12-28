/* 모듈(The Run의 diavo_lang\sbr\sbr.dll, 0.16-10의 sbr-0.16-10.dll)은 게임 자기 폴더에 있다. 0.17은 The Run에 이 모듈을 더한 게임 폴더다.
   우리 손질을 모두 끝낸 뒤에 sbr_load를 부른다. 모듈의 번역 문장(ko, en)만 번역 폴더(home)에서 온다.
   NOT_WANTED: 원하지 않는다(다른 판, 모듈 파일 없음). INSTALLED: 올라왔다(세이브는 같은 폴더의 diavo_lang\sbr\saves로 간다).
   NOT_INSTALLED: 있지만 올리지 못했다(원래 세이브로 돈다). UNKNOWN_SHAPE: 올라왔는데 모양이 다르다. 게임이 이미 손댔을 수 있으므로 호출한 쪽이 게임을 끝낸다 */
#ifndef SBR_LOAD_H
#define SBR_LOAD_H
#include "sbr_api.h"
typedef enum { SBR_NOT_WANTED, SBR_INSTALLED, SBR_NOT_INSTALLED, SBR_UNKNOWN_SHAPE } SbrState;
#define SBR_RUN_BUILT 0x61c94b52u                /* The Run(0.16-12)의 실행 파일 시각 */
#define SBR_010_BUILT 0x6162537bu                /* 0.16-10. 모듈은 참고용 sbr-0.16-10.dll뿐이다(배포하지 않는다) */
int sbr_wanted(unsigned built);                  /* 이 판의 모듈 파일이 게임 자기 폴더에 있으면 1. 다른 판은 0 */
int sbr_folder_fits(const wchar_t *folder);      /* 게임 폴더 아래의 가장 긴 세이브 임시 이름까지 MAX_PATH 안이면 1 */
int sbr_version_ok(int version);                 /* 모듈이 말한 API 번호가 SBR_API_MIN부터 SBR_API_VERSION까지면 1 */
SbrState sbr_load(unsigned built);               /* built는 게임 실행 파일을 만든 시각 */
const SbrHost *sbr_host(void);                   /* 모듈에 건네는 접점 */
#endif
