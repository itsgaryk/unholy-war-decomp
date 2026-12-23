/*
 * Runs the original's machine code on the game's memory. A call to one of Sony's functions that the port
 * replaces goes to the port's C function, so both sides get the same answers from it. libgte's code is run
 * as it is.
 */
#define _GNU_SOURCE /* REG_EIP */
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>

#include "reference.h"

#define GP_VALUE 0x800DDCA8
#define RETURN_ADDRESS 0xFFFF0000 /* leads back out of Interpreter_Call */
#define INIT_GEOM 0x800BCEAC
#define PLAN_TURN 0x800AA8FC
#define PLAN_TURN_COST -0x50 /* its mover.cost, from the stack at its start */
#define MATCH_SIDE 0x8011C1C9 /* g_match.state.side */
#define LIBRARY_START 0x800AC154 /* Sony's code is behind the game's */
#define TICKS 0x130 /* of Scratch */

/* What is special about an instruction */
enum { PLAIN, ENTRY, LIBRARY, WAIT_HOOK, UPDATE_HOOK };

#define MAX_CALLS 512
#define HOST_SIZE 0x4000 /* half of it is the stack for handlers that a library calls */

typedef struct {
    const Function *function;
    u32 from; /* the return address */
    u32 stack;
    s32 check; /* number in calls.c, or -1 */
    s32 entered;
} Call;

Cpu g_cpu;
s32 g_isOriginal;
u32 g_lowestStack = STACK_TOP;
u32 g_lowestScratchStack = SCRATCH_END;

static u8 g_kinds[CODE_WORDS];
static u8 g_ran[CODE_WORDS];
static u32 g_writers[(RAM_END - RAM_START) / 4];
static u32 g_scratchWriters[(SCRATCH_END - SCRATCH_START) / 4];

static Call g_calls[MAX_CALLS];
static s32 g_callCount;
static s32 g_callsAtJump; /* g_callCount when setjmp was called */

static u8 g_hostMemory[HOST_SIZE] __attribute__((aligned(16)));
static u32 g_handler; /* the function of the original that a library calls */

void *Reference_GetHostMemory(void)
{
    return g_hostMemory;
}

const char *Interpreter_GetPlace(u32 address)
{
    static char texts[2][96];
    static s32 next;
    const Function *function = FindFunctionAround(address);
    char *text = texts[next ^= 1];

    if (function == NULL) {
        snprintf(text, sizeof(texts[0]), "%08x", address);
    } else {
        snprintf(text, sizeof(texts[0]), "%s+0x%x", function->name, address - function->address);
    }
    return text;
}

u32 Interpreter_GetWriter(u32 address)
{
    if (address - RAM_START < RAM_END - RAM_START) {
        return g_writers[(address - RAM_START) / 4];
    }
    return g_scratchWriters[(address - SCRATCH_START) / 4];
}

void Interpreter_ShowCalls(void)
{
    s32 i;

    for (i = g_callCount - 1; i >= 0 && i >= g_callCount - 12; i--) {
        printf("  in %s, called from %s\n", g_calls[i].function->name, Interpreter_GetPlace(g_calls[i].from - 8));
    }
}

/* Lists the parts of a function that never ran. */
void Interpreter_ShowCoverage(const char *name)
{
    const Function *function = FindFunctionByName(name);
    u32 word;
    u32 last;
    u32 total = 0;
    u32 ran = 0;

    if (function == NULL) {
        printf("there is no function %s\n", name);
        return;
    }
    word = (function->address - CODE_START) / 4;
    last = function + 1 < g_functions + g_functionCount ? (function[1].address - CODE_START) / 4 : CODE_WORDS;
    while (last > word && *(u32 *)(CODE_START + last * 4 - 4) == 0) {
        last--; /* the gap between two files */
    }
    printf("%s:", name);
    for (; word < last; word++) {
        u32 start = word;

        total++;
        if (g_ran[word]) {
            ran++;
            continue;
        }
        while (word + 1 < last && !g_ran[word + 1]) {
            word++;
            total++;
        }
        printf(" %08x-%08x", CODE_START + start * 4, CODE_START + word * 4);
    }
    printf("%s %u of %u instructions ran\n", ran == total ? "" : " never ran;", ran, total);
}

/* Adds what ran in earlier runs, from the file at path, and writes the sum back. */
void Interpreter_MergeCoverage(const char *path)
{
    static u8 earlier[CODE_WORDS];
    FILE *file = fopen(path, "rb");
    u32 i;

    if (file != NULL) {
        if (fread(earlier, 1, CODE_WORDS, file) != CODE_WORDS) {
            Reference_Fail("%s is not a coverage file", path);
        }
        fclose(file);
    }
    for (i = 0; i < CODE_WORDS; i++) {
        g_ran[i] |= earlier[i];
    }
    file = fopen(path, "wb");
    if (file == NULL || fwrite(g_ran, 1, CODE_WORDS, file) != CODE_WORDS || fclose(file) != 0) {
        Reference_Fail("can't write %s", path);
    }
}

const u8 *Interpreter_GetRan(void)
{
    return g_ran;
}

void Interpreter_ClearRan(void)
{
    memset(g_ran, 0, sizeof(g_ran));
}

void Interpreter_AddRan(const u8 *ran)
{
    u32 i;

    for (i = 0; i < CODE_WORDS; i++) {
        g_ran[i] |= ran[i];
    }
}

/* All of the game's own functions: how much ran, and the names of those that never did. */
void Interpreter_ShowTotalCoverage(void)
{
    u32 total = 0;
    u32 ran = 0;
    u32 functions = 0;
    u32 reached = 0;
    u32 i;
    u32 word;

    for (i = 0; i + 1 < g_functionCount && g_functions[i].address < LIBRARY_START; i++) {
        if (g_functions[i].native == NULL || g_functions[i].isLibrary) {
            continue;
        }
        word = (g_functions[i].address - CODE_START) / 4;
        functions++;
        if (g_ran[word]) {
            reached++;
        } else {
            printf("%s%s", functions - reached == 1 ? "never ran: " : ", ", g_functions[i].name);
        }
        for (; word < (g_functions[i + 1].address - CODE_START) / 4; word++) {
            total++;
            ran += g_ran[word];
        }
    }
    printf("\n%u of %u functions ran, %u of %u instructions (%u%%)\n", reached, functions, ran, total,
           ran * 100 / total);
}

static void Stop(u32 pc, const char *why, u32 value)
{
    printf("the original's code stopped at %s: %s %08x\n", Interpreter_GetPlace(pc), why, value);
    Interpreter_ShowCalls();
    Reference_Fail("the interpreter can't go on");
}

/* Where an address of the original is in this program. */
static u8 *Translate(u32 address, u32 pc)
{
    if (address - RAM_START < RAM_END - RAM_START) {
        return (u8 *)address;
    }
    if (address - SCRATCH_START < SCRATCH_END - SCRATCH_START) {
        return (u8 *)address;
    }
    if (address - (u32)g_hostMemory < HOST_SIZE) {
        return (u8 *)address;
    }
    if (address < RAM_END - RAM_START) {
        /* The console's memory can also be read from address 0 on. The port would crash here. */
        static u32 told[32];
        static s32 count;
        s32 i;

        if (g_isTrial) {
            Stop(pc, "address that would crash the port", address);
        }
        for (i = 0; i < count && told[i] != pc; i++) {
        }
        if (i == count && count < 32) {
            told[count++] = pc;
            printf("the original uses address %08x at %s\n", address, Interpreter_GetPlace(pc));
        }
        return (u8 *)(address + RAM_START);
    }
    Stop(pc, "bad address", address);
    return NULL;
}

static void Store(u32 address, u32 pc)
{
    if (address - RAM_START < RAM_END - RAM_START) {
        g_writers[(address - RAM_START) / 4] = pc;
    } else if (address - SCRATCH_START < SCRATCH_END - SCRATCH_START) {
        g_scratchWriters[(address - SCRATCH_START) / 4] = pc;
    }
}

/* Calls the port's version of a library function. Unused arguments do no harm. */
static void CallLibrary(const Function *function)
{
    typedef u32 (*Native)(u32, u32, u32, u32, u32, u32, u32, u32, u32, u32);
    u32 *r = g_cpu.r;
    const u32 *stack = (const u32 *)Translate(r[SP], function->address);
    u32 result = ((Native)function->native)(r[A0], r[A1], r[A2], r[A3], stack[4], stack[5], stack[6], stack[7],
                                            stack[8], stack[9]);

    switch (function->result) {
    case 0:
        break;
    case 1:
        r[V0] = (u8)result;
        break;
    case -1:
        r[V0] = (s8)result;
        break;
    case 2:
        r[V0] = (u16)result;
        break;
    case -2:
        r[V0] = (s16)result;
        break;
    default:
        r[V0] = result;
    }
}

static void PopCall(void)
{
    Call *call = &g_calls[--g_callCount];

    if (call->check >= 0) {
        Calls_Leave(call->check, g_cpu.r[V0]);
    }
}

/* The jump buffer of the original's libc2 */
static void SetJump(u32 *buffer)
{
    u32 *r = g_cpu.r;

    buffer[0] = r[RA];
    buffer[1] = r[SP];
    buffer[2] = r[FP];
    memcpy(buffer + 3, r + 16, 8 * 4);
    buffer[11] = r[GP];
    r[V0] = 0;
    g_callsAtJump = g_callCount;
}

static void LongJump(const u32 *buffer, u32 value)
{
    u32 *r = g_cpu.r;

    r[RA] = buffer[0];
    r[SP] = buffer[1];
    r[FP] = buffer[2];
    memcpy(r + 16, buffer + 3, 8 * 4);
    r[GP] = buffer[11];
    r[V0] = value;
    while (g_callCount > g_callsAtJump) {
        Call *call = &g_calls[--g_callCount];

        if (call->check >= 0) {
            Calls_Drop(call->check);
        }
    }
}

/* The start of a function: pushes nothing itself, as the jump did. */
static void EnterFunction(u32 pc)
{
    Call *call = &g_calls[g_callCount - 1];

    if (g_callCount == 0 || call->entered || call->function->address != pc) {
        return; /* a loop that goes back to the first instruction */
    }
    call->entered = 1;
    if (g_checksCalls && Reference_IsCallCheckTime()) {
        call->check = Calls_Enter(call->function);
    }
}

static void PushCall(u32 target, u32 from, u32 pc)
{
    Call *call = &g_calls[g_callCount];

    if (g_callCount == MAX_CALLS) {
        Stop(pc, "too many calls inside each other", target);
    }
    call->function = FindFunctionAround(target); /* libgte also calls places inside its functions */
    if (call->function == NULL) {
        Stop(pc, "call of a place outside the code", target);
    }
    call->from = from;
    call->check = -1;
    call->entered = 0;
    g_callCount++;
}

static void Run(u32 pc)
{
    u32 *r = g_cpu.r;
    u32 next = pc + 4;
    s32 returning = 0; /* counts down over the instruction after a jr */
    s32 firstCall = g_callCount - 1; /* pushed by Interpreter_Call */

    while (1) {
        u32 word = (pc - CODE_START) / 4;
        u32 after;
        u32 code;
        u32 rs;
        u32 rt;
        u32 rd;
        u32 target;
        s32 immediate;

        if (returning && --returning == 0) {
            if (g_callCount > firstCall && g_calls[g_callCount - 1].from == pc) {
                PopCall();
            }
            if (pc == RETURN_ADDRESS) {
                return;
            }
        }
        if (word >= CODE_WORDS) {
            Stop(pc, "jump out of the code to", pc);
        }
        g_ran[word] = 1;
        if (g_kinds[word] != PLAIN) {
            const Function *function;

            switch (g_kinds[word]) {
            case ENTRY:
                EnterFunction(pc);
                if (pc == PLAN_TURN) {
                    /* It reads mover.cost unset. The port always has this value there, the original
                     * most often. */
                    *(u32 *)Translate(r[SP] + PLAN_TURN_COST, pc) = MATCH_SIDE;
                }
                break;
            case WAIT_HOOK:
                Port_Wait();
                break;
            case UPDATE_HOOK:
                Port_Update();
                break;
            case LIBRARY:
                function = FindFunction(pc);
                target = r[RA];
                if (pc == INIT_GEOM) {
                    Coprocessor_Write(61, 0x155);
                    Coprocessor_Write(62, 0x100);
                    Coprocessor_Write(58, 1000);
                    Coprocessor_Write(59, -4194);
                    Coprocessor_Write(60, 0x1400000);
                    Coprocessor_Write(56, 0);
                    Coprocessor_Write(57, 0);
                } else if (strcmp(function->name, "setjmp") == 0) {
                    g_callCount--; /* it returns twice, so it has no place in the list */
                    SetJump((u32 *)Translate(r[A0], pc));
                    pc = target;
                    next = pc + 4;
                    continue;
                } else if (strcmp(function->name, "longjmp") == 0) {
                    LongJump((const u32 *)Translate(r[A0], pc), r[A1]);
                    pc = r[RA];
                    next = pc + 4;
                    continue;
                } else {
                    CallLibrary(function);
                }
                pc = target;
                next = pc + 4;
                returning = 1;
                continue;
            }
        }
        code = *(const u32 *)pc;
        rs = code >> 21 & 31;
        rt = code >> 16 & 31;
        rd = code >> 11 & 31;
        immediate = (s16)code;
        after = next + 4;

#define BRANCH(condition)                      \
    do {                                       \
        if (condition) {                       \
            after = pc + 4 + (immediate << 2); \
        }                                      \
    } while (0)
#define ADDRESS(size)                                   \
    ({                                                  \
        target = r[rs] + immediate;                     \
        if (target & ((size) - 1)) {                    \
            Stop(pc, "address not aligned", target);    \
        }                                               \
        Translate(target, pc);                          \
    })

        if (g_isTrial && ((code >> 26 >= 32 && code >> 26 < 40) || code >> 26 == 50)) {
            static const u8 sizes[] = {1, 2, 4, 4, 1, 2, 4, 4};

            Vary_NoteRead(r[rs] + immediate, sizes[code >> 26 & 7], pc);
        }
        switch (code >> 26) {
        case 0:
            switch (code & 63) {
            case 0: r[rd] = r[rt] << (code >> 6 & 31); break;
            case 2: r[rd] = r[rt] >> (code >> 6 & 31); break;
            case 3: r[rd] = (s32)r[rt] >> (code >> 6 & 31); break;
            case 4: r[rd] = r[rt] << (r[rs] & 31); break;
            case 6: r[rd] = r[rt] >> (r[rs] & 31); break;
            case 7: r[rd] = (s32)r[rt] >> (r[rs] & 31); break;
            case 8: /* jr */
                after = r[rs];
                if (rs == RA) {
                    returning = 2;
                }
                break;
            case 9: /* jalr */
                after = r[rs];
                r[rd] = pc + 8;
                PushCall(after, pc + 8, pc);
                break;
            case 13: Stop(pc, "break", code >> 6); break;
            case 16: r[rd] = g_cpu.hi; break;
            case 17: g_cpu.hi = r[rs]; break;
            case 18: r[rd] = g_cpu.lo; break;
            case 19: g_cpu.lo = r[rs]; break;
            case 24: {
                s64 product = (s64)(s32)r[rs] * (s32)r[rt];

                g_cpu.lo = product;
                g_cpu.hi = product >> 32;
                break;
            }
            case 25: {
                u64 product = (u64)r[rs] * r[rt];

                g_cpu.lo = product;
                g_cpu.hi = product >> 32;
                break;
            }
            case 26:
                if (r[rt] == 0) {
                    g_cpu.lo = (s32)r[rs] < 0 ? 1 : -1;
                    g_cpu.hi = r[rs];
                } else if (r[rs] == 0x80000000 && r[rt] == 0xFFFFFFFF) {
                    g_cpu.lo = r[rs];
                    g_cpu.hi = 0;
                } else {
                    g_cpu.lo = (s32)r[rs] / (s32)r[rt];
                    g_cpu.hi = (s32)r[rs] % (s32)r[rt];
                }
                break;
            case 27:
                g_cpu.lo = r[rt] == 0 ? 0xFFFFFFFF : r[rs] / r[rt];
                g_cpu.hi = r[rt] == 0 ? r[rs] : r[rs] % r[rt];
                break;
            case 32:
            case 33: r[rd] = r[rs] + r[rt]; break;
            case 34:
            case 35: r[rd] = r[rs] - r[rt]; break;
            case 36: r[rd] = r[rs] & r[rt]; break;
            case 37: r[rd] = r[rs] | r[rt]; break;
            case 38: r[rd] = r[rs] ^ r[rt]; break;
            case 39: r[rd] = ~(r[rs] | r[rt]); break;
            case 42: r[rd] = (s32)r[rs] < (s32)r[rt]; break;
            case 43: r[rd] = r[rs] < r[rt]; break;
            default: Stop(pc, "unknown instruction", code);
            }
            break;
        case 1:
            target = r[rs];
            if (rt & 16) {
                Stop(pc, "unexpected instruction", code); /* a call relative to here: not used */
            }
            BRANCH(rt & 1 ? (s32)target >= 0 : (s32)target < 0);
            break;
        case 2: /* j */
            after = (pc & 0xF0000000) | (code & 0x3FFFFFF) << 2;
            break;
        case 3: /* jal */
            after = (pc & 0xF0000000) | (code & 0x3FFFFFF) << 2;
            r[RA] = pc + 8;
            PushCall(after, pc + 8, pc);
            break;
        case 4: BRANCH(r[rs] == r[rt]); break;
        case 5: BRANCH(r[rs] != r[rt]); break;
        case 6: BRANCH((s32)r[rs] <= 0); break;
        case 7: BRANCH((s32)r[rs] > 0); break;
        case 8:
        case 9: r[rt] = r[rs] + immediate; break;
        case 10: r[rt] = (s32)r[rs] < immediate; break;
        case 11: r[rt] = r[rs] < (u32)immediate; break;
        case 12: r[rt] = r[rs] & (u16)code; break;
        case 13: r[rt] = r[rs] | (u16)code; break;
        case 14: r[rt] = r[rs] ^ (u16)code; break;
        case 15: r[rt] = code << 16; break;
        case 18:
            if (code >> 25 & 1) {
                Coprocessor_Run(code & 0x1FFFFFF);
            } else if (rs == 0) {
                r[rt] = Coprocessor_Read(rd);
            } else if (rs == 2) {
                r[rt] = Coprocessor_Read(32 + rd);
            } else if (rs == 4) {
                Coprocessor_Write(rd, r[rt]);
            } else if (rs == 6) {
                Coprocessor_Write(32 + rd, r[rt]);
            } else {
                Stop(pc, "unknown instruction", code);
            }
            break;
        case 32: r[rt] = *(s8 *)ADDRESS(1); break;
        case 33: r[rt] = *(s16 *)ADDRESS(2); break;
        case 34: { /* lwl */
            target = r[rs] + immediate;
            u32 value = *(u32 *)Translate(target & ~3, pc);
            u32 shift = 24 - (target & 3) * 8;

            r[rt] = value << shift | (shift ? r[rt] & ((1u << shift) - 1) : 0);
            break;
        }
        case 35: r[rt] = *(u32 *)ADDRESS(4); break;
        case 36: r[rt] = *(u8 *)ADDRESS(1); break;
        case 37: r[rt] = *(u16 *)ADDRESS(2); break;
        case 38: { /* lwr */
            target = r[rs] + immediate;
            u32 value = *(u32 *)Translate(target & ~3, pc);
            u32 shift = (target & 3) * 8;

            r[rt] = value >> shift | (shift ? r[rt] & ~(0xFFFFFFFF >> shift) : 0);
            break;
        }
        case 40: *(u8 *)ADDRESS(1) = r[rt]; Store(target, pc); break;
        case 41: *(u16 *)ADDRESS(2) = r[rt]; Store(target, pc); break;
        case 42: { /* swl */
            u32 shift;
            u32 *place;

            target = r[rs] + immediate;
            place = (u32 *)Translate(target & ~3, pc);
            shift = 24 - (target & 3) * 8;
            *place = r[rt] >> shift | (shift ? *place & ~(0xFFFFFFFF >> shift) : 0);
            Store(target, pc);
            break;
        }
        case 43: *(u32 *)ADDRESS(4) = r[rt]; Store(target, pc); break;
        case 46: { /* swr */
            u32 shift;
            u32 *place;

            target = r[rs] + immediate;
            place = (u32 *)Translate(target & ~3, pc);
            shift = (target & 3) * 8;
            *place = r[rt] << shift | (shift ? *place & ((1u << shift) - 1) : 0);
            Store(target, pc);
            break;
        }
        case 50: Coprocessor_Write(rt, *(u32 *)ADDRESS(4)); break;
        case 58: *(u32 *)ADDRESS(4) = Coprocessor_Read(rt); Store(target, pc); break;
        default: Stop(pc, "unknown instruction", code);
        }
        r[ZERO] = 0;
        if (r[SP] < g_lowestStack && r[SP] >= RAM_START) {
            g_lowestStack = r[SP];
        } else if (r[SP] < g_lowestScratchStack && r[SP] >= SCRATCH_START && r[SP] < SCRATCH_END) {
            g_lowestScratchStack = r[SP];
        }
        pc = next;
        next = after;
    }
}

u32 Interpreter_Call(u32 address, u32 stack, const u32 *arguments)
{
    Cpu saved = g_cpu;
    u32 result;

    memcpy(g_cpu.r + A0, arguments, 4 * 4);
    g_cpu.r[SP] = stack;
    g_cpu.r[GP] = GP_VALUE;
    g_cpu.r[RA] = RETURN_ADDRESS;
    PushCall(address, RETURN_ADDRESS, address);
    Run(address);
    result = g_cpu.r[V0];
    g_cpu = saved;
    return result;
}

/* A library calls a function that the original's code gave to it (see HandleBadAccess). */
static u32 CallHandler(u32 a, u32 b, u32 c, u32 d)
{
    static s32 depth;
    u32 arguments[4] = {a, b, c, d};
    u32 result;

    result = Interpreter_Call(g_handler, (u32)g_hostMemory + HOST_SIZE - 64 - depth++ * 0x800, arguments);
    depth--;
    return result;
}

/*
 * The original's code is not executable here, so a jump to it ends in this signal. It goes on in the
 * interpreter, or in the port's version of that function when a single call is being checked.
 */
static void HandleBadAccess(int signal, siginfo_t *info, void *data)
{
    ucontext_t *context = data;
    greg_t *registers = context->uc_mcontext.gregs;
    const Function *function = FindFunction(registers[REG_EIP]);

    if (function != NULL && function->native != NULL) {
        if (g_isOriginal) {
            g_handler = function->address;
            registers[REG_EIP] = (greg_t)CallHandler;
        } else {
            registers[REG_EIP] = (greg_t)function->native;
        }
        return;
    }
    function = FindNativeAround(registers[REG_EIP]);
    printf("%s crashed (signal %d) at eip %08x, in or after %s, address %p\n",
           g_isOriginal ? "the original's side" : "the port", signal, (u32)registers[REG_EIP],
           function ? function->name : "?", info->si_addr);
    if (g_isOriginal) {
        Interpreter_ShowCalls();
    }
    _exit(3);
}

/* Finds the places where the port has WAIT_TICK and LET_TICKS_PASS: see include/scratch.h. */
static void FindHooks(void)
{
    u32 searchTicks = 0;
    s32 waits = 0;
    s32 updates = 0;
    u32 i;

    for (i = 0; i < g_variableCount; i++) {
        if (strcmp(g_variables[i].name, "g_searchTicks") == 0) {
            searchTicks = g_variables[i].address;
        }
    }
    for (i = 4; i < CODE_WORDS - 8; i++) {
        const u32 *code = (const u32 *)CODE_START + i;
        s32 j;

        /* lui x, 0x1F80; lw y, TICKS(x) */
        if ((code[0] & 0xFFE0FFFF) != 0x3C001F80 || (code[1] & 0xFC00FFFF) != (0x8C000000 | TICKS)) {
            continue;
        }
        for (j = 2; j < 8; j++) {
            u32 kind = code[j] >> 26;

            if ((kind == 4 || kind == 5) && (s16)code[j] == -(j + 1)) {
                g_kinds[i] = WAIT_HOOK; /* a loop that starts here and only looks at the ticks */
                waits++;
            }
        }
        for (j = -3; j < 5; j++) { /* lw z, g_searchTicks($gp) */
            if ((code[j] & 0xFFE0FFFF) == (0x8F800000 | (u16)(searchTicks - GP_VALUE))) {
                g_kinds[i] = UPDATE_HOOK;
                updates++;
            }
        }
    }
    if (waits == 0 || updates != 3) {
        Reference_Fail("found %d loops that wait and %d calls of CHECK_TIME", waits, updates);
    }
}

void Interpreter_Init(void)
{
    struct sigaction action = {.sa_sigaction = HandleBadAccess, .sa_flags = SA_SIGINFO | SA_NODEFER};
    u32 i;

    for (i = 0; i < g_functionCount; i++) {
        const Function *function = &g_functions[i];

        g_kinds[(function->address - CODE_START) / 4] =
            function->isLibrary || function->address == INIT_GEOM ? LIBRARY : ENTRY;
    }
    FindHooks();
    sigaction(SIGSEGV, &action, NULL);
    sigaction(SIGBUS, &action, NULL);
    sigaction(SIGFPE, &action, NULL);
    sigaction(SIGILL, &action, NULL);
}
