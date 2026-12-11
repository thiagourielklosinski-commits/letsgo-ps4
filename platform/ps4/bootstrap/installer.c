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
#define MAX_GAME_DATA_SIZE (16ULL * 1024ULL * 1024ULL * 1024ULL)

static const char *const staging_paths[3] = {
    GAME_DIR "/.base.nsp.part",
    GAME_DIR "/.update.nsp.part",
    GAME_DIR "/.prod.keys.part"
};
static const char *const destination_paths[3] = {
    GAME_DIR "/base.nsp",
    GAME_DIR "/update.nsp",
    GAME_DIR "/prod.keys"
};

static int valid_file(const char *path) {
    struct stat info;
    if (stat(path, &info) != 0 || !S_ISREG(info.st_mode)) return 0;
    if (info.st_size <= 0 ||
        (unsigned long long)info.st_size > MAX_GAME_DATA_SIZE) return 0;
    return 1;
}

static int destinations_are_free(void) {
    struct stat info;
    unsigned i;
    for (i = 0; i < 3; ++i) {
        if (lstat(destination_paths[i], &info) == 0 || errno != ENOENT)
            return 0;
    }
    return 1;
}

static void clear_staging(void) {
    unsigned i;
    for (i = 0; i < 3; ++i) unlink(staging_paths[i]);
}

static int copy_to_staging(const char *source_path, const char *staging_path) {
    FILE *source;
    FILE *staging;
    unsigned char buffer[64 * 1024];
    size_t count;
    unsigned long long total = 0;
    int failed = 0;

    if (!source_path || !source_path[0]) return -1;
    source = fopen(source_path, "rb");
    if (!source) return -1;
    staging = fopen(staging_path, "wb");
    if (!staging) {
        fclose(source);
        return -1;
    }

    while ((count = fread(buffer, 1, sizeof(buffer), source)) > 0) {
        total += (unsigned long long)count;
        if (total > MAX_GAME_DATA_SIZE ||
            fwrite(buffer, 1, count, staging) != count) {
            failed = 1;
            break;
        }
    }
    if (ferror(source)) failed = 1;
    if (fclose(source) != 0) failed = 1;
    if (fclose(staging) != 0) failed = 1;
    if (total == 0) failed = 1;
    if (failed) {
        unlink(staging_path);
        return -1;
    }
    return 0;
}

static int download_to_staging(const char *url,
                               ps4_installer_download_fn download,
                               const char *staging_path) {
    if (!url || strncmp(url, "https://", 8) != 0 || !download)
        return -1;
    if (download(url, staging_path) != 0) {
        unlink(staging_path);
        return -1;
    }
    return 0;
}

static int finish_install(ps4_installer_validate_fn validators[3]) {
    unsigned i;
    unsigned linked = 0;

    for (i = 0; i < 3; ++i) {
        if (!valid_file(staging_paths[i]) || !validators[i] ||
            validators[i](staging_paths[i]) != 0) {
            clear_staging();
            return -1;
        }
    }
    if (!destinations_are_free()) {
        clear_staging();
        return -1;
    }

    /*
     * Hard-linking each staged file creates its destination atomically and
     * fails rather than replacing an existing file. If any link fails, undo
     * only the links created by this attempt.
     */
    for (i = 0; i < 3; ++i) {
        if (link(staging_paths[i], destination_paths[i]) != 0) {
            while (linked > 0) unlink(destination_paths[--linked]);
            clear_staging();
            return -1;
        }
        ++linked;
    }

    clear_staging();
    return 0;
}

int ps4_installer_install_game_files(
    const char *base_source_path, const char *update_source_path,
    const char *keys_source_path,
    ps4_installer_validate_fn validate_base,
    ps4_installer_validate_fn validate_update,
    ps4_installer_validate_fn validate_keys) {
    const char *sources[3] = {
        base_source_path, update_source_path, keys_source_path
    };
    ps4_installer_validate_fn validators[3] = {
        validate_base, validate_update, validate_keys
    };
    unsigned i;

    if (!validate_base || !validate_update || !validate_keys ||
        !destinations_are_free()) return -1;

    clear_staging();
    for (i = 0; i < 3; ++i) {
        if (copy_to_staging(sources[i], staging_paths[i]) != 0) {
            clear_staging();
            return -1;
        }
    }
    return finish_install(validators);
}

int ps4_installer_download_game_files(
    const char *base_https_url, const char *update_https_url,
    const char *keys_https_url, ps4_installer_download_fn download,
    ps4_installer_validate_fn validate_base,
    ps4_installer_validate_fn validate_update,
    ps4_installer_validate_fn validate_keys) {
    const char *urls[3] = {
        base_https_url, update_https_url, keys_https_url
    };
    ps4_installer_validate_fn validators[3] = {
        validate_base, validate_update, validate_keys
    };
    unsigned i;

    if (!download || !validate_base || !validate_update || !validate_keys ||
        !destinations_are_free()) return -1;

    clear_staging();
    for (i = 0; i < 3; ++i) {
        if (download_to_staging(urls[i], download, staging_paths[i]) != 0) {
            clear_staging();
            return -1;
        }
    }
    return finish_install(validators);
}
