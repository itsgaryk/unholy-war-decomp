#ifndef REFERENCE_H
#define REFERENCE_H

/*
 * Runs the original's machine code next to the port and compares the two. README.md explains how.
 */
#include "port.h"

#define RAM_START 0x80000000
#define RAM_END 0x80200000
#define SCRATCH_START 0x1F800000
#define SCRATCH_END 0x1F800400
#define CODE_START 0x8001D054
#define CODE_END 0x800C59A0
#define CODE_WORDS ((CODE_END - CODE_START) / 4)

/* Where the original's boot code puts the stack. */
#define STACK_TOP 0x801FFFF0

/* tables.c, written by tables.py */
typedef struct {
    u32 address; /* in the original */
    const char *name;
    void *native; /* the port's function, or NULL */
    s32 isLibrary; /* the port's version replaces one of Sony's: the original's code calls it too */
    s32 result; /* size in bytes, below 0 if it has a sign, 0 for none */
    s32 argumentCount;
} Function;

typedef struct {
    u32 address;
    const char *name;
} Variable;

extern const Function g_functions[]; /* by address */
extern const u32 g_functionCount;
extern const Variable g_variables[];
extern const u32 g_variableCount;

/* interpreter.c */
enum { ZERO, AT, V0, V1, A0, A1, A2, A3, GP = 28, SP, FP, RA };

typedef struct {
    u32 r[32];
    u32 hi;
    u32 lo;
} Cpu;

extern Cpu g_cpu;
extern s32 g_isOriginal; /* this process runs the original's code */
extern u32 g_lowestStack; /* how far down the original's stack has reached */
extern u32 g_lowestScratchStack; /* the same for the times when it is in the scratchpad */

void Interpreter_Init(void);
u32 Interpreter_Call(u32 address, u32 stack, const u32 *arguments); /* the first four */
const char *Interpreter_GetPlace(u32 address); /* "function+0x12", for one or two places at a time */
u32 Interpreter_GetWriter(u32 address); /* the instruction that last wrote there */
void Interpreter_ShowCalls(void);
void Interpreter_ShowCoverage(const char *name);
void Interpreter_ShowTotalCoverage(void);
void Interpreter_MergeCoverage(const char *path);
const u8 *Interpreter_GetRan(void); /* for each instruction, if it ran */
void Interpreter_ClearRan(void);
void Interpreter_AddRan(const u8 *ran);
void *Reference_GetHostMemory(void); /* a page outside the game's memory that both sides may use */

/* coprocessor.c */
void Coprocessor_Run(u32 command);
u32 Coprocessor_Read(s32 index); /* 0 to 31: data registers, 32 to 63: control registers */
void Coprocessor_Write(s32 index, u32 value);
void Coprocessor_GiveToPort(void); /* sets the registers of port/gte.c to the same */
void Coprocessor_TakeFromPort(u32 *to); /* reads those: 64 numbers, as from Coprocessor_Read */

/* match.c */
extern s32 g_computerPlays;
void Match_Update(void);
void Match_ShowEnd(void);

/* compare.c: see also compare.h */
const Function *FindFunction(u32 address); /* the one that starts there, or NULL */
const Function *FindFunctionAround(u32 address);
const Function *FindNativeFunction(u32 address);
const Function *FindNativeAround(u32 address);
const Function *FindFunctionByName(const char *name);

/* calls.c: single calls, original against port */
extern s32 g_checksCalls;

void Calls_Select(const char *names); /* with commas between them, or "all" */
void Calls_Start(u32 maxChecks);
void Calls_VaryAt(const char *name);
s32 Calls_Enter(const Function *function); /* returns the check's number, or -1 */
void Calls_Leave(s32 check, u32 result);
void Calls_Drop(s32 check); /* the call ended with a longjmp */
s32 Calls_ShowResults(s32 all); /* returns how many functions differ */

typedef struct {
    s32 differs;
    s32 resultDiffers; /* but nothing else */
    s32 coprocessorDiffers; /* but nothing else */
} TrialResult;

void Calls_StartTrial(const Function *function, s32 checksAll); /* or only this one */
void Calls_GetTrialResult(const Function *function, TrialResult *result);

/* vary.c: single calls again, with altered values */
extern s32 g_isTrial;
extern u32 g_trialCount; /* for each call; 0 without --vary */

void Vary_Start(u32 trials, u32 seed); /* 0: only one, with the changes of Vary_Replay */
void Vary_Replay(const char *changes); /* all trials begin with these */
void Vary_Call(const Function *function);
void Vary_NoteRead(u32 address, s32 size, u32 pc);
void Vary_LimitTime(s32 milliseconds); /* ends this process after so much computing */
s32 Vary_ShowResults(void);

/* host.c */
void Script_Load(const char *path);
void Script_SetRandom(u32 seed);

/* reference.c */
void Reference_Sync(void); /* both sides are at the same place */
s32 Reference_IsCallCheckTime(void);
u32 Reference_GetTick(void);
void Reference_ReopenFiles(void); /* after a fork */
void Reference_Fail(const char *format, ...) __attribute__((format(printf, 1, 2), noreturn));

#endif
