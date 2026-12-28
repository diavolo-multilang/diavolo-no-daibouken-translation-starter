/* 스틸 볼 런 모듈의 세이브. 게임의 세이브 이름을 모듈 폴더로 돌리고, 처음 한 번 루트의 세이브를 그 폴더로 복사한다.
   루트 파일은 읽기만 한다. 복사는 saves.c의 뮤텍스 아래에서 하며, 끊기면 표가 없으니 다음에 켤 때 다시 한다 */
#include "sbr_saves.h"
#include "file.h"
#include "log.h"
#include "saves.h"
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <wctype.h>

/* ---- 게임의 세이브 이름 맞추기 ---- */

/* 00.dat, 0N.dat, 0Nn.dat, 0Ne.dat(N=1..3)만 맞다. 맞으면 소문자로 leaf에 적는다 */
static int save_leaf(const wchar_t *s, wchar_t *leaf) {
    size_t n = wcslen(s);
    if (n > 8) return 0;
    for (size_t i = 0; i <= n; i++) leaf[i] = (wchar_t)towlower(s[i]);
    if (!wcscmp(leaf, L"00.dat")) return 1;
    if (leaf[0] != L'0' || leaf[1] < L'1' || leaf[1] > L'3') return 0;
    if (!wcscmp(leaf + 2, L".dat")) return 1;
    return (leaf[2] == L'n' || leaf[2] == L'e') && !wcscmp(leaf + 3, L".dat");
}
int sbr_save_name(const wchar_t *path, const wchar_t *game, wchar_t leaf[16]) {
    const wchar_t *name = path;
    if (!path || !game) return 0;
    size_t g = wcslen(game);
    if (path[0] == L'.' && path[1] == L'\\') name = path + 2;                              /* .\01.dat */
    else if (g && !_wcsnicmp(path, game, g)) name = path + g;                              /* 게임 폴더 아래의 절대 이름 */
    return save_leaf(name, leaf);                                                           /* 그 밖의 폴더는 이름에 \나 :이 있어 맞지 않는다 */
}

/* ---- 모듈 폴더로 돌리기 ---- */

static wchar_t saves_dir[MAX_PATH], game_dir[MAX_PATH];
static int armed;

void sbr_saves_arm(const wchar_t *saves, const wchar_t *game) {
    if (!saves || !game) { armed = 0; return; }
    wcsncpy(saves_dir, saves, MAX_PATH - 1); saves_dir[MAX_PATH - 1] = 0;
    wcsncpy(game_dir, game, MAX_PATH - 1); game_dir[MAX_PATH - 1] = 0;
    armed = 1;                                          /* 마지막에 켠다: 켜졌을 때는 두 폴더가 이미 적혀 있다 */
}
int sbr_saves_redirect(const wchar_t *path, wchar_t *out) {
    wchar_t leaf[16];
    if (!armed || !sbr_save_name(path, game_dir, leaf)) return 0;
    int n = swprintf(out, MAX_PATH, L"%ls%ls", saves_dir, leaf);
    if (n <= 0 || n >= MAX_PATH) out[0] = 0;                                              /* 못 적으면 빈 이름: 열지 못하고, 루트로 돌아가지 않는다 */
    return 1;
}

/* ---- 실제 파일 동작 ---- */

static int real_state(const wchar_t *path) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    if (GetFileAttributesExW(path, GetFileExInfoStandard, &d)) return 1;
    DWORD e = GetLastError();
    return e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND ? 0 : -1;
}
static int real_read(const wchar_t *path, unsigned char **data, size_t *size) {
    int have = real_state(path);
    if (have <= 0) return have;
    *data = file_read(path, size);
    return *data ? 1 : -1;
}
static int real_write(const wchar_t *path, const unsigned char *data, size_t size) { return saves_real_io.write(path, data, size, 1); }
static int real_move(const wchar_t *from, const wchar_t *to) { return saves_real_io.move(from, to); }
static int real_remove(const wchar_t *path) {
    SetFileAttributesW(path, FILE_ATTRIBUTE_NORMAL);
    return DeleteFileW(path) || GetLastError() == ERROR_FILE_NOT_FOUND;
}
static int real_make(const wchar_t *dir) {
    wchar_t p[MAX_PATH]; size_t n;
    wcsncpy(p, dir, MAX_PATH - 1); p[MAX_PATH - 1] = 0;
    n = wcslen(p);
    if (n > 1 && p[n - 1] == L'\\') p[n - 1] = 0;
    if (!CreateDirectoryW(p, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return 0;
    DWORD a = GetFileAttributesW(p);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) != 0;
}
const SbrCopyIo sbr_real_copy_io = {real_state, real_read, real_write, real_move, real_remove, real_make, 10000};

/* ---- 처음 한 번의 복사 ---- */

/* folder + name + tail. MAX_PATH에 들어가지 않으면 0 */
static int at(wchar_t *out, const wchar_t *folder, const wchar_t *name, const wchar_t *tail) {
    int n = swprintf(out, MAX_PATH, L"%ls%ls%ls", folder, name, tail);
    return n > 0 && n < MAX_PATH;
}
/* 0N + tail. N은 칸 번호 */
static void slot_name(wchar_t *out, int slot, const wchar_t *tail) { swprintf(out, 16, L"0%d%ls", slot, tail); }

/* 임시 이름에 쓰고 디스크에 내린 뒤 덮어서 옮긴다. 옮기지 못하면 임시 파일을 지운다. 본체는 이렇게만 생긴다 */
static int put(const SbrCopyIo *io, const wchar_t *dir, const wchar_t *name, const unsigned char *data, size_t size) {
    wchar_t to[MAX_PATH], tmp[MAX_PATH];
    if (!at(to, dir, name, L"") || !at(tmp, dir, name, L".tmp")) return 0;
    if (!io->write(tmp, data, size)) return 0;
    if (io->move(tmp, to)) return 1;
    io->remove(tmp);
    return 0;
}
/* 루트 파일 하나를 읽는다. 1 읽음(data는 free로 푼다), 0 없음, -1 못 읽음 */
static int root_file(const SbrCopyIo *io, const wchar_t *root, const wchar_t *name, unsigned char **data, size_t *size) {
    wchar_t p[MAX_PATH];
    if (!at(p, root, name, L"")) return -1;
    return io->read(p, data, size);
}
/* 그대로 옮기는 파일(짝 파일, 00.dat). 루트에 없으면 건너뛰고 1 */
static int copy_plain(const SbrCopyIo *io, const wchar_t *root, const wchar_t *dir, const wchar_t *name) {
    unsigned char *data = NULL; size_t size = 0;
    int got = root_file(io, root, name, &data, &size), ok;
    if (got <= 0) return got == 0;
    ok = put(io, dir, name, data, size);
    free(data);
    return ok;
}
/* 한 칸. 모듈 폴더에 본체가 이미 있으면 그대로 두고, 루트에 없거나 이 게임의 것이 아니면 건너뛴다.
   짝 파일(n, e)을 먼저 옮기고 본체를 마지막에 옮긴다. 그래서 끊겨도 본체가 있는 칸은 짝 파일까지 온전하다 */
static int copy_slot(const SbrCopyIo *io, const wchar_t *root, const wchar_t *dir, int slot, unsigned built) {
    wchar_t body[16], pair_n[16], pair_e[16], to[MAX_PATH];
    unsigned char *data = NULL; size_t size = 0;
    int ok = 0, have, got;
    slot_name(body, slot, L".dat"); slot_name(pair_n, slot, L"n.dat"); slot_name(pair_e, slot, L"e.dat");
    if (!at(to, dir, body, L"")) return 0;
    have = io->state(to);
    if (have) return have > 0;
    got = root_file(io, root, body, &data, &size);
    if (got == 0) { log_line("sbr saves: slot %d not copied, the game folder has no 0%d.dat", slot, slot); return 1; }
    if (got < 0) return 0;
    if (!saves_ours(data, size, built)) {                                                 /* 다른 버전이나 다른 게임의 칸. 줄 하나를 남겨 빠진 까닭을 나중에 알 수 있게 한다 */
        log_line("sbr saves: slot %d not copied, 0%d.dat is not a save of this game (other version or other game)", slot, slot);
        ok = 1;
    } else ok = copy_plain(io, root, dir, pair_n) && copy_plain(io, root, dir, pair_e) && put(io, dir, body, data, size);
    free(data);
    return ok;
}
static int copy_all(const SbrCopyIo *io, const wchar_t *root, const wchar_t *dir, unsigned built) {
    wchar_t marker[MAX_PATH], to00[MAX_PATH];
    int have;
    if (!at(marker, dir, L"copied", L"")) return 0;
    have = io->state(marker);
    if (have) return have > 0;                                                            /* 표가 있으면 다시 복사하지 않는다 */
    if (!io->make(dir)) return 0;
    for (int slot = 1; slot <= 3; slot++) if (!copy_slot(io, root, dir, slot, built)) return 0;
    if (!at(to00, dir, L"00.dat", L"")) return 0;
    have = io->state(to00);
    if (have < 0) return 0;
    if (!have && !copy_plain(io, root, dir, L"00.dat")) return 0;                        /* 모듈 폴더에 00.dat이 없을 때만 */
    return put(io, dir, L"copied", (const unsigned char *)"1", 1);                       /* 여기까지 왔을 때만 표 */
}
int sbr_saves_copy(const wchar_t *root, const wchar_t *dir, unsigned built, const SbrCopyIo *io) {
    void *lock = saves_hold(io->wait_ms);
    int ok;
    if (!lock) return 0;                                                                  /* 다른 호출이 쓰는 중이면 기다리다 못 잡는다 */
    ok = copy_all(io, root, dir, built);
    saves_drop(lock);
    return ok;
}
