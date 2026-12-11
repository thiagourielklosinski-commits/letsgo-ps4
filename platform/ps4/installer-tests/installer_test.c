#include "installer.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define ROOT PS4_STORAGE_ROOT
#define GAME_DIR ROOT "/game"
#define BASE GAME_DIR "/base.nsp"
#define UPDATE GAME_DIR "/update.nsp"
#define KEYS GAME_DIR "/prod.keys"
#define STAGE_BASE GAME_DIR "/.base.nsp.part"
#define STAGE_UPDATE GAME_DIR "/.update.nsp.part"
#define STAGE_KEYS GAME_DIR "/.prod.keys.part"
#define SOURCE ROOT "/source.dump"

static int validate_fixture(const char *path) {
    char magic[8] = {0};
    FILE *file = fopen(path, "rb");
    if (!file) return -1;
    size_t n = fread(magic, 1, 7, file);
    fclose(file);
    return n == 7 && memcmp(magic, "LGPTEST", 7) == 0 ? 0 : -1;
}

static int mock_download(const char *url, const char *output_path) {
    FILE *out;
    FILE *in;
    char buffer[64];
    size_t n;
    if (strncmp(url, "https://example.invalid/", 24) != 0) return -1;
    in = fopen(SOURCE, "rb");
    if (!in) return -1;
    out = fopen(output_path, "wb");
    if (!out) { fclose(in); return -1; }
    while ((n = fread(buffer, 1, sizeof(buffer), in)) > 0) {
        if (fwrite(buffer, 1, n, out) != n) {
            fclose(in); fclose(out); return -1;
        }
    }
    fclose(in);
    return fclose(out) == 0 ? 0 : -1;
}

static void remove_installed(void) {
    unlink(BASE);
    unlink(UPDATE);
    unlink(KEYS);
}

static int installed_set_is_complete(void) {
    struct stat a, b, c;
    return stat(BASE, &a) == 0 && a.st_size > 0 &&
           stat(UPDATE, &b) == 0 && b.st_size > 0 &&
           stat(KEYS, &c) == 0 && c.st_size > 0;
}

int main(void) {
    FILE *file;
    mkdir(ROOT, 0777);
    mkdir(GAME_DIR, 0777);

    file = fopen(SOURCE, "wb");
    if (!file) return 1;
    fputs("LGPTEST-user-owned-fixture", file);
    if (fclose(file) != 0) return 1;

    if (ps4_installer_install_game_files(
            SOURCE, SOURCE, SOURCE,
            validate_fixture, validate_fixture, validate_fixture) != 0) return 2;
    if (!installed_set_is_complete()) return 3;
    if (ps4_installer_install_game_files(
            SOURCE, SOURCE, SOURCE,
            validate_fixture, validate_fixture, validate_fixture) == 0) return 4;

    remove_installed();
    if (ps4_installer_download_game_files(
            "http://example.invalid/base",
            "https://example.invalid/update",
            "https://example.invalid/keys", mock_download,
            validate_fixture, validate_fixture, validate_fixture) == 0) return 5;
    if (access(STAGE_BASE, F_OK) == 0 ||
        access(STAGE_UPDATE, F_OK) == 0 ||
        access(STAGE_KEYS, F_OK) == 0) return 6;

    if (ps4_installer_download_game_files(
            "https://example.invalid/base",
            "https://example.invalid/update",
            "https://example.invalid/keys", mock_download,
            validate_fixture, validate_fixture, validate_fixture) != 0) return 7;
    if (!installed_set_is_complete()) return 8;

    remove_installed();
    file = fopen(SOURCE, "wb");
    if (!file) return 9;
    fputs("<html>not a game dump</html>", file);
    fclose(file);
    if (ps4_installer_install_game_files(
            SOURCE, SOURCE, SOURCE,
            validate_fixture, validate_fixture, validate_fixture) == 0) return 10;
    if (access(STAGE_BASE, F_OK) == 0 ||
        access(STAGE_UPDATE, F_OK) == 0 ||
        access(STAGE_KEYS, F_OK) == 0 ||
        access(BASE, F_OK) == 0 ||
        access(UPDATE, F_OK) == 0 ||
        access(KEYS, F_OK) == 0) return 11;

    puts("PS4 installer tests passed: three-file staging, HTTPS gate, validation, no overwrite and cleanup");
    unlink(SOURCE);
    return 0;
}
