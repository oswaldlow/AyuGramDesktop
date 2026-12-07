// Scatter/gather I/O for Horizon, which has no <sys/uio.h>: readv() and
// writev() done as a loop of read() and write().
#pragma once
#if defined(__has_include_next) && __has_include_next(<sys/uio.h>)
#  include_next <sys/uio.h>
#else
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>

#if defined(__has_include) && __has_include(<sys/_iovec.h>)
#  include <sys/_iovec.h>
#else
struct iovec {
    void *iov_base;
    size_t iov_len;
};
#endif

#ifndef IOV_MAX
#define IOV_MAX 1024
#endif

#ifdef __cplusplus
extern "C" {
#endif
static inline ssize_t readv(int fd, const struct iovec *iov, int count)
{
    ssize_t total = 0;
    for (int i = 0; i < count; ++i) {
        ssize_t n = read(fd, iov[i].iov_base, iov[i].iov_len);
        if (n < 0)
            return total ? total : n;
        total += n;
        if ((size_t)n < iov[i].iov_len)
            break;
    }
    return total;
}
static inline ssize_t writev(int fd, const struct iovec *iov, int count)
{
    ssize_t total = 0;
    for (int i = 0; i < count; ++i) {
        ssize_t n = write(fd, iov[i].iov_base, iov[i].iov_len);
        if (n < 0)
            return total ? total : n;
        total += n;
        if ((size_t)n < iov[i].iov_len)
            break;
    }
    return total;
}
#ifdef __cplusplus
}
#endif
#endif
