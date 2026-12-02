#ifndef RUBY_WIN32_CHICAGO_H
#define RUBY_WIN32_CHICAGO_H

#ifdef RUBY_CHICAGO_BOOTSTRAP
#include <windows.h>
#include <stdio.h>

int rb_chicago_mbtowide(UINT, DWORD, const char *, int, WCHAR *, int);
int rb_chicago_widetomb(UINT, DWORD, const WCHAR *, int, char *, int, const char *, BOOL *);
void rb_chicago_thread_env_cleanup(void);

char *rb_chicago_path_to_ansi(const WCHAR *);
int rb_chicago_wputenv(const WCHAR *, const WCHAR *);
BOOL rb_chicago_setenv(const WCHAR *, const WCHAR *);
DWORD rb_chicago_getenv(const WCHAR *, WCHAR *, DWORD);
WCHAR *rb_chicago_environment(void);
BOOL rb_chicago_free_environment(WCHAR *);
HANDLE rb_chicago_create_file(const WCHAR *, DWORD, DWORD, LPSECURITY_ATTRIBUTES,
                              DWORD, DWORD, HANDLE);
HANDLE rb_chicago_find_first(const WCHAR *, WIN32_FIND_DATAW *);
BOOL rb_chicago_find_next(HANDLE, WIN32_FIND_DATAW *);
DWORD rb_chicago_file_attributes(const WCHAR *);
BOOL rb_chicago_file_attributes_ex(const WCHAR *, GET_FILEEX_INFO_LEVELS, void *);
BOOL rb_chicago_set_file_attributes(const WCHAR *, DWORD);
DWORD rb_chicago_full_path(const WCHAR *, DWORD, WCHAR *, WCHAR **);
DWORD rb_chicago_current_directory(DWORD, WCHAR *);
BOOL rb_chicago_set_current_directory(const WCHAR *);
DWORD rb_chicago_module_filename(HMODULE, WCHAR *, DWORD);
HMODULE rb_chicago_load_library(const WCHAR *);
UINT rb_chicago_drive_type(const WCHAR *);
DWORD rb_chicago_temp_path(DWORD, WCHAR *);
UINT rb_chicago_windows_directory(WCHAR *, UINT);
BOOL rb_chicago_create_directory(const WCHAR *, LPSECURITY_ATTRIBUTES);
BOOL rb_chicago_remove_directory(const WCHAR *);
BOOL rb_chicago_delete_file(const WCHAR *);
BOOL rb_chicago_move_file(const WCHAR *, const WCHAR *, DWORD);
BOOL rb_chicago_get_username(WCHAR *, DWORD *);
int rb_chicago_wfreopen(FILE **, const WCHAR *, const WCHAR *, FILE *);
int rb_chicago_ftruncate(int, long long);

static inline WCHAR *rb_chicago_next_char(const WCHAR *p)
{
    if (!*p) return (WCHAR *)p;
    return (WCHAR *)(p + ((*p >= 0xd800 && *p <= 0xdbff && p[1] >= 0xdc00 && p[1] <= 0xdfff) ? 2 : 1));
}

static inline WCHAR *rb_chicago_prev_char(const WCHAR *start, const WCHAR *p)
{
    if (p <= start) return (WCHAR *)start;
    --p;
    if (p > start && *p >= 0xdc00 && *p <= 0xdfff && p[-1] >= 0xd800 && p[-1] <= 0xdbff) --p;
    return (WCHAR *)p;
}

#define CharNextW rb_chicago_next_char
#define CharPrevW rb_chicago_prev_char
#define MultiByteToWideChar rb_chicago_mbtowide
#define WideCharToMultiByte rb_chicago_widetomb
#define CreateFileW rb_chicago_create_file
#define FindFirstFileW rb_chicago_find_first
#define FindNextFileW rb_chicago_find_next
#define GetFileAttributesW rb_chicago_file_attributes
#define GetFileAttributesExW rb_chicago_file_attributes_ex
#define SetFileAttributesW rb_chicago_set_file_attributes
#define GetFullPathNameW rb_chicago_full_path
#define GetCurrentDirectoryW rb_chicago_current_directory
#define SetCurrentDirectoryW rb_chicago_set_current_directory
#define GetModuleFileNameW rb_chicago_module_filename
#define LoadLibraryW rb_chicago_load_library
#define GetDriveTypeW rb_chicago_drive_type
#define GetTempPathW rb_chicago_temp_path
#define GetSystemWindowsDirectoryW rb_chicago_windows_directory
#define CreateDirectoryW rb_chicago_create_directory
#define RemoveDirectoryW rb_chicago_remove_directory
#define DeleteFileW rb_chicago_delete_file
#define MoveFileExW rb_chicago_move_file
#define GetEnvironmentVariableW rb_chicago_getenv
#define SetEnvironmentVariableW rb_chicago_setenv
#define GetEnvironmentStringsW rb_chicago_environment
#define FreeEnvironmentStringsW rb_chicago_free_environment
#define GetUserNameW rb_chicago_get_username
#define _wputenv_s rb_chicago_wputenv
#define _wfreopen_s rb_chicago_wfreopen
#endif
#endif
