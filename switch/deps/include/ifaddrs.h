// <ifaddrs.h> for Horizon. libnx has no interface list, so getifaddrs()
// reports the one interface the console has, with the IP address the
// network service gives (gethostid() in libnx). WebRTC gathers its call
// candidates from this list.
#pragma once
#if defined(__has_include_next) && __has_include_next(<ifaddrs.h>)
#  include_next <ifaddrs.h>
#else

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#if __has_include(<net/if.h>)
#  include <net/if.h>
#endif

#ifndef IFF_UP
#define IFF_UP 0x1
#endif
#ifndef IFF_BROADCAST
#define IFF_BROADCAST 0x2
#endif
#ifndef IFF_LOOPBACK
#define IFF_LOOPBACK 0x8
#endif
#ifndef IFF_RUNNING
#define IFF_RUNNING 0x40
#endif
#ifndef IFF_MULTICAST
#define IFF_MULTICAST 0x1000
#endif

#ifdef __cplusplus
extern "C" {
#endif

struct ifaddrs {
    struct ifaddrs *ifa_next;
    char *ifa_name;
    unsigned int ifa_flags;
    struct sockaddr *ifa_addr;
    struct sockaddr *ifa_netmask;
    struct sockaddr *ifa_broadaddr;
    void *ifa_data;
};
#define ifa_dstaddr ifa_broadaddr

struct horizon_ifaddrs_block {
    struct ifaddrs entry;
    struct sockaddr_in addr;
    struct sockaddr_in netmask;
    char name[8];
};

static inline int getifaddrs(struct ifaddrs **ifap) {
    struct horizon_ifaddrs_block *block;
    const long host = gethostid(); /* IPv4 address, network byte order */

    *ifap = NULL;
    if (host == 0 || host == 0x7f000001L) {
        return 0; /* Not connected: an empty list. */
    }
    block = (struct horizon_ifaddrs_block *)calloc(1, sizeof(*block));
    if (!block) {
        errno = ENOMEM;
        return -1;
    }
    strcpy(block->name, "wlan0");
    block->addr.sin_family = AF_INET;
    block->addr.sin_addr.s_addr = (in_addr_t)host;
    block->netmask.sin_family = AF_INET;
    block->netmask.sin_addr.s_addr = htonl(0xFFFFFF00u);
    block->entry.ifa_name = block->name;
    block->entry.ifa_flags = IFF_UP | IFF_RUNNING | IFF_BROADCAST | IFF_MULTICAST;
    block->entry.ifa_addr = (struct sockaddr *)&block->addr;
    block->entry.ifa_netmask = (struct sockaddr *)&block->netmask;
    *ifap = &block->entry;
    return 0;
}

static inline void freeifaddrs(struct ifaddrs *ifa) {
    /* The entry is the first member of its block. */
    free(ifa);
}

#ifdef __cplusplus
}
#endif

#endif
