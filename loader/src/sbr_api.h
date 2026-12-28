/* winmm.dll과 diavo_lang\sbr\sbr.dll(스틸 볼 런 모듈)이 함께 보는 것은 이 파일뿐이다. */
#ifndef SBR_API_H
#define SBR_API_H
/* 로더와 모듈은 따로 고쳐진다. 필드는 끝에만 더하고, 로더는 SBR_API_MIN부터 SBR_API_VERSION까지의 모듈을 받는다.
   모듈은 자기가 아는 필드까지만 읽으므로 옛 모듈은 새 로더에서 돈다. 로더는 이 번호보다 새 모듈을 받지 않는다 */
/* 4 이하의 모듈은 세상에 나온 적이 없다. 그래서 로더는 5만 받는다. 나중에 6이 나오면 MIN을 올리지 않고 VERSION만 올린다 */
#define SBR_API_VERSION 5
#define SBR_API_MIN 5

typedef struct {
    int version;
    const wchar_t *state_file;                                  /* 모듈이 일기마다의 상태를 적는 ini */
    void (*log)(const char *line);
    int (*language)(void);                                      /* 모듈의 순서: 0 일본어, 1 영어, 2 한국어 */
    const wchar_t *(*translate)(const wchar_t *ja);             /* 지금 언어의 글. 번역이 없으면 NULL. 그 뒤 세 번 부를 때까지 유효하다 */
    int (*same_text)(const char *shown, const char *original);  /* 번역문으로 옮겨진 포인터까지, 같은 원문이면 1 */
    int (*draw_text)(int x, int y, const wchar_t *text, unsigned color, int font, unsigned edge, int vertical);
    int (*font)(void);                                          /* 게임의 14 크기 가변폭 글꼴. 모르면 -1 */
    int (*encode)(const wchar_t *text, char *out, int size);    /* 게임 글자로 적는다(한글은 2바이트). 칸에 맞게 자르고 바이트 수, 못 적으면 0 */
    int (*decode)(const char *text, wchar_t *out, int cap);     /* 게임의 글자를 읽는다. 로더가 옮긴 한글까지. 글자 수 */
    /* 그림의 점(0x00RRGGBB)을 게임의 load(원작 LoadGraph)로 읽고, 점으로 새 그림을 만든다. 그림 번역이 걸리지 않은 판에서는 실패한다 */
    int (*read_picture)(int (__cdecl *load)(const char *, int), const char *path, unsigned *xrgb, int cap, int *w, int *h);
    int (*new_picture)(const unsigned *xrgb, int w, int h);    /* 게임의 그림 번호, 실패 -1 */
} SbrHost;

typedef struct {
    int version;
} SbrModule;

/* sbr.dll이 내보내는 sbr_start. NULL이면 게임에 아무것도 쓰지 않았다 */
typedef const SbrModule *(__cdecl *SbrStart)(const SbrHost *host);
#define SBR_START "sbr_start"
#endif
