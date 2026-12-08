// <netinet/ip.h> for Horizon: only the basics WebRTC includes it for.
#pragma once
#if defined(__has_include_next) && __has_include_next(<netinet/ip.h>)
#  include_next <netinet/ip.h>
#else
#  include <netinet/in.h>
#  ifndef IPTOS_LOWDELAY
#    define IPTOS_LOWDELAY 0x10
#  endif
#endif
