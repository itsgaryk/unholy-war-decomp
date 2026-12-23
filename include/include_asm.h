#ifndef INCLUDE_ASM_H
#define INCLUDE_ASM_H

/*
 * Stand-ins for functions and data that are not C yet. The assembly comes from the player's own
 * copy of the game: `make split` writes it to build/, and it is never committed.
 *
 * The wrapper function works around GCC moving functions behind asm statements with -G8; maspsx
 * removes it again.
 */
#if defined(M2CTX) || defined(PERMUTER) || defined(PORT)
#define INCLUDE_ASM(FOLDER, NAME)
#define INCLUDE_RODATA(FOLDER, NAME)
#else
#define INCLUDE_ASM(FOLDER, NAME) \
    void __maspsx_include_asm_hack_##NAME(void) \
    { \
        __asm__( \
            ".text # maspsx-keep\n" \
            "\t.align\t2 # maspsx-keep\n" \
            "\t.set noreorder # maspsx-keep\n" \
            "\t.set noat # maspsx-keep\n" \
            "\t.include \"" FOLDER "/" #NAME ".s\" # maspsx-keep\n" \
            "\t.set reorder # maspsx-keep\n" \
            "\t.set at # maspsx-keep\n"); \
    }
#define INCLUDE_RODATA(FOLDER, NAME) \
    void __maspsx_include_asm_hack_##NAME(void) \
    { \
        __asm__( \
            ".section .rodata # maspsx-keep\n" \
            "\t.include \"" FOLDER "/" #NAME ".s\" # maspsx-keep\n" \
            "\t.text # maspsx-keep\n"); \
    }
#endif

#endif
