/* 스틸 볼 런 세이브 시험. 게임 세이브 이름 맞추기, 모듈 폴더로 돌리기, 처음 한 번의 복사를 본다.
   복사는 쓰기가 끊기는 자리마다 가로채 끊고 다시 해 본다. 파일은 임시 폴더에 만들고, 루트 파일의 크기와 시각이 그대로인지 본다 */
#include "test.h"
#include "file.h"
#include "log.h"
#include "saves.h"
#include "sbr_saves.h"
#include <stdlib.h>
#include <string.h>

#define BUILD10 0x6162537bu
#define BUILD12 0x61c94b52u
enum { SAVE_BIG = 299006 };

static unsigned seed = 1;
static void fill(unsigned char *p, size_t n) { for (size_t i = 0; i < n; i++) { seed = seed * 1103515245u + 12345u; p[i] = (unsigned char)(seed >> 16); } }
static unsigned get32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }
static void put32(unsigned char *p, unsigned v) { for (int i = 0; i < 4; i++) p[i] = (unsigned char)(v >> 8 * i); }
/* saves.c가 알아보는 첫 조각을 가진 칸(test_saves.c의 save_of와 같은 모양). 레벨이 있으면 -10, 실행 레벨이 있으면 The Run */
static void save_of(unsigned char *out, size_t size, unsigned y, unsigned run_level, unsigned level) {
    unsigned char p[0x330]; unsigned sum = 0;
    fill(out, size); fill(p, sizeof p);
    put32(p + 0x24c, y); put32(p + 0x258, run_level); put32(p + 0x25c, level);
    for (int i = 0; i < 0x330; i += 4) sum += get32(p + i);
    for (int i = 0; i < 0x330; i++) {
        int k = 8 * (i & 3); unsigned row = (unsigned)i >> 4;
        unsigned add = (0xa82bedf8u >> k & 255) + row * (0x10dd2399u >> k & 255), mix = (sum >> k & 255) + row * (0x58d2c678u >> k & 255);
        out[i] = (unsigned char)((p[i] ^ (mix & 255)) - add);
    }
    put32(out + 0x330, sum);
}
static unsigned char the_run[SAVE_BIG], old10[SAVE_BIG];
static void make_saves(void) { save_of(the_run, SAVE_BIG, 0, 7, 3); save_of(old10, SAVE_BIG, 9, 0, 1); }

static wchar_t base[MAX_PATH], root[MAX_PATH], dir[MAX_PATH];                    /* base 아래의 게임 폴더와 모듈 세이브 폴더 */

/* ---- 파일 도구 ---- */
static void wipe(const wchar_t *folder) {
    WIN32_FIND_DATAW f; wchar_t pat[MAX_PATH], p[MAX_PATH];
    swprintf(pat, MAX_PATH, L"%ls*", folder);
    HANDLE h = FindFirstFileW(pat, &f);
    if (h == INVALID_HANDLE_VALUE) { RemoveDirectoryW(folder); return; }
    do {
        if (!wcscmp(f.cFileName, L".") || !wcscmp(f.cFileName, L"..")) continue;
        swprintf(p, MAX_PATH, L"%ls%ls", folder, f.cFileName);
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { wcscat(p, L"\\"); wipe(p); }
        else { SetFileAttributesW(p, FILE_ATTRIBUTE_NORMAL); DeleteFileW(p); }
    } while (FindNextFileW(h, &f));
    FindClose(h);
    RemoveDirectoryW(folder);
}
static void path_of(wchar_t *out, const wchar_t *folder, const wchar_t *name) { swprintf(out, MAX_PATH, L"%ls%ls", folder, name); }
static void put(const wchar_t *folder, const wchar_t *name, const unsigned char *data, size_t size) {
    wchar_t p[MAX_PATH]; path_of(p, folder, name); FILE *f = _wfopen(p, L"wb"); CHECK(f != NULL);
    if (f) { fwrite(data, 1, size, f); fclose(f); }
}
static int same(const wchar_t *folder, const wchar_t *name, const unsigned char *data, size_t size) {
    wchar_t p[MAX_PATH]; size_t got = 0; path_of(p, folder, name);
    unsigned char *now = file_read(p, &got);
    int ok = now && got == size && !memcmp(now, data, size);
    free(now); return ok;
}
static int exists(const wchar_t *folder, const wchar_t *name) { wchar_t p[MAX_PATH]; path_of(p, folder, name); return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }
static void drop(const wchar_t *folder, const wchar_t *name) { wchar_t p[MAX_PATH]; path_of(p, folder, name); SetFileAttributesW(p, FILE_ATTRIBUTE_NORMAL); DeleteFileW(p); }
/* 루트 파일의 크기와 쓴 시각. 복사가 끝나도 같아야 한다 */
static const wchar_t *const ROOT_NAMES[] = {L"00.dat", L"01.dat", L"01n.dat", L"01e.dat", L"02.dat", L"02n.dat", L"02e.dat", L"03.dat", L"03n.dat", L"03e.dat"};
static WIN32_FILE_ATTRIBUTE_DATA stamp[sizeof ROOT_NAMES / sizeof ROOT_NAMES[0]];
static void remember_root(void) {
    for (size_t i = 0; i < sizeof ROOT_NAMES / sizeof ROOT_NAMES[0]; i++) {
        wchar_t p[MAX_PATH]; path_of(p, root, ROOT_NAMES[i]); CHECK(GetFileAttributesExW(p, GetFileExInfoStandard, &stamp[i]));
    }
}
/* 루트 파일의 내용. setup이 쓴 그대로여야 한다. ROOT_NAMES와 같은 순서 */
static const struct { const unsigned char *data; size_t size; } ROOT_DATA[] = {
    {(const unsigned char *)"settings", 8}, {the_run, SAVE_BIG}, {(const unsigned char *)"n1", 2}, {(const unsigned char *)"e1", 2},
    {old10, SAVE_BIG}, {(const unsigned char *)"n2", 2}, {(const unsigned char *)"e2", 2},
    {the_run, SAVE_BIG}, {(const unsigned char *)"n3", 2}, {(const unsigned char *)"e3", 2}};
static int root_untouched(void) {
    for (size_t i = 0; i < sizeof ROOT_NAMES / sizeof ROOT_NAMES[0]; i++) {
        wchar_t p[MAX_PATH]; WIN32_FILE_ATTRIBUTE_DATA d = {0}; size_t got = 0; unsigned char *now;
        int same_bytes;
        path_of(p, root, ROOT_NAMES[i]);
        if (!GetFileAttributesExW(p, GetFileExInfoStandard, &d)) return 0;
        if (memcmp(&d.ftLastWriteTime, &stamp[i].ftLastWriteTime, sizeof d.ftLastWriteTime) || d.nFileSizeLow != stamp[i].nFileSizeLow) return 0;
        now = file_read(p, &got);
        same_bytes = now && got == ROOT_DATA[i].size && !memcmp(now, ROOT_DATA[i].data, got);
        free(now);
        if (!same_bytes) return 0;
    }
    return 1;
}

/* 게임 폴더: 01은 The Run의 칸(짝 파일 있음), 02는 -10의 칸(다른 버전이라 건너뛴다), 03은 The Run의 칸. 00은 설정.
   모듈 폴더에는 03이 이미 있고(남의 것, 그대로 둔다), 01n은 찌꺼기(교체된다) */
static void setup(void) {
    make_saves();
    if (!base[0]) { GetTempPathW(MAX_PATH, base); wcscat(base, L"diavo-sbr-saves-test\\"); }
    wipe(base); CreateDirectoryW(base, NULL);
    path_of(root, base, L"game\\"); CreateDirectoryW(root, NULL);
    path_of(dir, root, L"diavo_lang\\"); CreateDirectoryW(dir, NULL);
    path_of(dir, root, L"diavo_lang\\sbr\\"); CreateDirectoryW(dir, NULL);
    path_of(dir, root, L"diavo_lang\\sbr\\saves\\"); CreateDirectoryW(dir, NULL);
    put(root, L"01.dat", the_run, SAVE_BIG); put(root, L"01n.dat", (const unsigned char *)"n1", 2); put(root, L"01e.dat", (const unsigned char *)"e1", 2);
    put(root, L"02.dat", old10, SAVE_BIG); put(root, L"02n.dat", (const unsigned char *)"n2", 2); put(root, L"02e.dat", (const unsigned char *)"e2", 2);
    put(root, L"03.dat", the_run, SAVE_BIG); put(root, L"03n.dat", (const unsigned char *)"n3", 2); put(root, L"03e.dat", (const unsigned char *)"e3", 2);
    put(root, L"00.dat", (const unsigned char *)"settings", 8);
    path_of(dir, root, L"diavo_lang\\sbr\\saves\\");
    put(dir, L"03.dat", (const unsigned char *)"mine", 4);
    put(dir, L"01n.dat", (const unsigned char *)"stale", 5);
    remember_root();
}

/* ---- 끊기는 자리를 세는 io ---- */
static int ops_left = -1, ops_done;                       /* -1: 끊지 않는다. 0이면 다음 호출부터 모두 실패한다 */
static int allow(void) { ops_done++; if (ops_left < 0) return 1; if (ops_left == 0) return 0; ops_left--; return 1; }
static int f_state(const wchar_t *p) { return allow() ? sbr_real_copy_io.state(p) : -1; }
static int f_read(const wchar_t *p, unsigned char **d, size_t *s) { return allow() ? sbr_real_copy_io.read(p, d, s) : -1; }
static int f_write(const wchar_t *p, const unsigned char *d, size_t s) { return allow() ? sbr_real_copy_io.write(p, d, s) : 0; }
static int f_move(const wchar_t *a, const wchar_t *b) { return allow() ? sbr_real_copy_io.move(a, b) : 0; }
static int f_remove(const wchar_t *p) { return allow() ? sbr_real_copy_io.remove(p) : 0; }
static int f_make(const wchar_t *p) { return allow() ? sbr_real_copy_io.make(p) : 0; }
/* 실제 게임과 같은 10초 기다림. 같은 뮤텍스를 쓰는 다른 시험(test_saves)과 나란히 돌아도 잡을 수 있게 */
static const SbrCopyIo counted = {f_state, f_read, f_write, f_move, f_remove, f_make, 10000};

/* 복사가 끝난 뒤의 모양. 01은 본체까지 옮겨졌고, 02는 다른 버전이라 없고, 03은 남의 것 그대로, 00은 설정 */
static int copied_as_planned(void) {
    return same(dir, L"01.dat", the_run, SAVE_BIG) && same(dir, L"01n.dat", (const unsigned char *)"n1", 2) && same(dir, L"01e.dat", (const unsigned char *)"e1", 2)
        && !exists(dir, L"02.dat") && !exists(dir, L"02n.dat") && !exists(dir, L"02e.dat")
        && same(dir, L"03.dat", (const unsigned char *)"mine", 4) && !exists(dir, L"03n.dat") && !exists(dir, L"03e.dat")
        && same(dir, L"00.dat", (const unsigned char *)"settings", 8) && exists(dir, L"copied")
        && !exists(dir, L"01.dat.tmp") && !exists(dir, L"01n.dat.tmp") && !exists(dir, L"01e.dat.tmp") && !exists(dir, L"00.dat.tmp") && !exists(dir, L"copied.tmp");
}
/* 끊긴 뒤에도 본체가 있으면 짝 파일까지 온전하다. 본체가 마지막에 옮겨지기 때문이다 */
static int cut_leaves_no_half_slot(void) {
    if (exists(dir, L"copied")) return 0;
    if (exists(dir, L"01.dat") && !(same(dir, L"01.dat", the_run, SAVE_BIG) && same(dir, L"01n.dat", (const unsigned char *)"n1", 2) && same(dir, L"01e.dat", (const unsigned char *)"e1", 2))) return 0;
    return !exists(dir, L"02.dat") && same(dir, L"03.dat", (const unsigned char *)"mine", 4);
}

/* ---- 시험들 ---- */
static void names_of_the_saves(void) {
    static const wchar_t *const yes[] = {L"00.dat", L"01.dat", L"02n.dat", L"03e.dat", L"01.DAT", L"02N.Dat", L".\\01.dat", L"C:\\game\\03.dat", L"c:\\GAME\\02E.DAT"};
    static const wchar_t *const no[] = {L"disc.txt", L"04.dat", L"0.dat", L"001.dat", L"01x.dat", L"01n.dat.tmp", L"01.dat.tmp", L"10.dat", L"00n.dat", L"00e.dat",
        L"01nn.dat", L"sub\\01.dat", L"..\\game\\01.dat", L"D:\\other\\01.dat", L"C:\\game2\\01.dat", L"data\\01.dat", L".\\.\\01.dat", L"", L"01.dat ", L"\\01.dat",
        L"C:\\game\\sub\\01.dat", L"C:\\game\\disc.txt", L"01\\.dat", L"0?.dat"};
    wchar_t leaf[16];
    for (size_t i = 0; i < sizeof yes / sizeof yes[0]; i++) CHECK(sbr_save_name(yes[i], L"C:\\game\\", leaf));
    CHECK(sbr_save_name(L"02N.Dat", L"C:\\game\\", leaf) && !wcscmp(leaf, L"02n.dat"));             /* 찾은 이름은 소문자 */
    CHECK(sbr_save_name(L"c:\\GAME\\02E.DAT", L"C:\\game\\", leaf) && !wcscmp(leaf, L"02e.dat"));
    for (size_t i = 0; i < sizeof no / sizeof no[0]; i++) CHECK(!sbr_save_name(no[i], L"C:\\game\\", leaf));
}

static void redirects_only_while_armed(void) {
    wchar_t out[MAX_PATH];
    sbr_saves_arm(NULL, NULL);
    CHECK(!sbr_saves_redirect(L"01.dat", out));
    sbr_saves_arm(L"C:\\game\\diavo_lang\\sbr\\saves\\", L"C:\\game\\");
    CHECK(sbr_saves_redirect(L"01n.dat", out)); CHECK(!wcscmp(out, L"C:\\game\\diavo_lang\\sbr\\saves\\01n.dat"));
    CHECK(sbr_saves_redirect(L"C:\\game\\00.dat", out)); CHECK(!wcscmp(out, L"C:\\game\\diavo_lang\\sbr\\saves\\00.dat"));
    CHECK(sbr_saves_redirect(L".\\03E.DAT", out)); CHECK(!wcscmp(out, L"C:\\game\\diavo_lang\\sbr\\saves\\03e.dat"));
    CHECK(!sbr_saves_redirect(L"disc.txt", out));                                                  /* 다른 파일은 그대로 */
    CHECK(!sbr_saves_redirect(L"data\\01.dat", out));
    sbr_saves_arm(NULL, NULL);
    CHECK(!sbr_saves_redirect(L"01.dat", out));
}

/* 두 폴더는 arm에서 받아 둔다. 부른 쪽이 버퍼를 나중에 바꿔도, 그 뒤의 열기는 받아 둔 폴더로 맞춘다. 한쪽만 주면 켜지 않는다 */
static void arm_keeps_both_folders(void) {
    wchar_t out[MAX_PATH], saves[MAX_PATH], game[MAX_PATH];
    wcscpy(saves, L"C:\\game\\diavo_lang\\sbr\\saves\\"); wcscpy(game, L"C:\\game\\");
    sbr_saves_arm(saves, game);
    wcscpy(saves, L"D:\\wrong\\"); wcscpy(game, L"D:\\wrong\\");                                    /* 호출한 쪽의 버퍼가 바뀌어도 */
    CHECK(sbr_saves_redirect(L"02e.dat", out)); CHECK(!wcscmp(out, L"C:\\game\\diavo_lang\\sbr\\saves\\02e.dat"));
    CHECK(sbr_saves_redirect(L"C:\\game\\03n.dat", out)); CHECK(!wcscmp(out, L"C:\\game\\diavo_lang\\sbr\\saves\\03n.dat"));
    CHECK(!sbr_saves_redirect(L"D:\\wrong\\02e.dat", out));                                        /* 게임 폴더가 아니면 안 돌린다 */
    CHECK(!sbr_saves_redirect(L"C:\\other\\02e.dat", out));
    sbr_saves_arm(L"C:\\game\\diavo_lang\\sbr\\saves\\", NULL);                                   /* 한쪽만 있으면 켜지 않는다 */
    CHECK(!sbr_saves_redirect(L"02e.dat", out));
    sbr_saves_arm(NULL, L"C:\\game\\");
    CHECK(!sbr_saves_redirect(L"02e.dat", out));
    sbr_saves_arm(NULL, NULL);
}

static void ours_by_size_and_first_piece(void) {
    unsigned char bad[SAVE_BIG];
    make_saves();
    memcpy(bad, old10, SAVE_BIG); bad[100] ^= 1;                                                      /* 합이 맞지 않는다 */
    CHECK(saves_ours(the_run, SAVE_BIG, BUILD12)); CHECK(!saves_ours(the_run, SAVE_BIG, BUILD10));
    CHECK(saves_ours(old10, SAVE_BIG, BUILD10)); CHECK(!saves_ours(old10, SAVE_BIG, BUILD12));
    CHECK(!saves_ours(old10, 297806, BUILD10)); CHECK(!saves_ours(old10, 100, BUILD10));          /* -03의 크기, 너무 짧음 */
    CHECK(!saves_ours(bad, SAVE_BIG, BUILD10)); CHECK(!saves_ours(the_run, SAVE_BIG, 0x61583147u));
}

static void copies_the_own_saves_and_nothing_else(void) {
    setup();
    CHECK_INT(sbr_saves_copy(root, dir, BUILD12, &sbr_real_copy_io), 1);
    CHECK(copied_as_planned());
    CHECK(root_untouched());
}

static void marker_is_respected(void) {
    setup();
    CHECK_INT(sbr_saves_copy(root, dir, BUILD12, &sbr_real_copy_io), 1);
    put(dir, L"01.dat", (const unsigned char *)"played", 6);                                         /* 모듈에서 한 번 저장한 뒤 */
    CHECK_INT(sbr_saves_copy(root, dir, BUILD12, &sbr_real_copy_io), 1);
    CHECK(same(dir, L"01.dat", (const unsigned char *)"played", 6));                                /* 표가 있으면 다시 복사하지 않는다 */
    CHECK(root_untouched());
}

static void every_cut_off_leaves_a_rerunnable_state(void) {
    int total;
    setup(); ops_left = -1; ops_done = 0;
    CHECK_INT(sbr_saves_copy(root, dir, BUILD12, &counted), 1);
    total = ops_done;
    CHECK(total > 10); CHECK(copied_as_planned());
    for (int k = 0; k < total; k++) {
        setup(); ops_left = k; ops_done = 0;
        CHECK_INT(sbr_saves_copy(root, dir, BUILD12, &counted), 0);                                 /* 끊긴 곳에서 멈추고 표는 남기지 않는다 */
        CHECK(!exists(dir, L"copied"));
        CHECK(cut_leaves_no_half_slot());
        CHECK(root_untouched());
        ops_left = -1; ops_done = 0;
        CHECK_INT(sbr_saves_copy(root, dir, BUILD12, &counted), 1);                                 /* 다시 하면 끝난다 */
        CHECK(copied_as_planned());
        CHECK(root_untouched());
    }
    ops_left = -1;
}

static void an_unreadable_root_file_is_an_error(void) {
    wchar_t p[MAX_PATH]; HANDLE hold;
    setup(); path_of(p, root, L"01.dat");
    hold = CreateFileW(p, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);                           /* 공유 없이 열면 읽지 못한다 */
    CHECK(hold != INVALID_HANDLE_VALUE);
    CHECK_INT(sbr_saves_copy(root, dir, BUILD12, &sbr_real_copy_io), 0);                            /* 못 읽는 것은 건너뛰기가 아니라 오류다 */
    CHECK(!exists(dir, L"copied")); CHECK(!exists(dir, L"01.dat"));
    if (hold != INVALID_HANDLE_VALUE) CloseHandle(hold);
    CHECK(root_untouched());                                                                        /* 읽을 수 있게 된 뒤에 본다 */
    CHECK_INT(sbr_saves_copy(root, dir, BUILD12, &sbr_real_copy_io), 1);
    CHECK(copied_as_planned());
}

static void a_pair_without_a_body_is_not_copied(void) {
    setup(); drop(root, L"01.dat");
    CHECK_INT(sbr_saves_copy(root, dir, BUILD12, &sbr_real_copy_io), 1);
    CHECK(!exists(dir, L"01.dat")); CHECK(same(dir, L"01n.dat", (const unsigned char *)"stale", 5));  /* 짝 파일도 옮기지 않는다. 남아 있던 것은 그대로 */
}

static void a_save_of_the_other_version_is_skipped_for_either_game(void) {
    setup();
    CHECK_INT(sbr_saves_copy(root, dir, BUILD10, &sbr_real_copy_io), 1);                             /* -10 게임에는 The Run의 칸이 오지 않고, -10의 칸만 온다 */
    CHECK(!exists(dir, L"01.dat")); CHECK(same(dir, L"01n.dat", (const unsigned char *)"stale", 5));
    CHECK(same(dir, L"02.dat", old10, SAVE_BIG)); CHECK(same(dir, L"02n.dat", (const unsigned char *)"n2", 2)); CHECK(same(dir, L"02e.dat", (const unsigned char *)"e2", 2));
    CHECK(exists(dir, L"copied"));
    CHECK(root_untouched());
}

static void an_existing_00_is_kept(void) {
    setup(); put(dir, L"00.dat", (const unsigned char *)"mine00", 6);
    CHECK_INT(sbr_saves_copy(root, dir, BUILD12, &sbr_real_copy_io), 1);
    CHECK(same(dir, L"00.dat", (const unsigned char *)"mine00", 6));
}

/* 모듈 세이브 폴더에 다른 버전의 칸이 있어도 saves.c의 바꾸기와 옮기기는 손대지 않는다 */
static void settle_never_touches_the_module_saves(void) {
    wchar_t kept[MAX_PATH]; SavesDone d;
    setup(); put(dir, L"02.dat", old10, SAVE_BIG);
    path_of(kept, base, L"kept\\");
    d = saves_settle(dir, kept, BUILD12, &saves_real_io);
    CHECK_INT(d.converted, 0); CHECK_INT(d.moved, 0); CHECK_INT(d.stuck, 0);
    CHECK(same(dir, L"02.dat", old10, SAVE_BIG)); CHECK(!exists(base, L"kept"));
}

/* 로그 파일에 text 줄이 있는가 */
static int log_has(const wchar_t *path, const char *text) {
    size_t got = 0, n = strlen(text); int found = 0;
    unsigned char *now = file_read(path, &got);
    if (!now) return 0;
    for (size_t i = 0; !found && i + n <= got; i++) found = !memcmp(now + i, text, n);
    free(now);
    return found;
}
/* 같은 게임의 것이 아닌 칸과 루트에 없는 칸은 줄 하나씩 남긴다. 나중에 빠진 까닭을 알 수 있게. 모듈 폴더에 이미 있는 칸은 말하지 않는다 */
static void skipped_slots_are_logged(void) {
    wchar_t logp[MAX_PATH];
    setup(); drop(root, L"01.dat");
    path_of(logp, base, L"copy.log");
    log_open(logp);
    CHECK_INT(sbr_saves_copy(root, dir, BUILD12, &sbr_real_copy_io), 1);
    log_open(L"");                                                                                 /* 파일을 닫는다 */
    CHECK(log_has(logp, "slot 1 not copied, the game folder has no 01.dat"));
    CHECK(log_has(logp, "slot 2 not copied, 02.dat is not a save of this game"));
    CHECK(!log_has(logp, "slot 3"));
}

static HANDLE lock_ready, lock_stop;
static DWORD WINAPI hold_the_lock(LPVOID arg) {
    HANDLE m = CreateMutexW(NULL, FALSE, L"Local\\diavo-saves");
    (void)arg;
    if (m && WaitForSingleObject(m, INFINITE) == WAIT_OBJECT_0) { SetEvent(lock_ready); WaitForSingleObject(lock_stop, 20000); ReleaseMutex(m); }
    if (m) CloseHandle(m);
    return 0;
}
static void waits_for_the_save_lock(void) {
    HANDLE t;
    setup();
    lock_ready = CreateEventW(NULL, TRUE, FALSE, NULL); lock_stop = CreateEventW(NULL, TRUE, FALSE, NULL);
    CHECK(lock_ready != NULL && lock_stop != NULL);
    t = CreateThread(NULL, 0, hold_the_lock, NULL, 0, NULL); CHECK(t != NULL);
    if (lock_ready) WaitForSingleObject(lock_ready, 5000);
    SbrCopyIo quick = sbr_real_copy_io; quick.wait_ms = 200;
    CHECK_INT(sbr_saves_copy(root, dir, BUILD12, &quick), 0);                                       /* 다른 호출이 쓰는 중이면 기다리다 0 */
    CHECK(!exists(dir, L"01.dat")); CHECK(!exists(dir, L"copied"));
    if (lock_stop) SetEvent(lock_stop);
    if (t) { WaitForSingleObject(t, 20000); CloseHandle(t); }
    CHECK_INT(sbr_saves_copy(root, dir, BUILD12, &sbr_real_copy_io), 1);
    CHECK(copied_as_planned());
    if (lock_ready) CloseHandle(lock_ready);
    if (lock_stop) CloseHandle(lock_stop);
}

TEST_MAIN(RUN(names_of_the_saves) RUN(redirects_only_while_armed) RUN(arm_keeps_both_folders) RUN(ours_by_size_and_first_piece)
    RUN(copies_the_own_saves_and_nothing_else) RUN(marker_is_respected) RUN(every_cut_off_leaves_a_rerunnable_state)
    RUN(an_unreadable_root_file_is_an_error) RUN(a_pair_without_a_body_is_not_copied)
    RUN(a_save_of_the_other_version_is_skipped_for_either_game) RUN(an_existing_00_is_kept) RUN(waits_for_the_save_lock)
    RUN(settle_never_touches_the_module_saves) RUN(skipped_slots_are_logged))
