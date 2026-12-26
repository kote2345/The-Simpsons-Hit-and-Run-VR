#pragma once
#include "modstrings.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <chrono>
FILE* ModReport();
#ifdef _WIN32
#define NAME_MAX 255
#endif
#ifdef _WIN32
#include <io.h>
#include <direct.h>
#include <mutex>
#define PATH_MAX 4096
#define __thread thread_local
#define O_CLOEXEC (_O_NOINHERIT | _O_BINARY)
#define mkdir(path,mode) _mkdir(path)
#define stat _stat64
#define fstat _fstat64
#define S_ISREG(mode) (((mode) & _S_IFMT) == _S_IFREG)
#define S_ISDIR(mode) (((mode) & _S_IFMT) == _S_IFDIR)
using ssize_t = intptr_t;
using pthread_once_t = std::once_flag;
using pthread_mutex_t = std::mutex;
#define PTHREAD_ONCE_INIT {}
#define PTHREAD_MUTEX_INITIALIZER {}
#define pthread_once(p,fn) std::call_once(*(p),fn)
#define pthread_mutex_lock(p) (p)->lock()
#define pthread_mutex_unlock(p) (p)->unlock()
struct dirent { char d_name[260]; };
struct DIR
{
    intptr_t handle;
    struct __finddata64_t data;
    bool first;
    dirent entry;
};
inline DIR* opendir(const char* path)
{
    char pattern[PATH_MAX];
    snprintf(pattern, sizeof(pattern), "%s/*", path);
    DIR* d = (DIR*)calloc(1, sizeof(DIR));
    if (!d) return nullptr;
    d->handle = _findfirst64(pattern, &d->data);
    if (d->handle == -1) { free(d); return nullptr; }
    d->first = true;
    return d;
}
inline dirent* readdir(DIR* d)
{
    if (!d->first && _findnext64(d->handle, &d->data)) return nullptr;
    d->first = false;
    snprintf(d->entry.d_name, sizeof(d->entry.d_name), "%s", d->data.name);
    return &d->entry;
}
inline void closedir(DIR* d) { _findclose(d->handle); free(d); }
inline ssize_t pread(int fd, void* output, size_t size, int64_t offset)
{
    static std::mutex lock;
    std::lock_guard<std::mutex> guard(lock);
    if (_lseeki64(fd, offset, SEEK_SET) < 0) return -1;
    return _read(fd, output, unsigned(size));
}
#else
#include <dirent.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/mman.h>
#endif
