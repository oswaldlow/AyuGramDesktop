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

/* In C++ these have external linkage: a pointer to one (std::unique_ptr's
 * custom_delete<dlclose>, say) must mean the same in every file. */
#ifdef __cplusplus
#define HORIZON_DL_INLINE inline
extern "C" {
#else
#define HORIZON_DL_INLINE static inline
#endif
HORIZON_DL_INLINE void *dlopen(const char *file, int mode) { (void)file; (void)mode; return 0; }
HORIZON_DL_INLINE void *dlsym(void *handle, const char *name) { (void)handle; (void)name; return 0; }
HORIZON_DL_INLINE int dlclose(void *handle) { (void)handle; return 0; }
HORIZON_DL_INLINE char *dlerror(void) { return (char *)"dynamic loading is not available on Horizon"; }
HORIZON_DL_INLINE int dladdr(const void *addr, Dl_info *info) { (void)addr; (void)info; return 0; }
#ifdef __cplusplus
}
#endif
#undef HORIZON_DL_INLINE
#endif
