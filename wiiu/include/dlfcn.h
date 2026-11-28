/* glad.c's own loader opens libGL with dlopen(); on the Wii U the examples
 * load through glfwGetProcAddress() (gx2gl) instead, so this never finds
 * anything. */
#ifndef LGL_WIIU_DLFCN_H
#define LGL_WIIU_DLFCN_H
#define RTLD_NOW 2
#define RTLD_GLOBAL 0x100
static inline void *dlopen(const char *name, int flags) { (void)name; (void)flags; return 0; }
static inline void *dlsym(void *lib, const char *name) { (void)lib; (void)name; return 0; }
static inline int dlclose(void *lib) { (void)lib; return 0; }
#endif
