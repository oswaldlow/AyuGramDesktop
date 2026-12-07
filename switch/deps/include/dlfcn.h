// Horizon has no dynamic loader: every library "fails to load", which is
// what the code that dlopen()s optional system libraries already handles.
#pragma once
#if defined(__has_include_next) && __has_include_next(<dlfcn.h>)
#  include_next <dlfcn.h>
#else
#define RTLD_LAZY 0x1
#define RTLD_NOW 0x2
#define RTLD_LOCAL 0x0
#define RTLD_GLOBAL 0x100
#define RTLD_NODELETE 0x1000
#define RTLD_DEFAULT ((void *)0)
#define RTLD_NEXT ((void *)-1)

typedef struct {
    const char *dli_fname;
    void *dli_fbase;
    const char *dli_sname;
    void *dli_saddr;
} Dl_info;

#ifdef __cplusplus
extern "C" {
#endif
static inline void *dlopen(const char *file, int mode) { (void)file; (void)mode; return 0; }
static inline void *dlsym(void *handle, const char *name) { (void)handle; (void)name; return 0; }
static inline int dlclose(void *handle) { (void)handle; return 0; }
static inline char *dlerror(void) { return (char *)"dynamic loading is not available on Horizon"; }
static inline int dladdr(const void *addr, Dl_info *info) { (void)addr; (void)info; return 0; }
#ifdef __cplusplus
}
#endif
#endif
