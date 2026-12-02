/* ANSI Win32 entry points for the Chicago bootstrap profile. */
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <io.h>
#include <stdbool.h>
#include <string.h>
#include <wchar.h>
#include "win32/chicago.h"

#undef MultiByteToWideChar
#undef WideCharToMultiByte

static int
conversion_error(DWORD error)
{
    SetLastError(error);
    return 0;
}

int
rb_chicago_mbtowide(UINT page, DWORD flags, const char *in, int size,
                     WCHAR *out, int capacity)
{
    if (page != CP_UTF8)
        return MultiByteToWideChar(page, flags, in, size, out, capacity);
    if (!in || !size || capacity < 0 || (capacity && !out))
        return conversion_error(ERROR_INVALID_PARAMETER);
    if (flags & ~MB_ERR_INVALID_CHARS)
        return conversion_error(ERROR_INVALID_FLAGS);
    size_t length = size < 0 ? strlen(in) + 1 : (size_t)size;
    size_t written = 0;

    for (size_t i = 0; i < length;) {
        unsigned value = (unsigned char)in[i++];
        if (value >= 0x80) {
            unsigned count;
            unsigned minimum;
            if (value >= 0xc2 && value <= 0xdf) {
                count = 1; minimum = 0x80; value &= 0x1f;
            }
            else if (value >= 0xe0 && value <= 0xef) {
                count = 2; minimum = 0x800; value &= 0xf;
            }
            else if (value >= 0xf0 && value <= 0xf4) {
                count = 3; minimum = 0x10000; value &= 7;
            }
            else return conversion_error(ERROR_NO_UNICODE_TRANSLATION);
            if (length - i < count) return conversion_error(ERROR_NO_UNICODE_TRANSLATION);
            for (; count; --count) {
                unsigned byte = (unsigned char)in[i++];
                if (byte < 0x80 || byte > 0xbf)
                    return conversion_error(ERROR_NO_UNICODE_TRANSLATION);
                value = (value << 6) | (byte & 63);
            }
            if (value < minimum || value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff))
                return conversion_error(ERROR_NO_UNICODE_TRANSLATION);
        }
        bool pair = value > 0xffff;
        if (capacity && written + 1 + pair > (size_t)capacity)
            return conversion_error(ERROR_INSUFFICIENT_BUFFER);
        if (pair) {
            value -= 0x10000;
            if (capacity) out[written] = 0xd800 + (value >> 10);
            ++written;
            value = 0xdc00 + (value & 1023);
        }
        if (capacity) out[written] = value;
        ++written;
    }
    return written;
}

int
rb_chicago_widetomb(UINT page, DWORD flags, const WCHAR *in, int size,
                     char *out, int capacity, const char *def, BOOL *replaced)
{
    if (page != CP_UTF8)
        return WideCharToMultiByte(page, flags, in, size, out, capacity, def, replaced);
    if (!in || !size || capacity < 0 || (capacity && !out) || def || replaced)
        return conversion_error(ERROR_INVALID_PARAMETER);
    if (flags & ~WC_ERR_INVALID_CHARS)
        return conversion_error(ERROR_INVALID_FLAGS);

    size_t length = size < 0 ? wcslen(in) + 1 : (size_t)size;
    size_t written = 0;
    for (size_t i = 0; i < length; ++i) {
        unsigned value = in[i];
        if (value >= 0xd800 && value <= 0xdfff) {
            if (value > 0xdbff || ++i == length || in[i] < 0xdc00 || in[i] > 0xdfff)
                return conversion_error(ERROR_NO_UNICODE_TRANSLATION);
            value = 0x10000 + ((value - 0xd800) << 10) + (in[i] - 0xdc00);
        }
        const unsigned count = value < 0x80 ? 1 : value < 0x800 ? 2 : value < 0x10000 ? 3 : 4;
        if (written > INT_MAX - count)
            return conversion_error(ERROR_INSUFFICIENT_BUFFER);
        if (capacity && written + count > (size_t)capacity)
            return conversion_error(ERROR_INSUFFICIENT_BUFFER);
        if (capacity) {
            static const unsigned prefix[] = {0, 0, 0xc0, 0xe0, 0xf0};
            for (unsigned byte = count; byte > 1; --byte) {
                out[written + byte - 1] = 0x80 | (value & 63);
                value >>= 6;
            }
            out[written] = prefix[count] | value;
        }
        written += count;
    }
    return written;
}

char *
rb_chicago_path_to_ansi(const WCHAR *input)
{
    BOOL replaced = FALSE;
    if (!input) return NULL;
    int length = WideCharToMultiByte(CP_ACP, 0, input, -1, NULL, 0, NULL, NULL);
    if (!length) return NULL;
    char *path = malloc(length);
    if (!path) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    if (WideCharToMultiByte(CP_ACP, 0, input, -1,
                            path, length, NULL, &replaced) && !replaced) {
        int units = MultiByteToWideChar(CP_ACP, 0, path, -1, NULL, 0);
        if (units > 0 && (size_t)units == wcslen(input) + 1) {
            WCHAR *roundtrip = malloc(units * sizeof(WCHAR));
            if (!roundtrip) {
                free(path);
                SetLastError(ERROR_NOT_ENOUGH_MEMORY);
                return NULL;
            }
            bool exact = MultiByteToWideChar(CP_ACP, 0, path, -1, roundtrip, units) &&
                         !wcscmp(roundtrip, input);
            free(roundtrip);
            if (exact) return path;
        }
    }
    free(path);
    SetLastError(ERROR_NO_UNICODE_TRANSLATION);
    return NULL;
}

static DWORD
convert_result(const char *input, WCHAR *output, DWORD size)
{
    int count = MultiByteToWideChar(CP_ACP, 0, input, -1, NULL, 0);
    if (!count || size < (DWORD)count) return count;
    if (!MultiByteToWideChar(CP_ACP, 0, input, -1, output, count)) return 0;
    return count - 1;
}

HANDLE
rb_chicago_create_file(const WCHAR *name, DWORD access, DWORD share,
                       LPSECURITY_ATTRIBUTES sec, DWORD create, DWORD flags,
                       HANDLE template)
{
    char *path = rb_chicago_path_to_ansi(name);
    if (!path) return INVALID_HANDLE_VALUE;
    HANDLE h = CreateFileA(path, access, share & ~FILE_SHARE_DELETE, sec, create,
                           flags & ~(FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS),
                           template);
    DWORD error = GetLastError();
    free(path);
    SetLastError(error);
    return h;
}

static BOOL
find_data(const WIN32_FIND_DATAA *data, WIN32_FIND_DATAW *out)
{
    memset(out, 0, sizeof(*out));
    out->dwFileAttributes = data->dwFileAttributes;
    out->ftCreationTime = data->ftCreationTime;
    out->ftLastAccessTime = data->ftLastAccessTime;
    out->ftLastWriteTime = data->ftLastWriteTime;
    out->nFileSizeHigh = data->nFileSizeHigh;
    out->nFileSizeLow = data->nFileSizeLow;
    return MultiByteToWideChar(CP_ACP, 0, data->cFileName, -1, out->cFileName, MAX_PATH) &&
           MultiByteToWideChar(CP_ACP, 0, data->cAlternateFileName, -1,
                               out->cAlternateFileName, 14);
}

HANDLE
rb_chicago_find_first(const WCHAR *name, WIN32_FIND_DATAW *out)
{
    WIN32_FIND_DATAA data;
    char *path = rb_chicago_path_to_ansi(name);
    if (!path) return INVALID_HANDLE_VALUE;
    HANDLE h = FindFirstFileA(path, &data);
    DWORD error = GetLastError();
    free(path);
    if (h == INVALID_HANDLE_VALUE) {
        SetLastError(error);
        return h;
    }
    if (!find_data(&data, out)) {
        error = GetLastError();
        FindClose(h);
        SetLastError(error);
        return INVALID_HANDLE_VALUE;
    }
    return h;
}

BOOL
rb_chicago_find_next(HANDLE h, WIN32_FIND_DATAW *out)
{
    WIN32_FIND_DATAA data;
    return FindNextFileA(h, &data) && find_data(&data, out);
}

DWORD
rb_chicago_file_attributes(const WCHAR *name)
{
    char *path = rb_chicago_path_to_ansi(name);
    if (!path) return INVALID_FILE_ATTRIBUTES;
    DWORD result = GetFileAttributesA(path);
    DWORD error = GetLastError();
    free(path);
    SetLastError(error);
    return result;
}

BOOL
rb_chicago_file_attributes_ex(const WCHAR *name, GET_FILEEX_INFO_LEVELS level, void *data)
{
    WIN32_FIND_DATAW found;
    WIN32_FILE_ATTRIBUTE_DATA *out = data;
    if (level != GetFileExInfoStandard) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    HANDLE h = rb_chicago_find_first(name, &found);
    if (h == INVALID_HANDLE_VALUE) return FALSE;
    FindClose(h);
    out->dwFileAttributes = found.dwFileAttributes;
    out->ftCreationTime = found.ftCreationTime;
    out->ftLastAccessTime = found.ftLastAccessTime;
    out->ftLastWriteTime = found.ftLastWriteTime;
    out->nFileSizeHigh = found.nFileSizeHigh;
    out->nFileSizeLow = found.nFileSizeLow;
    return TRUE;
}

#define PATH_RESULT(type, name, failure, action) \
    char *path = rb_chicago_path_to_ansi(name); \
    if (name && !path) return failure; \
    type result = (action); \
    DWORD error = GetLastError(); \
    free(path); \
    SetLastError(error); \
    return result

BOOL rb_chicago_set_file_attributes(const WCHAR *name, DWORD flags)
{
    PATH_RESULT(BOOL, name, FALSE, SetFileAttributesA(path, flags));
}

BOOL rb_chicago_create_directory(const WCHAR *name, LPSECURITY_ATTRIBUTES sec)
{
    PATH_RESULT(BOOL, name, FALSE, CreateDirectoryA(path, sec));
}

BOOL rb_chicago_remove_directory(const WCHAR *name)
{
    PATH_RESULT(BOOL, name, FALSE, RemoveDirectoryA(path));
}

BOOL rb_chicago_delete_file(const WCHAR *name)
{
    PATH_RESULT(BOOL, name, FALSE, DeleteFileA(path));
}

BOOL rb_chicago_set_current_directory(const WCHAR *name)
{
    PATH_RESULT(BOOL, name, FALSE, SetCurrentDirectoryA(path));
}

UINT rb_chicago_drive_type(const WCHAR *name)
{
    PATH_RESULT(UINT, name, DRIVE_UNKNOWN, GetDriveTypeA(path));
}

HMODULE rb_chicago_load_library(const WCHAR *name)
{
    PATH_RESULT(HMODULE, name, NULL, LoadLibraryA(path));
}
#undef PATH_RESULT

BOOL
rb_chicago_move_file(const WCHAR *from, const WCHAR *to, DWORD flags)
{
    char *source = rb_chicago_path_to_ansi(from);
    if (!source) return FALSE;
    char *destination = rb_chicago_path_to_ansi(to);
    BOOL result = FALSE;
    if (destination) {
        if (flags & ~(MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED))
            SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
        else
            result = MoveFileA(source, destination);
    }
    DWORD error = GetLastError();
    free(destination);
    free(source);
    SetLastError(error);
    return result;
}

DWORD
rb_chicago_full_path(const WCHAR *name, DWORD size, WCHAR *out, WCHAR **file)
{
    char buffer[MAX_PATH];
    char *part = NULL;
    char *path = rb_chicago_path_to_ansi(name);
    if (!path) return 0;
    DWORD length = GetFullPathNameA(path, MAX_PATH, buffer, &part);
    DWORD error = GetLastError();
    free(path);
    if (!length) { SetLastError(error); return 0; }
    if (length >= MAX_PATH) { SetLastError(ERROR_FILENAME_EXCED_RANGE); return 0; }
    DWORD result = convert_result(buffer, out, size);
    if (file && result && result < size) {
        *file = NULL;
        if (part == buffer) *file = out;
        else if (part) {
            int prefix = MultiByteToWideChar(CP_ACP, 0, buffer, part - buffer, NULL, 0);
            if (prefix) *file = out + prefix;
        }
    }
    return result;
}

#define WIDE_RESULT(call) \
    char buffer[MAX_PATH]; \
    DWORD length = (call); \
    if (!length) return 0; \
    if (length >= MAX_PATH) { SetLastError(ERROR_FILENAME_EXCED_RANGE); return 0; } \
    return convert_result(buffer, out, size)

DWORD rb_chicago_current_directory(DWORD size, WCHAR *out)
{
    WIDE_RESULT(GetCurrentDirectoryA(MAX_PATH, buffer));
}

DWORD rb_chicago_module_filename(HMODULE module, WCHAR *out, DWORD size)
{
    WIDE_RESULT(GetModuleFileNameA(module, buffer, MAX_PATH));
}

DWORD rb_chicago_temp_path(DWORD size, WCHAR *out)
{
    WIDE_RESULT(GetTempPathA(MAX_PATH, buffer));
}

UINT rb_chicago_windows_directory(WCHAR *out, UINT size)
{
    WIDE_RESULT(GetWindowsDirectoryA(buffer, MAX_PATH));
}
#undef WIDE_RESULT

BOOL
rb_chicago_get_username(WCHAR *out, DWORD *size)
{
    char buffer[257];
    DWORD length = sizeof(buffer);
    if (!GetUserNameA(buffer, &length)) return FALSE;
    DWORD result = convert_result(buffer, out, *size);
    if (!result || result >= *size) {
        *size = result;
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return FALSE;
    }
    *size = result + 1;
    return TRUE;
}

DWORD
rb_chicago_getenv(const WCHAR *name, WCHAR *out, DWORD size)
{
    char *key = rb_chicago_path_to_ansi(name);
    if (!key) return 0;
    DWORD result = 0;
    DWORD count = GetEnvironmentVariableA(key, NULL, 0);
    if (count) {
        char *value = malloc(count);
        if (value) {
            DWORD length = GetEnvironmentVariableA(key, value, count);
            if (length && length < count) result = convert_result(value, out, size);
            else if (length >= count) SetLastError(ERROR_INSUFFICIENT_BUFFER);
            free(value);
        }
        else SetLastError(ERROR_NOT_ENOUGH_MEMORY);
    }
    DWORD error = GetLastError();
    free(key);
    SetLastError(error);
    return result;
}

BOOL
rb_chicago_setenv(const WCHAR *name, const WCHAR *value)
{
    char *key = rb_chicago_path_to_ansi(name);
    if (!key) return FALSE;
    char *text = rb_chicago_path_to_ansi(value);
    BOOL result = (!value || text) && SetEnvironmentVariableA(key, text);
    DWORD error = GetLastError();
    free(text);
    free(key);
    SetLastError(error);
    return result;
}

int
rb_chicago_wputenv(const WCHAR *name, const WCHAR *value)
{
    char *key = rb_chicago_path_to_ansi(name);
    char *text = rb_chicago_path_to_ansi(value);
    int error = EINVAL;
    if (key && text) {
        size_t key_length = strlen(key), value_length = strlen(text);
        char *entry = malloc(key_length + value_length + 2);
        if (!entry) error = ENOMEM;
        else {
            memcpy(entry, key, key_length);
            entry[key_length] = '=';
            memcpy(entry + key_length + 1, text, value_length + 1);
            error = _putenv(entry) ? errno : 0;
            free(entry);
        }
    }
    free(text);
    free(key);
    return error;
}

WCHAR *
rb_chicago_environment(void)
{
    char *env = GetEnvironmentStringsA();
    if (!env) return NULL;
    size_t length = 1;
    for (const char *p = env; *p; p += strlen(p) + 1) length += strlen(p) + 1;
    if (length == 1) ++length;
    int count = MultiByteToWideChar(CP_ACP, 0, env, length, NULL, 0);
    WCHAR *result = count ? malloc(count * sizeof(WCHAR)) : NULL;
    if (result && !MultiByteToWideChar(CP_ACP, 0, env, length, result, count)) {
        free(result);
        result = NULL;
    }
    FreeEnvironmentStringsA(env);
    return result;
}

BOOL rb_chicago_free_environment(WCHAR *env)
{
    free(env);
    return TRUE;
}

int
rb_chicago_wfreopen(FILE **out, const WCHAR *name, const WCHAR *mode, FILE *file)
{
    char *path = rb_chicago_path_to_ansi(name);
    char *amode = rb_chicago_path_to_ansi(mode);
    *out = path && amode ? freopen(path, amode, file) : NULL;
    int error = *out ? 0 : path && amode ? errno : EINVAL;
    free(amode);
    free(path);
    return error;
}

int
rb_chicago_ftruncate(int fd, long long length)
{
    if (length < 0 || length > LONG_MAX) {
        errno = length < 0 ? EINVAL : EFBIG;
        return -1;
    }
    return _chsize(fd, length);
}
