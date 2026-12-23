/*
 * Repeats a call of a chosen function many times with altered arguments and memory, to reach what the
 * game never does in a run. Each trial is a process of its own: it alters a few of the values that the
 * function reads, and then makes the call, which calls.c compares as always. A trial that reaches a new
 * part of the function becomes the start of later ones. Trials in which the original fails don't count.
 */
#define _GNU_SOURCE /* memfd_create */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

#include "reference.h"

#define MAX_CHANGES 80
#define MAX_STARTS 512
#define MAX_READS 4096
#define MAX_NUMBERS 512
#define TIME_LIMIT 300 /* milliseconds for the original in a trial */
#define SHOWN 3 /* differences for each function */
#define FIRST_DATA CODE_END /* the constants and jump tables are in front of the code */

/* What a trial puts in a place before the call */
typedef struct {
    u32 address; /* or the number of a register */
    u32 value;
    s32 size;
} Change;

typedef struct {
    Change changes[MAX_CHANGES];
    s32 count;
} Start;

/* A value that the function read */
typedef struct {
    u32 address;
    s32 size;
} Read;

/* One for each function. All trials see the same memory. */
typedef struct {
    Start starts[MAX_STARTS]; /* the first one has those of --replay, or none */
    s32 startCount;
    Read reads[2][MAX_READS]; /* by the function itself, and by those that it calls */
    s32 readCounts[2];
    u32 calls;
    u32 trials;
    u32 compared;
    u32 differ;
    u32 resultDiffers;
    u32 coprocessorDiffers;
} State;

s32 g_isTrial;
u32 g_trialCount;

static State **g_states; /* for each of g_functions */
static u8 *g_ranInTrials;
static State *g_state;
static const Function *g_function;
static u32 g_functionEnd;
static u32 g_entryStack;
static u32 g_random = 1;
static Start g_replay; /* what the first trial changes */
static s32 g_isReplay; /* there is only that one */

/* Numbers in the function's code: it may compare something with them. */
static s32 g_numbers[MAX_NUMBERS];
static s32 g_numberCount;

void Vary_LimitTime(s32 milliseconds)
{
    struct itimerval limit = {.it_value = {.tv_usec = milliseconds * 1000}};

    setitimer(ITIMER_PROF, &limit, NULL);
}

static u32 GetRandom(u32 limit)
{
    g_random = g_random * 1103515245 + 12345;
    return (g_random >> 8) % limit;
}

void Vary_Start(u32 trials, u32 seed)
{
    g_trialCount = trials != 0 ? trials : 1;
    g_isReplay = trials == 0;
    g_random = seed * 0x10001 + 1;
    g_states = calloc(g_functionCount, sizeof(*g_states));
    g_ranInTrials = mmap(NULL, CODE_WORDS, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
}

/* Reads changes as ShowChanges writes them. All trials begin with them. */
void Vary_Replay(const char *text)
{
    char *copy = strdup(text);
    char *word;

    for (word = strtok(copy, " "); word != NULL; word = strtok(NULL, " ")) {
        Change *change = &g_replay.changes[g_replay.count];
        s32 isRegister = strncmp(word, "$a", 2) == 0;

        if (g_replay.count == MAX_CHANGES ||
            sscanf(word + (isRegister ? 2 : 0), "%x.%d=%x", &change->address, &change->size, &change->value) != 3) {
            Reference_Fail("can't read the change %s", word);
        }
        if (isRegister) {
            change->address += A0;
        }
        g_replay.count++;
    }
    free(copy);
}

static void UseFunction(const Function *function)
{
    u32 address;

    g_function = function;
    g_functionEnd = function + 1 < g_functions + g_functionCount ? function[1].address : CODE_END;
    g_numberCount = 0;
    for (address = function->address; address < g_functionEnd && g_numberCount < MAX_NUMBERS; address += 4) {
        u32 code = *(const u32 *)address;

        if (code >> 26 >= 8 && code >> 26 <= 15) {
            g_numbers[g_numberCount++] = code >> 26 == 15 ? (s32)(code << 16) : (s16)code;
        }
    }
    g_state = g_states[function - g_functions];
    if (g_state == NULL) {
        g_state = mmap(NULL, sizeof(State), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
        if (g_state == MAP_FAILED) {
            Reference_Fail("not enough memory for the trials");
        }
        g_state->starts[0] = g_replay;
        g_state->startCount = 1;
        g_states[function - g_functions] = g_state;
    }
}

/* The interpreter tells of each value that a trial reads. */
void Vary_NoteRead(u32 address, s32 size, u32 pc)
{
    s32 inner = pc < g_function->address || pc >= g_functionEnd;
    Read *reads = g_state->reads[inner];
    s32 count = g_state->readCounts[inner];
    s32 i;

    if (address - SCRATCH_START < SCRATCH_END - SCRATCH_START) {
        if (g_entryStack < RAM_START && address < g_entryStack) {
            return;
        }
    } else if (address < FIRST_DATA || (address < g_entryStack && address >= g_lowestStack)) {
        return; /* a constant, or a local variable */
    }
    for (i = 0; i < count; i++) {
        if (reads[i].address == address && reads[i].size == size) {
            return;
        }
    }
    if (count < MAX_READS) {
        reads[count].address = address;
        reads[count].size = size;
        g_state->readCounts[inner]++;
    }
}

static u32 GetValue(u32 address, s32 size)
{
    if (address < 32) {
        return g_cpu.r[address];
    }
    return size == 1 ? *(u8 *)address : size == 2 ? *(u16 *)address : *(u32 *)address;
}

static void Apply(const Change *change)
{
    if (change->address < 32) {
        g_cpu.r[change->address] = change->value;
    } else if (change->size == 1) {
        *(u8 *)change->address = change->value;
    } else if (change->size == 2) {
        *(u16 *)change->address = change->value;
    } else {
        *(u32 *)change->address = change->value;
    }
}

static const Read *ChooseRead(void)
{
    s32 inner = g_state->readCounts[0] == 0 || (g_state->readCounts[1] != 0 && GetRandom(5) == 0);

    if (g_state->readCounts[inner] == 0) {
        return NULL;
    }
    return &g_state->reads[inner][GetRandom(g_state->readCounts[inner])];
}

/* A pointer to data. The stack is no place to point to: only the original keeps its arguments there. */
static s32 IsPointer(u32 value)
{
    if (value >= g_lowestStack - 0x1000 && value < STACK_TOP) {
        return 0;
    }
    return value - RAM_START < RAM_END - RAM_START || value - SCRATCH_START < SCRATCH_END - SCRATCH_START;
}

static u32 ChooseValue(u32 old, s32 size)
{
    const Read *other;
    s32 i;

    if (size == 4 && IsPointer(old) && GetRandom(8) != 0) {
        /* Another pointer, or none: most numbers would only make the original fail */
        for (i = 0; i < 50 && GetRandom(4) != 0; i++) {
            other = ChooseRead();
            if (other != NULL && other->size == 4 && IsPointer(GetValue(other->address, 4))) {
                return GetValue(other->address, 4);
            }
        }
        return 0;
    }
    switch (GetRandom(12)) {
    case 0: return 0;
    case 1: return 1;
    case 2: return -1;
    case 3: return -old;
    case 4: return old + GetRandom(3) - 1;
    case 5: return old ^ 1u << GetRandom(size * 8);
    case 6: return GetRandom(32);
    case 7: return old + GetRandom(0x800) - 0x400;
    case 8: return GetRandom(0x10000) << GetRandom(17);
    case 9:
        other = ChooseRead();
        return other != NULL ? GetValue(other->address, other->size) : 0;
    default:
        return g_numberCount != 0 ? g_numbers[GetRandom(g_numberCount)] + GetRandom(3) - 1 : 0;
    }
}

/* Alters one more value. */
static void AddChange(Start *start)
{
    Change *change = &start->changes[start->count];
    const Read *read = GetRandom(4) != 0 || g_function->argumentCount == 0 ? ChooseRead() : NULL;

    if (start->count == MAX_CHANGES) {
        return;
    }
    if (read != NULL) {
        change->address = read->address;
        change->size = read->size;
    } else if (g_function->argumentCount != 0) {
        change->address = A0 + GetRandom(g_function->argumentCount < 4 ? g_function->argumentCount : 4);
        change->size = 4;
    } else {
        return;
    }
    change->value = ChooseValue(GetValue(change->address, change->size), change->size);
    Apply(change);
    start->count++;
}

static void ShowChanges(const Start *start)
{
    s32 i;

    printf("%s, at call %u of those with trials, after these changes:", g_function->name, g_state->calls);
    for (i = 0; i < start->count; i++) {
        const Change *change = &start->changes[i];

        printf(change->address < 32 ? " $a%u" : " %08x", change->address < 32 ? change->address - A0 : change->address);
        printf(".%d=%x", change->size, change->value);
    }
    printf("\n");
}

static void __attribute__((noreturn)) RunTrial(void)
{
    Start start = g_state->starts[GetRandom(3) == 0 ? 0 : GetRandom(g_state->startCount)];
    s32 output = dup(1);
    s32 text = memfd_create("report", 0);
    const u8 *ran = Interpreter_GetRan();
    u32 word = (g_function->address - CODE_START) / 4;
    u32 end = (g_functionEnd - CODE_START) / 4;
    s32 isNew = 0;
    s32 i;
    TrialResult result;

    prctl(PR_SET_PDEATHSIG, SIGKILL);
    Vary_LimitTime(TIME_LIMIT);
    dup2(text, 1); /* nobody wants to read why an impossible call failed */
    g_isTrial = 1;
    g_entryStack = g_cpu.r[SP];
    for (i = 0; i < start.count; i++) {
        Apply(&start.changes[i]);
    }
    if (g_state->trials != 1 && !g_isReplay) {
        for (i = GetRandom(3); i >= 0; i--) {
            AddChange(&start);
        }
    }
    Interpreter_ClearRan();
    Calls_StartTrial(g_function, g_isReplay); /* a replay names the innermost one */
    Interpreter_Call(g_function->address, g_cpu.r[SP], g_cpu.r + A0);
    Calls_GetTrialResult(g_function, &result);

    g_state->compared++;
    for (; word < end; word++) {
        if (ran[word] && !g_ranInTrials[word]) {
            g_ranInTrials[word] = 1;
            isNew = 1;
        }
    }
    if (isNew && start.count != 0 && g_state->startCount < MAX_STARTS) {
        g_state->starts[g_state->startCount++] = start;
    }
    g_state->resultDiffers += result.resultDiffers;
    g_state->coprocessorDiffers += result.coprocessorDiffers;
    if (result.differs) {
        g_state->differ++;
    }
    if ((result.differs && g_state->differ <= SHOWN) ||
        (result.resultDiffers && g_state->resultDiffers <= SHOWN) ||
        (result.coprocessorDiffers && g_state->coprocessorDiffers <= SHOWN)) {
        ShowChanges(&start);
        fflush(stdout);
        lseek(text, 0, SEEK_SET);
        for (;;) {
            char buffer[1024];
            ssize_t count = read(text, buffer, sizeof(buffer));

            if (count <= 0 || write(output, buffer, count) != count) {
                break;
            }
        }
    }
    _exit(0);
}

/* The original is at the first instruction of the function. */
void Vary_Call(const Function *function)
{
    u32 i;

    UseFunction(function);
    g_state->calls++;
    fflush(stdout);
    for (i = 0; i < g_trialCount; i++) {
        pid_t process;

        g_state->trials++;
        GetRandom(1);
        process = fork();
        if (process == 0) {
            RunTrial();
        }
        if (process < 0) {
            Reference_Fail("fork failed");
        }
        waitpid(process, NULL, 0);
    }
}

/* Returns how many functions differ. */
s32 Vary_ShowResults(void)
{
    s32 differ = 0;
    u32 i;

    for (i = 0; i < g_functionCount; i++) {
        const State *state = g_states[i];

        if (state == NULL) {
            continue;
        }
        differ += state->differ != 0;
        printf("%-28s %7u trials %6u compared %5u differ %5u in the result only %5u in the coprocessor only\n",
               g_functions[i].name, state->trials, state->compared, state->differ, state->resultDiffers,
               state->coprocessorDiffers);
    }
    Interpreter_AddRan(g_ranInTrials);
    return differ;
}
