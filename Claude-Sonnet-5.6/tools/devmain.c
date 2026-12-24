/* Development only: runs a demo host unpacked, without the loader stub, so
 * that shaders can be iterated on without waiting for the packer.
 *   gcc ... build/64k/payload.o tools/devmain.c -o build/dev/64k -ldl */
#include <dlfcn.h>
#include <link.h>

void rt_entry(void *);

int main(void) {
    dlopen("libSDL2-2.0.so.0", RTLD_NOW | RTLD_GLOBAL);
    rt_entry(&_r_debug);
    return 0;
}
