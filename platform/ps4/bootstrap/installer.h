#ifndef LETSGO_PS4_INSTALLER_H
#define LETSGO_PS4_INSTALLER_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The validator must identify a supported, user-owned game dump and verify
 * it against a trusted format/manifest before returning 0. No permissive
 * "file exists" validator should be used in production.
 */
typedef int (*ps4_installer_validate_fn)(const char *staged_path);

/*
 * URL downloader adapter: fetch only the supplied HTTPS URL and write the
 * response body to output_path. It must follow safe redirects, reject HTML,
 * enforce TLS certificate validation, and report failure for incomplete data.
 */
typedef int (*ps4_installer_download_fn)(const char *https_url,
                                         const char *output_path);

int ps4_installer_install_file(const char *source_path,
                               ps4_installer_validate_fn validate);
int ps4_installer_install_url(const char *https_url,
                              ps4_installer_download_fn download,
                              ps4_installer_validate_fn validate);

#ifdef __cplusplus
}
#endif
#endif
