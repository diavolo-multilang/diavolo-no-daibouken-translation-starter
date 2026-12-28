#include "game_exe.h"
#include "log.h"
#include "patterns.h"
#include "pic_bytes.h"
#include "picfile.h"
#include "pictures.h"

/* 가로 8, 세로 4인 큰 그림에서 (2, 1)과 (5, 2)의 2x1 네모가 글자다 */
static unsigned char pixels[8 * 4], drawn[64]; static int made, made_w, made_h, answer;
static BaseImage sheet = {.kind = {[4] = 1, [5] = 8}, .palette = {0, 0, 0, 0, 10, 20, 30, 0, 40, 50, 60, 0}, .w = 8, .h = 4, .pitch = 8, .pixels = pixels, .count = 7};
static int make(const BaseImage *im) {
    made++; made_w = im->w; made_h = im->h; CHECK_INT(im->kind[4], 1); CHECK_INT(im->count, 7); CHECK(!memcmp(im->palette, sheet.palette, 1024));
    for (int y = 0; y < im->h; y++) memcpy(drawn + y * im->w, im->pixels + y * im->pitch, im->w);
    return answer < 0 ? answer : answer + made - 1;
}
static int released[8], releases;
static int release(int graph) { released[releases++ & 7] = graph; return 0; }
static const wchar_t *path(const wchar_t *name) { static wchar_t p[MAX_PATH]; GetTempPathW(MAX_PATH, p); wcscat(p, name); return p; }
static void save(void) { FILE *f = _wfopen(path(L"diavo-test.pic"), L"wb"); fwrite(file, 1, size, f); fclose(f); }
static void fresh(void) {
    memset(pixels, 0, sizeof pixels); pixels[1 * 8 + 2] = pixels[2 * 8 + 5] = 1; pixels[1 * 8 + 3] = pixels[2 * 8 + 6] = 2;
    made = 0; releases = 0; answer = 500; sheet.kind[4] = 1;
}
static void at(int graph, int sx, int sy, int w, int h, int want_graph, int want_x, int want_y) {
    pictures_redirect(&graph, &sx, &sy, w, h);
    CHECK_INT(graph, want_graph); CHECK_INT(sx, want_x); CHECK_INT(sy, want_y);
}

static void load_file(void) {
    static const unsigned char text[] = {1, 2}; start(1);
    s(8); s(4); s(2); s(1); b(2); b(1); b(1); b(0); s(2); s(1); s(5); s(2); l(picfile_sum(text, 2, 2, 1, sheet.palette)); b(60); b(50); b(40); b(0);
    l(3 + 2); run(PAINT, 1, 0, 0); run(KEEP, 1, 0, 0);
    save(); CHECK(pictures_load(1, path(L"diavo-test.pic")));
}
static void draws_our_picture_instead(void) {
    fresh(); load_file(); pictures_made(77, &sheet, make, release); pictures_use(1, 1);
    CHECK_INT(made, 1); CHECK_INT(made_w, 2); CHECK_INT(made_h, 1); CHECK_INT(drawn[0], 2); CHECK_INT(drawn[1], 2);      /* 내용이 같은 두 네모는 그림 하나로 */
    at(77, 2, 1, 2, 1, 500, 0, 0); at(77, 5, 2, 2, 1, 500, 0, 0); at(77, 6, 2, 1, 1, 500, 1, 0);
}
static void leaves_everything_else_alone(void) {
    at(77, 1, 1, 2, 1, 77, 1, 1); at(77, 2, 1, 3, 1, 77, 2, 1); at(77, 2, 0, 2, 2, 77, 2, 0); at(77, 0, 0, 8, 4, 77, 0, 0);      /* 네모를 벗어나는 그리기 */
    at(78, 2, 1, 2, 1, 78, 2, 1);
    pictures_use(0, 1); at(77, 2, 1, 2, 1, 77, 2, 1);                                         /* 일본어 */
    pictures_use(2, 1); at(77, 2, 1, 2, 1, 77, 2, 1);                                         /* 그림 파일이 없는 언어 */
    pictures_use(1, 1); at(77, 2, 1, 2, 1, 500, 0, 0);
}
static void ignores_pictures_it_does_not_know(void) {
    fresh(); pixels[1 * 8 + 2] = 2; pictures_made(80, &sheet, make, release);
    at(80, 2, 1, 2, 1, 80, 2, 1); at(80, 5, 2, 2, 1, 500, 0, 0);                           /* 내용이 다른 네모만 그대로 */
    fresh(); sheet.w = 7; pictures_made(81, &sheet, make, release); sheet.w = 8; CHECK_INT(made, 0); at(81, 2, 1, 2, 1, 81, 2, 1);
    fresh(); sheet.kind[4] = 4; pictures_made(82, &sheet, make, release); CHECK_INT(made, 0); at(82, 2, 1, 2, 1, 82, 2, 1);
}
static void finds_its_texts_on_a_taller_sheet(void) {      /* 0.16-12의 그림 모음은 아래에 줄이 더 붙었다. 글자의 자리는 그대로다 */
    static unsigned char tall[8 * 6]; fresh(); memcpy(tall, pixels, sizeof pixels); sheet.pixels = tall;
    sheet.h = 6; pictures_made(95, &sheet, make, release); CHECK_INT(made, 1); at(95, 2, 1, 2, 1, 500, 0, 0); at(95, 5, 2, 2, 1, 500, 0, 0);
    sheet.h = 3; pictures_made(96, &sheet, make, release); at(96, 2, 1, 2, 1, 96, 2, 1);      /* 더 작은 그림은 다른 그림이다 */
    sheet.h = 4; sheet.pixels = pixels;
}
static void keeps_the_original_when_ours_cannot_be_made(void) {
    fresh(); answer = -1; pictures_made(83, &sheet, make, release); at(83, 2, 1, 2, 1, 83, 2, 1); at(83, 5, 2, 2, 1, 83, 5, 2);
}
static void forgets_a_picture_whose_number_is_used_again(void) {
    fresh(); answer = 600; pictures_made(77, &sheet, make, release); at(77, 2, 1, 2, 1, 600, 0, 0);
    CHECK_INT(releases, 1); CHECK_INT(released[0], 500);                                    /* 전에 쓰던 우리 그림은 없앤다 */
    memset(pixels, 0, sizeof pixels); pictures_made(77, &sheet, make, release); CHECK_INT(releases, 2); CHECK_INT(released[1], 600); at(77, 2, 1, 2, 1, 77, 2, 1); at(77, 5, 2, 2, 1, 77, 5, 2);
}
static void square(int x, int y, int effect, const unsigned char *text, int shade) {      /* 2x1을 한 가지 색으로 칠한다 */
    s(8); s(4); s(2); s(1); b(1); b(1); b(1); b(effect); s(x); s(y); l(picfile_sum(text, 2, 2, 1, sheet.palette)); b(shade + 20); b(shade + 10); b(shade); b(0); l(3); run(PAINT, 2, 0, 0);
}
static void sound_effects_can_be_left_as_they_are(void) {
    static const unsigned char text[] = {1, 2}, effect[] = {2, 2}; start(2); square(2, 1, 0, text, 40); square(0, 3, 1, effect, 10);
    save(); CHECK(pictures_load(4, path(L"diavo-test.pic"))); CHECK_INT(pictures_effects(4), 1); CHECK_INT(pictures_effects(1), 0); CHECK_INT(pictures_effects(0), 0); CHECK_INT(pictures_effects(9), 0);
    fresh(); pixels[3 * 8] = pixels[3 * 8 + 1] = 2; answer = 700; pictures_made(85, &sheet, make, release);      /* 언어 1의 네모가 700, 언어 4의 둘이 701과 702 */
    pictures_use(4, 1); at(85, 2, 1, 2, 1, 701, 0, 0); at(85, 0, 3, 2, 1, 702, 0, 0);
    pictures_use(4, 0); at(85, 2, 1, 2, 1, 701, 0, 0); at(85, 0, 3, 2, 1, 85, 0, 3);
    pictures_use(1, 0); at(85, 2, 1, 2, 1, 700, 0, 0); pictures_use(1, 1);
}
/* 적의 그림은 그 적이 나올 때마다 만들고 지운다 */
static void our_pictures_go_away_with_the_one_of_the_game(void) {
    releases = 0; pictures_freed(12345, release); CHECK_INT(releases, 0); at(85, 2, 1, 2, 1, 700, 0, 0);
    pictures_freed(85, release); CHECK_INT(releases, 3); CHECK(released[0] == 700 && released[1] == 701 && released[2] == 702);      /* 네모 둘이 함께 쓰던 700도 한 번만 */
    at(85, 2, 1, 2, 1, 85, 2, 1); at(85, 5, 2, 2, 1, 85, 5, 2); pictures_freed(85, release); CHECK_INT(releases, 3);
    fresh(); pictures_made(86, &sheet, make, release); at(86, 2, 1, 2, 1, 500, 0, 0); pictures_freed(500, release);
    CHECK_INT(releases, 0); at(86, 2, 1, 2, 1, 86, 2, 1);                                   /* 게임이 그림을 모두 지울 때는 우리 것도 섞여 있다. 이미 없앤 것은 쓰지 않는다 */
}
static void broken_files_change_nothing(void) {
    size--; save(); CHECK(!pictures_load(3, path(L"diavo-test.pic"))); CHECK(!pictures_load(3, path(L"diavo-none.pic")));
    fresh(); pictures_made(90, &sheet, make, release); pictures_use(3, 1); at(90, 2, 1, 2, 1, 90, 2, 1);
    DeleteFileW(path(L"diavo-test.pic"));
}
/* 모듈에 빌려주는 것: 게임이 풀어 놓은 점을 XRGB로 받는다. 색표 그림, 24비트, 32비트(색 자리가 뒤집힌 것) */
static unsigned xrgb[8 * 4];
/* 읽을 자리(out)가 NULL이면 아무것도 읽지 않는다. 새 그림은 자리·너비·높이·점의 수를 확인한 뒤에만 만든다 */
static void checks_the_arguments_of_reads_and_new_pictures(void) {
    fresh();
    CHECK_INT(pictures_xrgb(&sheet, NULL, 32), 0);
    unsigned dots[4] = {1, 2, 3, 4};
    CHECK_INT(pictures_dots_ok(dots, 2, 2), 1);
    CHECK_INT(pictures_dots_ok(NULL, 2, 2), 0);                     /* 점의 자리가 없다 */
    CHECK_INT(pictures_dots_ok(dots, 0, 2), 0);                     /* 너비가 0 */
    CHECK_INT(pictures_dots_ok(dots, 2, -1), 0);                    /* 높이가 음수 */
    CHECK_INT(pictures_dots_ok(dots, 70000, 70000), 0);             /* 점이 너무 많다 */
    CHECK_INT(pictures_dots_ok(dots, 2147483647, 2), 0);            /* 곱이 int를 넘는다 */
    CHECK_INT(pictures_new(NULL, 2, 2), -1);
    CHECK_INT(pictures_new(dots, 0, 2), -1);
}
static void reads_the_points_of_the_game(void) {
    fresh(); CHECK_INT(pictures_xrgb(&sheet, xrgb, 32), 1); CHECK_INT(xrgb[0], 0); CHECK_INT(xrgb[1 * 8 + 2], 0x1e140a); CHECK_INT(xrgb[1 * 8 + 3], 0x3c3228);
    CHECK_INT(pictures_xrgb(&sheet, xrgb, 31), 0);                              /* 자리가 모자란다 */
    static unsigned char three[] = {1, 2, 3, 4, 5, 6, 0, 0};                     /* 파랑, 초록, 빨강 순서. 한 줄은 4의 배수 */
    BaseImage b = {.kind = {[4] = 3, [5] = 24, [18] = 0xff, [21] = 0xff, [24] = 0xff}, .w = 2, .h = 1, .pitch = 8, .pixels = three};
    CHECK_INT(pictures_xrgb(&b, xrgb, 32), 1); CHECK_INT(xrgb[0], 0x030201); CHECK_INT(xrgb[1], 0x060504);
    static unsigned char four[] = {1, 2, 3, 9};
    BaseImage c = {.kind = {[4] = 4, [5] = 32, [16] = 0xff, [21] = 0xff, [26] = 0xff}, .w = 1, .h = 1, .pitch = 4, .pixels = four};
    CHECK_INT(pictures_xrgb(&c, xrgb, 32), 1); CHECK_INT(xrgb[0], 0x010203);
    b.kind[4] = 2; CHECK_INT(pictures_xrgb(&b, xrgb, 32), 0);                  /* 16비트는 읽지 않는다 */
    unsigned dots[3] = {0x112233, 0xaabbcc, 0};
    BaseImage d; pictures_argb_image(&d, dots, 3, 1);                              /* 게임의 LoadGraph처럼 검은 점은 투명하다 */
    CHECK_INT(d.kind[4], 4); CHECK_INT(d.pitch, 12); CHECK_INT(pictures_xrgb(&d, xrgb, 32), 1); CHECK_INT(xrgb[0], 0x112233); CHECK_INT(xrgb[1], 0xaabbcc);
    const unsigned *argb = (const unsigned *)d.pixels;
    CHECK(argb[0] == 0xff112233 && argb[1] == 0xffaabbcc && argb[2] == 0);
    CHECK_INT(d.kind[11], 8); CHECK_INT(d.kind[15], 24); CHECK(!memcmp(d.kind + 28, "\0\0\0\xff", 4));
}
static int asked_release;
static int asked(int graph) { asked_release = graph; return 0; }
static int __cdecl loads(const char *path, int flag) { pictures_capture(&sheet); return 5; }
static int __cdecl fails(const char *path, int flag) { return -1; }
static void captures_the_next_picture_only_when_asked(void) {
    int w = 0, h = 0; fresh();
    pictures_capture(&sheet);                                                /* 기다리지 않을 때 만든 그림은 지나간다 */
    CHECK_INT(pictures_read(loads, asked, "x", xrgb, 32, &w, &h), 1); CHECK_INT(w, 8); CHECK_INT(h, 4); CHECK_INT(asked_release, 5); CHECK_INT(xrgb[1 * 8 + 2], 0x1e140a);
    asked_release = -7; CHECK_INT(pictures_read(fails, asked, "x", xrgb, 32, &w, &h), 0); CHECK_INT(asked_release, -7);
    CHECK_INT(pictures_read(loads, asked, "x", xrgb, 31, &w, &h), 0); CHECK_INT(asked_release, 5);      /* 자리가 모자라도 그림은 없앤다 */
}
static void finds_the_functions_of_the_game(void) {
    const struct { const char *build; unsigned create, make, draw, extend, release; } known[] = {{"10", 0x17e7d0, 0x1748b0, 0x1775d0, 0x1771f0, 0x1df5e0}, {"03", 0x17bdb0, 0x171e70, 0x174b90, 0x1747b0, 0x1dcbf0},
                                                                                                  {"run", 0x182ed0, 0x178f90, 0x17bcc0, 0x17b8e0, 0x1e3d00}};
    for (int i = 0; i < 3; i++) {
        unsigned char *m = map_exe(known[i].build); Image x; int n; if (!m || !image_open(&x, m)) continue;
        CHECK(image_find(&x, PATTERN_CREATE_GRAPH, &n) == m + known[i].create); CHECK_INT(n, 1);
        CHECK(image_find(&x, PATTERN_GRAPH_FROM_IMAGE, &n) == m + known[i].make); CHECK_INT(n, 1);
        CHECK(image_find(&x, PATTERN_DRAW_RECT, &n) == m + known[i].draw); CHECK_INT(n, 1);
        CHECK(image_find(&x, PATTERN_DRAW_EXTEND, &n) == m + known[i].extend); CHECK_INT(n, 1);
        CHECK(image_find(&x, PATTERN_FREE_HANDLE, &n) == m + known[i].release); CHECK_INT(n, 1);
    }
}
TEST_MAIN(RUN(draws_our_picture_instead) RUN(leaves_everything_else_alone) RUN(ignores_pictures_it_does_not_know) RUN(finds_its_texts_on_a_taller_sheet) RUN(keeps_the_original_when_ours_cannot_be_made)
          RUN(forgets_a_picture_whose_number_is_used_again) RUN(sound_effects_can_be_left_as_they_are)
          RUN(our_pictures_go_away_with_the_one_of_the_game) RUN(broken_files_change_nothing) RUN(finds_the_functions_of_the_game)
          RUN(reads_the_points_of_the_game) RUN(captures_the_next_picture_only_when_asked) RUN(checks_the_arguments_of_reads_and_new_pictures))
