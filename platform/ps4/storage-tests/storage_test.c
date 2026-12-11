#include "storage.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifndef PS4_STORAGE_ROOT
#error PS4_STORAGE_ROOT must be set for the isolated storage test
#endif

#define TEST_ROOT PS4_STORAGE_ROOT
#define GAME_DIR TEST_ROOT "/game"
#define SAVES_DIR TEST_ROOT "/saves"
#define CONFIG_DIR TEST_ROOT "/config"
#define LOGS_DIR TEST_ROOT "/logs"
#define SETTINGS_FILE CONFIG_DIR "/settings.ini"
#define LOG_FILE LOGS_DIR "/startup.log"

static int is_directory(const char *path) {
    struct stat info;
    return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

static int file_contains(const char *path, const char *needle) {
    char buffer[1024];
    FILE *file = fopen(path, "r");
    if (!file) return 0;
    size_t count = fread(buffer, 1, sizeof(buffer) - 1, file);
    buffer[count] = '\0';
    fclose(file);
    return strstr(buffer, needle) != NULL;
}

static int write_fixture(const char *path, const char *contents) {
    FILE *file = fopen(path, "w");
    if (!file) return -1;
    if (fputs(contents, file) < 0) {
        fclose(file);
        return -1;
    }
    return fclose(file);
}

int main(void) {
    if (ps4_storage_init() != 0) {
        fputs("storage init failed on first launch\n", stderr);
        return 1;
    }
    if (!is_directory(TEST_ROOT) || !is_directory(GAME_DIR) ||
        !is_directory(SAVES_DIR) || !is_directory(CONFIG_DIR) ||
        !is_directory(LOGS_DIR)) {
        fputs("one or more storage directories are missing\n", stderr);
        ps4_storage_shutdown();
        return 2;
    }
    if (!file_contains(SETTINGS_FILE, "fps=30") ||
        !file_contains(SETTINGS_FILE, "width=1280")) {
        fputs("default settings were not created\n", stderr);
        ps4_storage_shutdown();
        return 3;
    }

    if (ps4_storage_game_ready() != 0) {
        fputs("empty game directory should report missing inputs\n", stderr);
        ps4_storage_shutdown();
        return 8;
    }
    if (write_fixture(GAME_DIR "/base.nsp", "base-fixture") != 0 ||
        write_fixture(GAME_DIR "/update.nsp", "update-fixture") != 0) {
        fputs("could not create partial game fixtures\n", stderr);
        ps4_storage_shutdown();
        return 9;
    }
    if (ps4_storage_game_ready() != 0) {
        fputs("partial inputs must not be reported as ready\n", stderr);
        ps4_storage_shutdown();
        return 10;
    }
    if (write_fixture(GAME_DIR "/prod.keys", "test-key-fixture") != 0) {
        fputs("could not create key fixture\n", stderr);
        ps4_storage_shutdown();
        return 11;
    }
    if (ps4_storage_game_ready() != 1) {
        fputs("all three non-empty inputs should report ready\n", stderr);
        ps4_storage_shutdown();
        return 12;
    }
    if (write_fixture(GAME_DIR "/prod.keys", "") != 0 ||
        ps4_storage_game_ready() != 0) {
        fputs("empty required input must not report ready\n", stderr);
        ps4_storage_shutdown();
        return 13;
    }
    if (write_fixture(GAME_DIR "/prod.keys", "test-key-fixture") != 0) {
        ps4_storage_shutdown();
        return 14;
    }

    ps4_storage_log("storage-test-first-start");
    ps4_storage_shutdown();

    FILE *settings = fopen(SETTINGS_FILE, "w");
    if (!settings) {
        fputs("could not prepare settings preservation check\n", stderr);
        return 4;
    }
    if (fputs("custom-setting=preserve-me\n", settings) < 0) {
        fclose(settings);
        return 4;
    }
    if (fclose(settings) != 0) return 4;

    if (ps4_storage_init() != 0) {
        fputs("storage init failed on second launch\n", stderr);
        return 5;
    }
    if (!file_contains(SETTINGS_FILE, "custom-setting=preserve-me")) {
        fputs("existing settings were overwritten\n", stderr);
        ps4_storage_shutdown();
        return 6;
    }
    ps4_storage_log("storage-test-second-start");
    ps4_storage_shutdown();

    if (!file_contains(LOG_FILE, "storage-test-first-start") ||
        !file_contains(LOG_FILE, "storage-test-second-start")) {
        fputs("startup log was not appended correctly\n", stderr);
        return 7;
    }

    puts("PS4 storage tests passed: directories, defaults, preservation, append log and game-input detection");
    return 0;
}
