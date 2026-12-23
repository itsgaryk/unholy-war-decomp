/*
 * Checks that need no disc, for GitHub's Windows machine: is the memory where it should be, are the
 * variables in it, and does the game's code run.
 */
#include "port.h"
#include "sdk.h"
#include "scratch.h"
#include "random_trig.h"

s32 TestGte(void); /* gte_test.c */

static s32 g_failures;

#define CHECK(condition)                                        \
    do {                                                        \
        if (!(condition)) {                                     \
            Port_Log("self-test: line %d: " #condition, __LINE__); \
            g_failures++;                                       \
        }                                                       \
    } while (0)

static void Jump(jmp_buf env)
{
    volatile s32 registers[4] = {1, 2, 3, 4};

    longjmp(env, -registers[0]);
}

s32 RunSelfTest(void)
{
    static jmp_buf jump;
    static volatile s32 jumps;
    u8 *heap = (u8 *)0x80130000;
    u8 *first;
    u8 *second;
    char *volatile constant = "two lines";
    s32 result;

    /* The variables are at the original addresses, and in memory that can be used. */
    CHECK((u32)&g_scratch == 0x1F800000);
    CHECK((u32)&g_flags == 0x1F8000B0);
    g_scratch.ticks = 5;
    CHECK(SCRATCHPAD->ticks == 5);

    /* The game writes into its string constants. */
    constant[3] = '\0';
    CHECK(constant[3] == '\0');

    /* The heap gives out the end of the free block first. */
    InitHeap3(heap, 0x1000);
    first = malloc3(0x100);
    second = malloc3(0x101);
    CHECK(first == heap + 0x1000 - 8 - 0x100);
    CHECK(second == first - 8 - 0x108);
    free3(first);
    free3(second);
    CHECK(malloc3(0x100) == first);
    CHECK(malloc3(0x1000) == NULL);

    /* The jump out of the computer player's search */
    result = setjmp(jump);
    if (jumps++ == 0) {
        CHECK(result == 0);
        Jump(jump);
    }
    CHECK(jumps == 2 && result == -1);

    CHECK(FixedMul(-0x12345678, 0x7654321, 12) == (s32)0xE368F477);
    SeedRandom(12345); /* also takes 12345 & 7 steps: one */
    CHECK(NextRandom() == 1790989824);
    g_failures += TestGte();
    Port_Log("self-test: %s", g_failures == 0 ? "passed" : "FAILED");
    return g_failures != 0;
}
