/*
 * Compares single calls. While the original's code plays, a call of a chosen function splits the process:
 * the copy runs the port's version on the same memory and leaves the result in shared memory, and the
 * original goes on. When its call returns, the two results are compared.
 */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

#include "reference.h"
#include "compare.h"

#define SLOTS 24 /* checks inside each other */
#define TIME_LIMIT 60 /* seconds for one call in the port */
#define TRIAL_TIME_LIMIT 500 /* milliseconds */
#define SHOWN 6 /* differences for each function */

typedef struct {
    u8 ram[RAM_END - RAM_START];
    u8 scratchpad[0x1000];
    u32 result;
    u32 coprocessor[64];
    s32 done;
} Result;

typedef struct {
    pid_t process; /* 0: the slot is free */
    const Function *function;
    u32 stack;
    u32 order;
    s32 innerDiffers; /* a checked call inside this one differed */
} Check;

typedef struct {
    s32 isSelected;
    u32 calls;
    u32 checks;
    u32 differ; /* by themselves */
    u32 resultDiffers; /* but nothing else: often a function without a return */
    u32 coprocessorDiffers; /* but nothing else */
    u32 innerDiffer; /* only after a call inside them did */
    u32 dropped;
} Statistics;

s32 g_checksCalls;

static Result *g_results;
static Check g_checks[SLOTS];
static Statistics *g_statistics; /* for each of g_functions */
static u32 g_maxChecks;
static u32 g_order;
static u32 g_noSlot;
static const Function *g_varyAt; /* instead of at the calls of the selected functions */
static u32 g_varied; /* calls of it */

void Calls_Select(const char *names)
{
    char *copy = strdup(names);
    char *name;
    u32 i;

    if (g_statistics == NULL) {
        g_statistics = calloc(g_functionCount, sizeof(Statistics));
    }
    g_checksCalls = 1;
    if (strcmp(names, "all") == 0) {
        for (i = 0; i < g_functionCount; i++) {
            /* main would only end with the program */
            g_statistics[i].isSelected = g_functions[i].native != NULL && !g_functions[i].isLibrary &&
                                         strcmp(g_functions[i].name, "main") != 0;
        }
        return;
    }
    for (name = strtok(copy, ","); name != NULL; name = strtok(NULL, ",")) {
        const Function *function = FindFunctionByName(name);

        if (function == NULL || function->native == NULL || function->isLibrary) {
            Reference_Fail("can't check %s: not a function of the game that the port has", name);
        }
        g_statistics[function - g_functions].isSelected = 1;
    }
    free(copy);
}

void Calls_VaryAt(const char *name)
{
    g_varyAt = FindFunctionByName(name);
    if (g_varyAt == NULL) {
        Reference_Fail("there is no function %s", name);
    }
}

void Calls_Start(u32 maxChecks)
{
    g_maxChecks = maxChecks;
    g_results = mmap(NULL, SLOTS * sizeof(Result), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (g_results == MAP_FAILED) {
        Reference_Fail("not enough memory for the results");
    }
}

/* The port's code calls and compares its own functions. */
static void ReplaceFunctionAddresses(void)
{
    u32 *word;

    for (word = (u32 *)CODE_END; word < (u32 *)RAM_END; word++) {
        if (*word - CODE_START < CODE_END - CODE_START && (*word & 3) == 0) {
            const Function *function = FindFunction(*word);

            if (function != NULL && function->native != NULL) {
                *word = (u32)function->native;
            }
        }
    }
}

static void __attribute__((noreturn)) RunPort(const Function *function, Result *result)
{
    typedef u32 (*Native)(u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32);
    const u32 *r = g_cpu.r;
    const u32 *stack = (const u32 *)r[SP];
    u32 arguments[8];
    s32 i;

    prctl(PR_SET_PDEATHSIG, SIGKILL);
    alarm(TIME_LIMIT);
    if (g_isTrial) {
        Vary_LimitTime(TRIAL_TIME_LIMIT);
    }
    g_isOriginal = 0;
    g_checksCalls = 0;
    g_options.verbose = 0;
    Reference_ReopenFiles();
    memcpy(arguments, stack + 4, sizeof(arguments));
    ReplaceFunctionAddresses();
    Coprocessor_GiveToPort();
    result->result = ((Native)function->native)(r[A0], r[A1], r[A2], r[A3], arguments[0], arguments[1], arguments[2],
                                                arguments[3], arguments[4], arguments[5], arguments[6], arguments[7]);
    for (i = 0; i < 64; i++) {
        result->coprocessor[i] = Coprocessor_Read(i); /* for those that the port doesn't keep */
    }
    Coprocessor_TakeFromPort(result->coprocessor);
    memcpy(result->ram, (const void *)RAM_START, sizeof(result->ram));
    memcpy(result->scratchpad, (const void *)SCRATCH_START, SCRATCH_END - SCRATCH_START);
    result->done = 1;
    _exit(0);
}

s32 Calls_Enter(const Function *function)
{
    Statistics *statistics = &g_statistics[function - g_functions];
    Check *check;
    u32 number;
    s32 slot;

    if (function == g_varyAt && !g_isTrial && g_varied < g_maxChecks) {
        u32 i;

        g_varied++;
        for (i = 0; i < g_functionCount; i++) {
            if (g_statistics[i].isSelected) {
                Vary_Call(&g_functions[i]);
            }
        }
    }
    if (!statistics->isSelected) {
        return -1;
    }
    /* All of the first ones, then fewer and fewer */
    number = statistics->calls++;
    if (number >= g_maxChecks && number % (number / g_maxChecks + 1) != 0) {
        return -1;
    }
    if (g_trialCount != 0 && g_varyAt == NULL && !g_isTrial) {
        Vary_Call(function);
    }
    for (slot = 0; slot < SLOTS && g_checks[slot].process != 0; slot++) {
    }
    if (slot == SLOTS) {
        g_noSlot++;
        return -1;
    }
    check = &g_checks[slot];
    check->function = function;
    check->stack = g_cpu.r[SP];
    check->order = ++g_order;
    check->innerDiffers = 0;
    g_results[slot].done = 0;
    fflush(stdout);
    check->process = fork();
    if (check->process == 0) {
        RunPort(function, &g_results[slot]);
    }
    if (check->process < 0) {
        Reference_Fail("fork failed");
    }
    statistics->checks++;
    return slot;
}

static s32 IsSameResult(const Function *function, u32 original, u32 port)
{
    switch (function->result) {
    case 0:
        return 1;
    case 1:
    case -1:
        return (u8)original == (u8)port;
    case 2:
    case -2:
        return (u16)original == (u16)port;
    default:
        return original == port || IsSameThing(original, port, g_lowestStack, g_lowestScratchStack, (const u8 *)RAM_START);
    }
}

/* The registers that a function leaves are only seen when a later one goes on with them. */
static void CheckCoprocessor(const Check *check, Statistics *statistics, const Result *port)
{
    s32 count = 0;
    s32 i;

    for (i = 0; i < 64; i++) {
        /* A second way to others, the source of LZCR, and one that the game never uses */
        if (i == 15 || i == 23 || (i >= 28 && i <= 30) || i == 61 || port->coprocessor[i] == Coprocessor_Read(i)) {
            continue;
        }
        if (count++ == 0 && statistics->coprocessorDiffers++ != 0) {
            return;
        }
        if (count == 1) {
            printf("%s at tick %u: only the coprocessor differs:", check->function->name, Reference_GetTick());
        }
        printf(" %s%d %08x %08x", i < 32 ? "" : "control ", i & 31, Coprocessor_Read(i), port->coprocessor[i]);
    }
    if (count != 0) {
        printf("\n");
    }
}

void Calls_Leave(s32 slot, u32 result)
{
    Check *check = &g_checks[slot];
    Result *port = &g_results[slot];
    Statistics *statistics = &g_statistics[check->function - g_functions];
    s32 used = check->function->argumentCount > 4 ? check->function->argumentCount : 4;
    u32 callerStack = check->stack + used * 4; /* what the caller has on the stack counts, too */
    StackRange ranges = {g_lowestStack, callerStack, g_lowestScratchStack, SCRATCH_END};
    Memory original = {(const u8 *)RAM_START, (const u8 *)SCRATCH_START};
    Memory other = {port->ram, port->scratchpad};
    Difference found[SHOWN];
    s32 status;
    s32 count = 0;
    s32 sameResult = 1;
    s32 i;

    if (callerStack < RAM_START) { /* the stack is in the scratchpad */
        u32 mainStack = *(const u32 *)(SCRATCH_START + 0xC8); /* scratchStack */

        ranges.scratchEnd = callerStack;
        ranges.stackEnd = mainStack > RAM_START ? mainStack : RAM_END;
    }
    waitpid(check->process, &status, 0);
    check->process = 0;
    if (port->done) {
        sameResult = IsSameResult(check->function, result, port->result);
        count = Compare_Memory(original, other, &ranges, found, SHOWN);
        if (sameResult && count == 0) {
            CheckCoprocessor(check, statistics, port);
            return;
        }
    }
    if (!sameResult && count == 0) {
        if (statistics->resultDiffers++ == 0) {
            printf("%s, called from %s: only the result differs, original %08x, port %08x\n", check->function->name,
                   Interpreter_GetPlace(g_cpu.r[RA] - 8), result, port->result);
        }
        return;
    }
    if (check->innerDiffers) {
        statistics->innerDiffer++;
        return;
    }
    for (i = 0; i < SLOTS; i++) {
        if (g_checks[i].process != 0 && g_checks[i].order < check->order) {
            g_checks[i].innerDiffers = 1;
        }
    }
    if (statistics->differ++ != 0) {
        return;
    }
    printf("%s differs at tick %u, call %u:\n", check->function->name, Reference_GetTick(), statistics->calls);
    Interpreter_ShowCalls();
    if (!port->done) {
        printf("  the port's version did not return (status %x)\n", status);
    }
    if (!sameResult) {
        printf("  result: original %08x, port %08x\n", result, port->result);
    }
    for (i = 0; i < count && i < SHOWN; i++) {
        Compare_Show(&found[i]);
    }
    if (count > SHOWN) {
        printf("  and %d more words\n", count - SHOWN);
    }
}

void Calls_Drop(s32 slot)
{
    Check *check = &g_checks[slot];

    kill(check->process, SIGKILL);
    waitpid(check->process, NULL, 0);
    check->process = 0;
    g_statistics[check->function - g_functions].dropped++;
}

/* From now on, this process only checks one function, and starts to count at 0. It gets results of its
 * own, because the port's side of an earlier trial that failed may still be writing to the others. */
void Calls_StartTrial(const Function *function, s32 checksAll)
{
    Calls_Start(1);
    memset(g_checks, 0, sizeof(g_checks));
    memset(g_statistics, 0, g_functionCount * sizeof(Statistics));
    if (checksAll) {
        Calls_Select("all");
    }
    g_statistics[function - g_functions].isSelected = 1;
}

void Calls_GetTrialResult(const Function *function, TrialResult *result)
{
    const Statistics *statistics = &g_statistics[function - g_functions];

    result->differs = statistics->differ != 0 || statistics->innerDiffer != 0;
    result->resultDiffers = statistics->resultDiffers != 0;
    result->coprocessorDiffers = statistics->coprocessorDiffers != 0;
}

s32 Calls_ShowResults(s32 all)
{
    s32 functions = 0;
    s32 differ = 0;
    u32 checks = 0;
    u32 i;

    for (i = 0; i < SLOTS; i++) {
        if (g_checks[i].process != 0) {
            Calls_Drop(i);
        }
    }
    for (i = 0; i < g_functionCount; i++) {
        Statistics *s = &g_statistics[i];

        if (!s->isSelected) {
            continue;
        }
        functions += s->checks != 0;
        checks += s->checks;
        differ += s->differ != 0;
        if (s->differ != 0 || s->innerDiffer != 0 || s->resultDiffers != 0 || s->coprocessorDiffers != 0 || all) {
            printf("%-28s %7u calls %6u checked %5u differ", g_functions[i].name, s->calls, s->checks, s->differ);
            if (s->resultDiffers != 0) {
                printf(" %5u in the result only", s->resultDiffers);
            }
            if (s->coprocessorDiffers != 0) {
                printf(" %5u in the coprocessor only", s->coprocessorDiffers);
            }
            if (s->innerDiffer != 0) {
                printf(" %5u after an inner call did", s->innerDiffer);
            }
            if (s->dropped != 0) {
                printf(" %3u not finished", s->dropped);
            }
            printf("\n");
        }
    }
    printf("%u calls of %d functions checked, %d functions differ", checks, functions, differ);
    if (g_noSlot != 0) {
        printf(", %u calls left out", g_noSlot);
    }
    printf("\n");
    return differ;
}
