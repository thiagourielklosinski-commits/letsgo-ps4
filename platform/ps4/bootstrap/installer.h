#ifndef LETSGO_PS4_INSTALLER_H
#define LETSGO_PS4_INSTALLER_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Each validator must identify the expected user-owned file type and verify
 * it against a trusted format/manifest before returning 0. All three
 * validators are mandatory; file presence/size alone is never validation.
 */
typedef int (*ps4_installer_validate_fn)(const char *staged_path);

/*
 * URL downloader adapter: fetch only the supplied HTTPS URL and write the
 * response body to output_path. It must follow safe redirects, reject HTML,
 * enforce TLS certificate validation, and report failure for incomplete data.
 */
typedef int (*ps4_installer_download_fn)(const char *https_url,
                                         const char *output_path);

/*
 * Installs the three inputs expected by the runtime as one set:
 *   game/base.nsp, game/update.nsp and game/prod.keys.
 * Existing destinations are never overwritten. All validators are required.
 */
int ps4_installer_install_game_files(
    const char *base_source_path, const char *update_source_path,
    const char *keys_source_path,
    ps4_installer_validate_fn validate_base,
    ps4_installer_validate_fn validate_update,
    ps4_installer_validate_fn validate_keys);

int ps4_installer_download_game_files(
    const char *base_https_url, const char *update_https_url,
    const char *keys_https_url, ps4_installer_download_fn download,
    ps4_installer_validate_fn validate_base,
    ps4_installer_validate_fn validate_update,
    ps4_installer_validate_fn validate_keys);

#ifdef __cplusplus
}
#endif
#endif
