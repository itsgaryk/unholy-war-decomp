/* Temporary: can a 32-bit program always reserve the console's addresses on Windows? */
#include <stdio.h>
#include <windows.h>
int main(void)
{
    void *a = VirtualAlloc((void *)0x80000000, 0x200000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    void *b = VirtualAlloc((void *)0x1F800000, 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    printf("ram %p scratch %p\n", a, b);
    return a == 0 || b == 0;
}
