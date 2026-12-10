#include "installer.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef PS4_STORAGE_ROOT
#define PS4_STORAGE_ROOT "/data/ps4lgp"
#endif

#define GAME_DIR PS4_STORAGE_ROOT "/game"
#define STAGING_PATH GAME_DIR "/.incoming.part"
#define INSTALLED_PATH GAME_DIR "/game-data.bin"
#define MAX_GAME_DATA_SIZE (16ULL * 1024ULL * 1024ULL * 1024ULL)

static int valid_file(const char *path) {
    struct stat info;
    if (stat(path, &info) != 0 || !S_ISREG(info.st_mode)) return 0;
    if (info.st_size <= 0 || (unsigned long long)info.st_size > MAX_GAME_DATA_SIZE)
        return 0;
    return 1;
}

static int destination_is_free(void) {
    struct stat info;
    if (lstat(INSTALLED_PATH, &info) == 0) return 0;
    return errno == ENOENT;
}

static int finish_install(ps4_installer_validate_fn validate) {
    if (!valid_file(STAGING_PATH) || !validate || validate(STAGING_PATH) != 0) {
        unlink(STAGING_PATH);
        return -1;
    }

    /* Never replace an existing installation without an explicit UI action. */
    if (!destination_is_free()) {
        unlink(STAGING_PATH);
        return -1;
    }

    if (rename(STAGING_PATH, INSTALLED_PATH) != 0) {
        unlink(STAGING_PATH);
        return -1;
    }
    return 0;
}

static int copy_to_staging(const char *source_path) {
    FILE *source;
    FILE *staging;
    unsigned char buffer[64 * 1024];
    size_t count;
    unsigned long long total = 0;

    if (!source_path || !source_path[0]) return -1;
    source = fopen(source_path, "rb");
    if (!source) return -1;
    staging = fopen(STAGING_PATH, "wb");
    if (!staging) {
        fclose(source);
        return -1;
    }

    while ((count = fread(buffer, 1, sizeof(buffer), source)) > 0) {
        total += (unsigned long long)count;
        if (total > MAX_GAME_DATA_SIZE ||
            fwrite(buffer, 1, count, staging) != count) {
            fclose(source);
            fclose(staging);
            unlink(STAGING_PATH);
            return -1;
        }
    }

    if (ferror(source) || fclose(source) != 0 || fclose(staging) != 0 || total == 0) {
        unlink(STAGING_PATH);
        return -1;
    }
    return 0;
}

int ps4_installer_install_file(const char *source_path,
                               ps4_installer_validate_fn validate) {
    if (!validate || !destination_is_free()) return -1;
    unlink(STAGING_PATH);
    if (copy_to_staging(source_path) != 0) return -1;
    return finish_install(validate);
}

int ps4_installer_install_url(const char *https_url,
                              ps4_installer_download_fn download,
                              ps4_installer_validate_fn validate) {
    if (!https_url || strncmp(https_url, "https://", 8) != 0 ||
        !download || !validate || !destination_is_free()) return -1;

    unlink(STAGING_PATH);
    if (download(https_url, STAGING_PATH) != 0) {
        unlink(STAGING_PATH);
        return -1;
    }
    return finish_install(validate);
}
