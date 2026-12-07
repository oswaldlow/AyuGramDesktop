// Resource limits for Horizon: newlib's <sys/resource.h> has getrusage()
// only. There are no limits to read or raise; callers get ENOSYS.
#pragma once
#if defined(__has_include_next) && __has_include_next(<sys/resource.h>)
#  include_next <sys/resource.h>
#endif
#include <errno.h>

#ifndef RLIMIT_NOFILE
#define RLIMIT_CORE 4
#define RLIMIT_NOFILE 8
#define RLIM_INFINITY ((rlim_t)-1)
typedef unsigned long long rlim_t;
struct rlimit {
    rlim_t rlim_cur;
    rlim_t rlim_max;
};
#ifdef __cplusplus
extern "C" {
#endif
static inline int getrlimit(int resource, struct rlimit *rlim)
{
    (void)resource;
    (void)rlim;
    errno = ENOSYS;
    return -1;
}
static inline int setrlimit(int resource, const struct rlimit *rlim)
{
    (void)resource;
    (void)rlim;
    errno = ENOSYS;
    return -1;
}
#ifdef __cplusplus
}
#endif
#endif
