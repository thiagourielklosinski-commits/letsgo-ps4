#include "installer.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define ROOT PS4_STORAGE_ROOT
#define GAME_DIR ROOT "/game"
#define INSTALLED GAME_DIR "/game-data.bin"
#define STAGING GAME_DIR "/.incoming.part"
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
    if (strcmp(url, "https://example.invalid/owned-dump") != 0) return -1;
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

int main(void) {
    struct stat info;
    FILE *file;
    mkdir(ROOT, 0777);
    mkdir(GAME_DIR, 0777);

    file = fopen(SOURCE, "wb");
    if (!file) return 1;
    fputs("LGPTEST-user-owned-fixture", file);
    if (fclose(file) != 0) return 1;

    if (ps4_installer_install_file(SOURCE, validate_fixture) != 0) return 2;
    if (stat(INSTALLED, &info) != 0 || info.st_size <= 0) return 3;
    if (ps4_installer_install_file(SOURCE, validate_fixture) == 0) return 4;

    unlink(INSTALLED);
    if (ps4_installer_install_url("http://example.invalid/file",
                                  mock_download, validate_fixture) == 0) return 5;
    if (ps4_installer_install_url("https://example.invalid/owned-dump",
                                  mock_download, validate_fixture) != 0) return 6;
    unlink(INSTALLED);

    file = fopen(SOURCE, "wb");
    if (!file) return 7;
    fputs("<html>not a game dump</html>", file);
    fclose(file);
    if (ps4_installer_install_file(SOURCE, validate_fixture) == 0) return 8;
    if (access(STAGING, F_OK) == 0) return 9;

    puts("PS4 installer tests passed: manual copy, HTTPS gate, validation, no overwrite, cleanup");
    unlink(SOURCE);
    return 0;
}
