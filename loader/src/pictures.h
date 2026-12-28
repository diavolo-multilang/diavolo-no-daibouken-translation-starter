/* 그림 속의 글자(이름, 대사, 효과음)를 지금 언어의 것으로 바꿔 그린다. 게임이 그림을 만들 때 아는 네모마다 우리 글자를 얹은 작은 그림을 만들어 두고,
   그 네모를 그릴 때 작은 그림을 대신 준다. */
#ifndef PICTURES_H
#define PICTURES_H
#include <wchar.h>
#include "image.h"

typedef struct {                                             /* DxLib의 BASEIMAGE */
    unsigned char kind[40];                                  /* [4] 한 점의 바이트 수, [5] 비트 수 */
    unsigned char palette[1024];                             /* 파랑, 초록, 빨강, 0 */
    int w, h, pitch; unsigned char *pixels; int mipmaps, count;
} BaseImage;

int  pictures_load(int lang, const wchar_t *path);           /* 그 언어의 .pic. 없거나 깨졌으면 0이고, 그 언어에서는 원래 그림이 나온다 */
int  pictures_install(const Image *im);                      /* 게임의 함수를 찾지 못하면 0 */
int  pictures_effects(int lang);                             /* 그 언어의 .pic에 있는 효과음의 수 */
void pictures_use(int lang, int effects);                    /* effects가 0이면 효과음은 원래 그림으로 그린다 */

/* 게임의 함수를 가로챈 곳에서 부른다 */
void pictures_made(int graph, const BaseImage *im, int (*make)(const BaseImage *), int (*release)(int));      /* 그림 graph가 만들어졌다. make와 release는 그림을 만들고 없애는 함수 */
void pictures_freed(int graph, int (*release)(int));                                     /* 그림 graph가 없어진다. 그 그림에 쓰던 우리 그림도 없앤다 */
void pictures_redirect(int *graph, int *sx, int *sy, int w, int h);                      /* 그릴 그림과 네모를 우리 것으로 */

/* 모듈(sbr.dll)에 빌려주는 것. 점은 모두 0x00RRGGBB다 */
int  pictures_xrgb(const BaseImage *im, unsigned *out, int cap);                        /* 8비트 색표, 24비트, 32비트를 읽는다. 못 읽거나 cap이 모자라면 0 */
void pictures_argb_image(BaseImage *im, unsigned *dots, int w, int h);                    /* 점에 알파를 넣고(검정은 투명) 게임이 그림으로 만들 수 있게 한다 */
void pictures_capture(const BaseImage *colours);                                        /* 게임이 그림을 만들 때 부른다. 기다리는 읽기가 있으면 점을 받는다 */
int  pictures_read(int (__cdecl *load)(const char *, int), int (*release)(int), const char *path, unsigned *xrgb, int cap, int *w, int *h);  /* load로 읽혀 점을 받고 그 그림은 없앤다 */
int  pictures_release(int graph);                                                          /* 게임의 지우기. 가로채기를 못 했으면 아무것도 하지 않는다 */
int  pictures_ready(void);                                                                 /* 가로채기가 걸려 있는가 */
int  pictures_dots_ok(const unsigned *xrgb, int w, int h);                              /* 점의 자리가 있고, 너비·높이가 1 이상이며, 점이 너무 많지 않으면 1 */
int  pictures_new(const unsigned *xrgb, int w, int h);                                  /* 점으로 새 그림. 못 만들면 -1 */
#endif
