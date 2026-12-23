/*
 * setjmp and longjmp for the game, whose jmp_buf has 48 bytes at a fixed address between other
 * variables. The ones of Windows would write 64. Used only by the computer player's search. On x86
 * the callee keeps %ebx, %esi, %edi and %ebp, so these, the stack and the return address are enough.
 */
#ifdef _WIN32
#define NAME "_"
#else
#define NAME ""
#endif

__asm__(".text\n"
        ".globl " NAME "Game_SetJmp\n"
        NAME "Game_SetJmp:\n"
        "    movl 4(%esp), %eax\n"
        "    movl (%esp), %ecx\n"
        "    movl %ebx, 0(%eax)\n"
        "    movl %esi, 4(%eax)\n"
        "    movl %edi, 8(%eax)\n"
        "    movl %ebp, 12(%eax)\n"
        "    movl %esp, 16(%eax)\n"
        "    movl %ecx, 20(%eax)\n"
        "    xorl %eax, %eax\n"
        "    ret\n");

__asm__(".text\n"
        ".globl " NAME "Game_LongJmp\n"
        NAME "Game_LongJmp:\n"
        "    movl 4(%esp), %ecx\n"
        "    movl 8(%esp), %eax\n"
        "    movl 0(%ecx), %ebx\n"
        "    movl 4(%ecx), %esi\n"
        "    movl 8(%ecx), %edi\n"
        "    movl 12(%ecx), %ebp\n"
        "    movl 16(%ecx), %esp\n"
        "    movl 20(%ecx), %ecx\n"
        "    movl %ecx, (%esp)\n"
        "    ret\n");
