/* VADER desktop: what the engine's POSIX calls need on Windows (mingw-w64). Force-included for the engine sources
 * (src/*.c) only, so src/ itself stays the same file as in the Force build. */
#pragma once
#ifdef _WIN32
/* every system header the engine uses comes first (their include guards then keep the macros below out of their own
 * declarations of access, mkdir, ...) */
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include <winsock2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <direct.h>
#include <io.h>
#include <unistd.h>
#include <dirent.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <windows.h>
#ifndef W_OK
#define W_OK 2
#endif
#ifndef R_OK
#define R_OK 4
#endif
#ifndef F_OK
#define F_OK 0
#endif
/* 0.11.1: every path here is UTF-8, so a file or folder may have any letters in its name, and any length (Windows' own calls
 * stop at 260 characters and at the letters of its code page) */
static inline wchar_t *vw_wide(const char *p) {
    UINT cp = CP_UTF8;
    int n = MultiByteToWideChar(cp, MB_ERR_INVALID_CHARS, p, -1, NULL, 0);
    if (n <= 0) { cp = CP_ACP; n = MultiByteToWideChar(cp, 0, p, -1, NULL, 0); }   /* a path from an old save */
    if (n <= 0) return NULL;
    wchar_t *w = (wchar_t *)malloc(sizeof(wchar_t) * (size_t)(n + 8));
    if (!w) return NULL;
    int o = 0;
    if (n > 240 && p[0] && p[1] == ':') { memcpy(w, L"\\\\?\\", 4 * sizeof(wchar_t)); o = 4; }
    MultiByteToWideChar(cp, cp == CP_UTF8 ? MB_ERR_INVALID_CHARS : 0, p, -1, w + o, n);
    for (wchar_t *c = w + o; *c; c++) if (*c == L'/') *c = L'\\';
    return w;
}
static inline FILE *vw_fopen(const char *p, const char *m) {
    wchar_t *w = vw_wide(p), wm[8];
    int i = 0;
    for (; m[i] && i < 7; i++) wm[i] = (wchar_t)m[i];
    wm[i] = 0;
    FILE *f = w ? _wfopen(w, wm) : NULL;
    free(w);
    return f;
}
static inline int vw_stat(const char *p, struct stat *st) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    wchar_t *w = vw_wide(p);
    int ok = w && GetFileAttributesExW(w, GetFileExInfoStandard, &d);
    free(w);
    if (!ok) return -1;
    memset(st, 0, sizeof *st);
    st->st_mode = d.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT && d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ? 0   /* a link is not followed */
                : d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ? S_IFDIR | 0777 : S_IFREG | 0666;
    st->st_size = (long)d.nFileSizeLow;
    return 0;
}
static inline int vw_access(const char *p, int m) { wchar_t *w = vw_wide(p); int r = w ? _waccess(w, m) : -1; free(w); return r; }
static inline int vw_mkdir(const char *p) { wchar_t *w = vw_wide(p); int r = w ? _wmkdir(w) : -1; free(w); return r; }
static inline int vw_unlink(const char *p) { wchar_t *w = vw_wide(p); int r = w ? _wunlink(w) : -1; free(w); return r; }
static inline int vw_rename(const char *a, const char *b) {
    wchar_t *x = vw_wide(a), *y = vw_wide(b);
    int r = x && y && MoveFileExW(x, y, MOVEFILE_REPLACE_EXISTING) ? 0 : -1;
    free(x); free(y);
    return r;
}
struct vw_dirent { char d_name[800]; };
typedef struct { HANDLE h; WIN32_FIND_DATAW d; int first; struct vw_dirent e; } vw_dir;
static inline vw_dir *vw_opendir(const char *p) {
    size_t n = strlen(p);
    char *q = (char *)malloc(n + 3);
    if (!q) return NULL;
    memcpy(q, p, n);
    memcpy(q + n, "/*", 3);
    wchar_t *w = vw_wide(q);
    free(q);
    vw_dir *d = (vw_dir *)calloc(1, sizeof *d);
    if (d) d->h = w ? FindFirstFileW(w, &d->d) : INVALID_HANDLE_VALUE;
    free(w);
    if (d && d->h == INVALID_HANDLE_VALUE) { free(d); d = NULL; }
    if (d) d->first = 1;
    return d;
}
static inline struct vw_dirent *vw_readdir(vw_dir *d) {
    if (!d->first && !FindNextFileW(d->h, &d->d)) return NULL;
    d->first = 0;
    if (WideCharToMultiByte(CP_UTF8, 0, d->d.cFileName, -1, d->e.d_name, sizeof d->e.d_name, NULL, NULL) <= 0) d->e.d_name[0] = '.', d->e.d_name[1] = 0;
    return &d->e;
}
static inline int vw_closedir(vw_dir *d) { FindClose(d->h); free(d); return 0; }
#define fopen vw_fopen
#define lstat(p, st) vw_stat((p), (st))
#define stat(p, st) vw_stat((p), (st))
#define access(p, m) vw_access((p), (m))
#define mkdir(p, mode) vw_mkdir(p)
#define unlink(p) vw_unlink(p)
#define rename(a, b) vw_rename((a), (b))
#define dirent vw_dirent
#define DIR vw_dir
#define opendir vw_opendir
#define readdir vw_readdir
#define closedir vw_closedir
#define usleep(us) Sleep((DWORD)(((us) + 999) / 1000))
#ifndef S_ISLNK
#define S_ISLNK(m) 0
#endif
#endif
