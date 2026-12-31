#include <stdio.h>
#include <errno.h>
#include <stddef.h>

/* Small heap for newlib (printf/malloc), so the linker script needs no 'end' symbol */
void *_sbrk(ptrdiff_t incr)
{
    static char heap[2048];
    static char *brk = heap;

    if (brk + incr > heap + sizeof heap) {
        errno = ENOMEM;
        return (void *)-1;
    }
    char *prev = brk;
    brk += incr;
    return prev;
}

/* Empty on purpose: Renode watches this function and prints buf */
void __attribute__((noinline, used)) renode_print(const char *buf, int len)
{
    __asm__ volatile ("" ::: "memory");
    (void)buf;
    (void)len;
}

/* printf ends up here */
int _write(int fd, char *buf, int len)
{
    (void)fd;
    renode_print(buf, len);
    return len;
}
