#include "oplage/authenticode.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wintrust.h>
#include <softpub.h>

oplage_authenticode_result oplage_authenticode_verify_file_utf8(
    const char *path_utf8,
    int32_t *trust_status,
    char *error_text,
    size_t error_capacity)
{
    wchar_t wide_path[OPLAGE_AUTHENTICODE_PATH_CAP];
    WINTRUST_FILE_INFO file_info;
    WINTRUST_DATA trust_data;
    GUID policy = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    LONG status;
    int converted;

    if (path_utf8 == NULL || path_utf8[0] == '\0' || trust_status == NULL) {
        if (error_text != NULL && error_capacity != 0u) {
            (void)snprintf(error_text, error_capacity, "%s", "A UTF-8 path and trust-status output are required.");
        }
        return OPLAGE_AUTHENTICODE_INVALID_ARGUMENT;
    }
    if (strlen(path_utf8) >= OPLAGE_AUTHENTICODE_PATH_CAP) {
        if (error_text != NULL && error_capacity != 0u) {
            (void)snprintf(error_text, error_capacity, "%s", "Path exceeds the bounded UTF-8 input size.");
        }
        return OPLAGE_AUTHENTICODE_INVALID_ARGUMENT;
    }
    converted = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path_utf8,
        -1, wide_path, (int)(sizeof(wide_path) / sizeof(wide_path[0])));
    if (converted <= 0) {
        if (error_text != NULL && error_capacity != 0u) {
            (void)snprintf(error_text, error_capacity, "%s", "Path is not valid UTF-8.");
        }
        return OPLAGE_AUTHENTICODE_INVALID_ARGUMENT;
    }

    ZeroMemory(&file_info, sizeof(file_info));
    file_info.cbStruct = (DWORD)sizeof(file_info);
    file_info.pcwszFilePath = wide_path;

    ZeroMemory(&trust_data, sizeof(trust_data));
    trust_data.cbStruct = (DWORD)sizeof(trust_data);
    trust_data.dwUIChoice = WTD_UI_NONE;
    trust_data.fdwRevocationChecks = WTD_REVOKE_NONE;
    trust_data.dwUnionChoice = WTD_CHOICE_FILE;
    trust_data.pFile = &file_info;
    trust_data.dwStateAction = WTD_STATEACTION_VERIFY;
    trust_data.dwProvFlags = WTD_CACHE_ONLY_URL_RETRIEVAL;

    status = WinVerifyTrust(NULL, &policy, &trust_data);
    trust_data.dwStateAction = WTD_STATEACTION_CLOSE;
    (void)WinVerifyTrust(NULL, &policy, &trust_data);
    *trust_status = (int32_t)status;

    if (status == ERROR_SUCCESS) {
        if (error_text != NULL && error_capacity != 0u) error_text[0] = '\0';
        return OPLAGE_AUTHENTICODE_OK;
    }
    if (error_text != NULL && error_capacity != 0u) {
        (void)snprintf(error_text, error_capacity,
            "Windows Authenticode trust policy rejected the file (HRESULT 0x%08lX). Revocation was not checked.",
            (unsigned long)(uint32_t)status);
    }
    return OPLAGE_AUTHENTICODE_NOT_TRUSTED;
}

#else

oplage_authenticode_result oplage_authenticode_verify_file_utf8(
    const char *path_utf8,
    int32_t *trust_status,
    char *error_text,
    size_t error_capacity)
{
    if (path_utf8 == NULL || path_utf8[0] == '\0' || trust_status == NULL) {
        if (error_text != NULL && error_capacity != 0u) {
            (void)snprintf(error_text, error_capacity, "%s", "A UTF-8 path and trust-status output are required.");
        }
        return OPLAGE_AUTHENTICODE_INVALID_ARGUMENT;
    }
    *trust_status = 0;
    if (error_text != NULL && error_capacity != 0u) {
        (void)snprintf(error_text, error_capacity, "%s", "Authenticode verification requires Windows WinTrust.");
    }
    return OPLAGE_AUTHENTICODE_PLATFORM_UNAVAILABLE;
}

#endif

const char *oplage_authenticode_result_name(oplage_authenticode_result result)
{
    switch (result) {
    case OPLAGE_AUTHENTICODE_OK: return "trusted";
    case OPLAGE_AUTHENTICODE_INVALID_ARGUMENT: return "invalid-argument";
    case OPLAGE_AUTHENTICODE_NOT_TRUSTED: return "not-trusted";
    case OPLAGE_AUTHENTICODE_PLATFORM_UNAVAILABLE: return "platform-unavailable";
    default: return "unknown";
    }
}
