#include "storage.h"

#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>

#ifndef PS4_STORAGE_ROOT
#define PS4_STORAGE_ROOT "/data/ps4lgp"
#endif

#define LGP_ROOT   PS4_STORAGE_ROOT
#define LGP_GAME   LGP_ROOT "/game"
#define LGP_SAVES  LGP_ROOT "/saves"
#define LGP_CONFIG LGP_ROOT "/config"
#define LGP_LOGS   LGP_ROOT "/logs"

static FILE *g_log_file;

static int ensure_directory(const char *path) {
    struct stat info;

    if (mkdir(path, 0777) == 0) return 0;
    if (errno != EEXIST) return -1;
    if (stat(path, &info) != 0 || !S_ISDIR(info.st_mode)) return -1;
    return 0;
}

static int create_default_settings(void) {
    const char *path = LGP_CONFIG "/settings.ini";
    FILE *file = fopen(path, "r");

    if (file) {
        fclose(file);
        return 0; /* Never overwrite the user's existing settings. */
    }
    if (errno != ENOENT) return -1;

    file = fopen(path, "w");
    if (!file) return -1;
    if (fputs("# Pokemon Let's Go PS4 settings\n"
              "fps=30\n"
              "width=1280\n"
              "height=720\n"
              "scale=1\n"
              "vsync=1\n", file) < 0) {
        fclose(file);
        return -1;
    }
    if (fclose(file) != 0) return -1;
    return 0;
}

int ps4_storage_init(void) {
    if (g_log_file) return 0;
    if (ensure_directory(LGP_ROOT) != 0 ||
        ensure_directory(LGP_GAME) != 0 ||
        ensure_directory(LGP_SAVES) != 0 ||
        ensure_directory(LGP_CONFIG) != 0 ||
        ensure_directory(LGP_LOGS) != 0) {
        return -1;
    }

    if (create_default_settings() != 0) return -1;
    g_log_file = fopen(LGP_LOGS "/startup.log", "a");
    if (!g_log_file) return -1;
    return 0;
}

static int nonempty_regular_file(const char *path) {
    struct stat info;
    if (stat(path, &info) != 0) {
        if (errno == ENOENT || errno == ENOTDIR) return 0;
        return -1;
    }
    return S_ISREG(info.st_mode) && info.st_size > 0 ? 1 : 0;
}

int ps4_storage_game_ready(void) {
    static const char *const required[] = {
        LGP_GAME "/base.nsp",
        LGP_GAME "/update.nsp",
        LGP_GAME "/prod.keys"
    };
    unsigned i;
    for (i = 0; i < sizeof(required) / sizeof(required[0]); ++i) {
        int result = nonempty_regular_file(required[i]);
        if (result <= 0) return result;
    }
    return 1;
}

void ps4_storage_log(const char *message) {
    if (!g_log_file || !message) return;
    fputs(message, g_log_file);
    fputc('\n', g_log_file);
    fflush(g_log_file);
}

void ps4_storage_shutdown(void) {
    if (g_log_file) {
        fclose(g_log_file);
        g_log_file = NULL;
    }
}
