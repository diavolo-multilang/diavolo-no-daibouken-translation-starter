/* 스틸 볼 런 모듈의 세이브. 모듈이 올라오면 게임의 세이브 이름(00.dat, 0N.dat, 0Nn.dat, 0Ne.dat)을 diavo_lang\sbr\saves\ 로 돌린다.
   처음 한 번은 루트의 세이브를 그 폴더로 복사한다. 루트 파일은 읽기만 한다. */
#ifndef SBR_SAVES_H
#define SBR_SAVES_H
#include <stddef.h>
#include <wchar.h>

/* 복사에 쓰는 파일 동작. 시험은 이 자리마다 실패하거나 끊기게 바꿔 끼운다 */
typedef struct SbrCopyIo {
    int (*state)(const wchar_t *path);                                         /* 1 있음, 0 없음, -1 알 수 없음 */
    int (*read)(const wchar_t *path, unsigned char **data, size_t *size);      /* 1 읽음, 0 없음, -1 못 읽음. 읽은 것은 free로 푼다 */
    int (*write)(const wchar_t *path, const unsigned char *data, size_t size); /* 임시 이름에만 쓴다. 남아 있던 것은 지우고 새로 써서 디스크에 내린다 */
    int (*move)(const wchar_t *from, const wchar_t *to);                      /* to를 덮어 옮긴다 */
    int (*remove)(const wchar_t *path);                                        /* 임시 파일을 지운다. 없어도 1 */
    int (*make)(const wchar_t *dir);                                           /* 폴더를 만든다. 있어도 1 */
    unsigned wait_ms;                                                          /* 세이브 뮤텍스를 기다리는 밀리초. 실제 게임은 10000 */
} SbrCopyIo;
extern const SbrCopyIo sbr_real_copy_io;

/* 게임의 세이브 이름인가. path는 CreateFileW에 넘어온 것, game은 게임 폴더(\로 끝남). 맞으면 소문자 이름을 leaf에 적고 1.
   bare 이름, .\ 이름, 게임 폴더 아래의 절대 이름만 본다. 00.dat, 0N.dat, 0Nn.dat, 0Ne.dat(N=1..3)만 맞다 */
int sbr_save_name(const wchar_t *path, const wchar_t *game, wchar_t leaf[16]);
/* 모듈이 올라왔을 때 세이브 폴더(saves)와 게임 폴더(game)를 정한다(둘 다 \로 끝남). 둘 다 있어야 돌린다. NULL이면 끈다.
   게임 폴더는 여기서 한 번만 받는다. 게임의 열기 호출마다 폴더를 새로 구하지 않는다(그 폴더는 여러 스레드가 함께 쓴다) */
void sbr_saves_arm(const wchar_t *saves, const wchar_t *game);
/* 돌리는 중이고 세이브 이름이면 out에 모듈 폴더의 경로를 적고 1. 적을 수 없으면 out은 빈 글이다. 그때도 루트로 돌아가지 않는다 */
int sbr_saves_redirect(const wchar_t *path, wchar_t *out);
/* 루트(game 폴더)의 세이브를 dir로 처음 한 번 복사한다. 끝나면 copied 표를 남긴다. 표가 있으면 아무것도 하지 않는다.
   1이면 끝났다(표가 있었거나 방금 만듦). 0이면 오류다: 표를 남기지 않고, 그 뒤 다시 시도한다 */
int sbr_saves_copy(const wchar_t *root, const wchar_t *dir, unsigned built, const SbrCopyIo *io);
#endif
