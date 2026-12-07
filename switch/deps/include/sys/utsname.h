// uname() for Horizon: Qt reads it for QSysInfo only.
#pragma once
#if defined(__has_include_next) && __has_include_next(<sys/utsname.h>)
#  include_next <sys/utsname.h>
#else
#include <string.h>
struct utsname {
    char sysname[65];
    char nodename[65];
    char release[65];
    char version[65];
    char machine[65];
};
#ifdef __cplusplus
extern "C" {
#endif
static inline int uname(struct utsname *u)
{
    memset(u, 0, sizeof(*u));
    strcpy(u->sysname, "Horizon");
    strcpy(u->nodename, "switch");
    strcpy(u->release, "1.0");
    strcpy(u->version, "Nintendo Switch");
    strcpy(u->machine, "aarch64");
    return 0;
}
#ifdef __cplusplus
}
#endif
#endif
