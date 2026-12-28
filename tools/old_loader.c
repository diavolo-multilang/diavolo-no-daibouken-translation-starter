/* 옛 로더의 게임 안 업데이트 길을 그대로 밟는다. tools/old_loader.py가 그 판(태그)의 설치·소식 코드와 함께 빌드한다.
   old_loader <게임 폴더\> <묶음.zip> <update.txt 또는 -> <깔린 판> [공개 열쇠 16진수]
   update.txt가 있으면 옛 로더처럼 읽고(열쇠를 주지 않으면 그 판의 열쇠) 크기와 해시가 맞는 묶음만 깐다. 끝까지 깔면 0 */
#include "crypt.h"
#include "file.h"
#include "install.h"
#include "net.h"
#include "news.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int stop(const char *why) { printf("%s\n", why); return 1; }

/* 업데이트 창이 뜨고 받은 것을 설치하기까지 옛 로더가 보는 것. 어긋나면 1 */
static int announced(const wchar_t *path, const unsigned char key[64], const wchar_t *installed, const unsigned char *zip, size_t zip_size) {
    static const char *const say[] = {"ko", "en", "ja"};
    News news; unsigned char sum[32]; size_t size; char *text = file_read(path, &size);
    if (!text || size > 64 << 10) return stop("update.txt가 없거나 옛 로더가 받는 64KB를 넘는다");
    for (int i = 0; i < 3; i++) {
        if (news_parse(text, size, key, say[i], &news) != NEWS_OK) return stop("옛 로더가 update.txt를 받아들이지 않는다(서명, 버전, 이름, 크기)");
        if (!news.note_count) return stop("옛 로더의 업데이트 창에 소식이 없다");
        printf("update %ls %s: %d notes\n", news.version, say[i], news.note_count);
    }
    if (version_compare(news.version, installed) <= 0) return stop("옛 로더가 새 판으로 보지 않는다");
    if (zip_size != news.size || !crypt_sha256(zip, zip_size, sum) || memcmp(sum, news.sha256, 32)) return stop("묶음이 update.txt에 적힌 것과 다르다");
    return 0;
}

int wmain(int argc, wchar_t **argv) {
    if (argc < 5) return stop("인자가 모자란다");
    size_t size; unsigned char *zip = file_read(argv[2], &size);
    if (!zip) return stop("묶음을 읽지 못한다(64MB를 넘는다)");
    unsigned char key[64]; memcpy(key, update_source.key, 64);
    if (argc > 5) {
        char hex[129] = {0};
        for (int i = 0; i < 128 && argv[5][i]; i++) hex[i] = (char)argv[5][i];
        if (!hex_read(hex, key, 64)) return stop("열쇠가 이상하다");
    }
    if (wcscmp(argv[3], L"-") && announced(argv[3], key, argv[4], zip, size)) return 1;
    int mine = -1; InstallStatus status = install_zip(argv[1], zip, size, &mine);
    printf("install_zip %s, mine %d\n", status == INSTALL_OK ? "OK" : status == INSTALL_BAD ? "BAD" : "CANNOT_WRITE", mine);
    return status != INSTALL_OK || mine;
}
