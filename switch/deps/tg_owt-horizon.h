/* Included first in every tg_owt (WebRTC) source on the Nintendo Switch:
 * what newlib and libnx lack, kept to what WebRTC uses. */
#pragma once

#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

/* newlib's <limits.h> hides these in strict C++ modes. */
#ifndef LLONG_MAX
#define LLONG_MAX __LONG_LONG_MAX__
#endif
#ifndef LLONG_MIN
#define LLONG_MIN (-LLONG_MAX - 1LL)
#endif
#ifndef ULLONG_MAX
#define ULLONG_MAX (LLONG_MAX * 2ULL + 1ULL)
#endif

#ifndef IPV6_TCLASS
#define IPV6_TCLASS 67
#endif

/* No thread scheduling policies: WebRTC then keeps default priorities. */
static inline int sched_get_priority_min(int policy) {
    (void)policy;
    return -1;
}

static inline int sched_get_priority_max(int policy) {
    (void)policy;
    return -1;
}

static inline int pthread_setschedparam(
        pthread_t thread,
        int policy,
        const struct sched_param *param) {
    (void)thread;
    (void)policy;
    (void)param;
    return 0;
}

#ifdef __cplusplus
#include <cstring>
#include <initializer_list>

/* in6_addr from its bytes: newlib's has another first union member than
 * glibc's, so WebRTC's brace initializers do not fit it. */
static inline in6_addr HorizonIn6(std::initializer_list<unsigned char> bytes) {
    in6_addr result;
    std::memset(&result, 0, sizeof(result));
    auto i = 0;
    for (const auto byte : bytes) {
        if (i < 16) {
            reinterpret_cast<unsigned char*>(&result)[i++] = byte;
        }
    }
    return result;
}
#endif
