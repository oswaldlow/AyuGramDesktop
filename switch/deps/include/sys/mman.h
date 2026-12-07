// Horizon has no mmap of files. Qt and its third-party code only use it as a
// fast path and fall back to read() when it fails, so it always fails here.
#pragma once
#if defined(__has_include_next) && __has_include_next(<sys/mman.h>)
#  include_next <sys/mman.h>
#else
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

#define PROT_NONE   0x0
#define PROT_READ   0x1
#define PROT_WRITE  0x2
#define PROT_EXEC   0x4
#define MAP_SHARED  0x01
#define MAP_PRIVATE 0x02
#define MAP_FIXED   0x10
#define MAP_ANONYMOUS 0x20
#define MAP_ANON    MAP_ANONYMOUS
#define MAP_FAILED  ((void *)-1)
#define MS_ASYNC    1
#define MS_INVALIDATE 2
#define MS_SYNC     4
#define MADV_NORMAL 0
#define MADV_RANDOM 1
#define MADV_SEQUENTIAL 2
#define MADV_WILLNEED 3
#define MADV_DONTNEED 4

#ifdef __cplusplus
extern "C" {
#endif
static inline void *mmap(void *, size_t, int, int, int, off_t) { errno = ENOSYS; return MAP_FAILED; }
static inline int munmap(void *, size_t) { errno = ENOSYS; return -1; }
static inline int mprotect(void *, size_t, int) { errno = ENOSYS; return -1; }
static inline int msync(void *, size_t, int) { errno = ENOSYS; return -1; }
static inline int madvise(void *, size_t, int) { return 0; }
static inline int posix_madvise(void *, size_t, int) { return 0; }
static inline int mlock(const void *, size_t) { return 0; }
static inline int munlock(const void *, size_t) { return 0; }
#ifdef __cplusplus
}
#endif
#endif
