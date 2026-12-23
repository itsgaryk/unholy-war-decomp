/*
 * Compares two copies of the game's memory, and finds names for addresses.
 */
#include <stdio.h>
#include <string.h>

#include "compare.h"

#define PAGE 0x1000
#define TEXTS_END CODE_START /* the strings in the original's code are between RAM_START and here */
#define NATIVE_STACK 0xF0000000 /* a 32-bit program on Linux has its stack at the top */

extern char __executable_start[];
extern char end[];

/* What each side fills in its own way */
static const struct {
    u32 address;
    u32 size;
} g_ignored[] = {
    {0x80118464, 48}, /* g_searchAbort, the computer player's jump buffer */
    {0x1F8000C8, 4},  /* SCRATCHPAD->scratchStack and savedStack: see port/port_stack.h */
    {0x1F800154, 4},
};

static const Function *FindBefore(u32 address)
{
    u32 low = 0;
    u32 high = g_functionCount;

    while (low < high) {
        u32 middle = (low + high) / 2;

        if (g_functions[middle].address <= address) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low == 0 ? NULL : &g_functions[low - 1];
}

const Function *FindFunctionAround(u32 address)
{
    return address >= CODE_START && address < CODE_END ? FindBefore(address) : NULL;
}

const Function *FindFunction(u32 address)
{
    const Function *function = FindFunctionAround(address);

    return function != NULL && function->address == address ? function : NULL;
}

const Function *FindNativeFunction(u32 address)
{
    u32 i;

    if (address < (u32)__executable_start || address >= (u32)end) {
        return NULL;
    }
    for (i = 0; i < g_functionCount; i++) {
        if ((u32)g_functions[i].native == address) {
            return &g_functions[i];
        }
    }
    return NULL;
}

const Function *FindNativeAround(u32 address)
{
    const Function *best = NULL;
    u32 i;

    for (i = 0; i < g_functionCount; i++) {
        u32 native = (u32)g_functions[i].native;

        if (native != 0 && native <= address && (best == NULL || native > (u32)best->native)) {
            best = &g_functions[i];
        }
    }
    return best;
}

const Function *FindFunctionByName(const char *name)
{
    u32 i;

    for (i = 0; i < g_functionCount; i++) {
        if (strcmp(g_functions[i].name, name) == 0) {
            return &g_functions[i];
        }
    }
    return NULL;
}

static s32 IsIgnored(u32 address)
{
    u32 i;

    for (i = 0; i < sizeof(g_ignored) / sizeof(g_ignored[0]); i++) {
        if (address - g_ignored[i].address < g_ignored[i].size) {
            return 1;
        }
    }
    return 0;
}

s32 IsSameThing(u32 original, u32 port, u32 stack, u32 scratchStack, const u8 *originalRam)
{
    const Function *function = FindFunction(original);

    if (function != NULL && (u32)function->native == port) {
        return 1;
    }
    /* A variable on the stack */
    if (((original >= stack && original < RAM_END) ||
         (original >= scratchStack && original < SCRATCH_END)) &&
        port >= NATIVE_STACK) {
        return 1;
    }
    /* A text in the program. The port's compiler puts its own copy elsewhere. */
    if (original >= RAM_START && original < TEXTS_END && port >= (u32)__executable_start && port < (u32)end) {
        return strcmp((const char *)originalRam + (original - RAM_START), (const char *)port) == 0;
    }
    return 0;
}

s32 Compare_Memory(Memory original, Memory port, const StackRange *ranges, Difference *found, s32 max)
{
    s32 count = 0;
    s32 part;

    for (part = 0; part < 2; part++) {
        const u8 *a = part ? original.scratchpad : original.ram;
        const u8 *b = part ? port.scratchpad : port.ram;
        u32 start = part ? SCRATCH_START : RAM_START;
        u32 size = part ? SCRATCH_END - SCRATCH_START : RAM_END - RAM_START;
        u32 skip = (part ? ranges->scratch : ranges->stack) - start;
        u32 skipEnd = (part ? ranges->scratchEnd : ranges->stackEnd) - start;
        u32 page;
        u32 i;

        for (page = 0; page < size; page += PAGE) {
            u32 length = size - page < PAGE ? size - page : PAGE;

            if (memcmp(a + page, b + page, length) == 0) {
                continue;
            }
            for (i = page; i < page + length; i += 4) {
                u32 x = *(const u32 *)(a + i);
                u32 y = *(const u32 *)(b + i);

                if (x == y || (i >= skip && i < skipEnd) || IsIgnored(start + i) ||
                    IsSameThing(x, y, ranges->stack, ranges->scratch, original.ram)) {
                    continue;
                }
                if (count < max) {
                    found[count].address = start + i;
                    found[count].original = x;
                    found[count].port = y;
                }
                count++;
            }
        }
    }
    return count;
}

void Compare_Show(const Difference *difference)
{
    const Variable *variable = NULL;
    u32 writer = Interpreter_GetWriter(difference->address);
    u32 i;

    for (i = 0; i < g_variableCount && g_variables[i].address <= difference->address; i++) {
        variable = &g_variables[i];
    }
    printf("  %08x: original %08x, port %08x", difference->address, difference->original, difference->port);
    if (variable != NULL && difference->address - variable->address < 0x10000) {
        printf("  %s+0x%x", variable->name, difference->address - variable->address);
    }
    printf("  written by %s\n", writer ? Interpreter_GetPlace(writer) : "a library or nobody");
}
