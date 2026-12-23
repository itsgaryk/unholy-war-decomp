/*
 * The program: runs the port and the original side by side (lockstep), or checks single calls of the
 * original against the port. See README.md.
 */
#define _GNU_SOURCE
#include <fcntl.h>
#include <semaphore.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "reference.h"
#include "compare.h"
#include "disc.h"

#define RAM_SIZE (RAM_END - RAM_START)
#define SCRATCH_SIZE 0x1000 /* one page */
#define TICK_TIME 7812 /* microseconds */
#define PATIENCE 30 /* seconds without a sign of life from the port */
#define MAX_FOUND 12
#define MAX_WRITERS 256

int GameMain(int argc, s32 *argv);

/* Between the two processes of a lockstep run */
typedef struct {
    sem_t portReady;
    sem_t originalReady;
    u64 portTime;
    s32 stopped;
} Shared;

static Shared *g_shared;
static u8 *g_portRam; /* the port's memory, as the original's process sees it */
static u8 *g_portScratchpad;
static pid_t g_port;
static u32 g_syncs;
static u32 g_reports;

static u32 g_stopAfter = 5000; /* ticks */
static u32 g_fromTick;
static s32 g_keepGoing;
static s32 g_showsAll;
static const char *g_coverage;
static const char *g_coverageFile;
static clock_t g_start;

u32 Reference_GetTick(void)
{
    return Port_GetTime() / TICK_TIME;
}

s32 Reference_IsCallCheckTime(void)
{
    return Reference_GetTick() >= g_fromTick;
}

/* Each run begins with an empty memory card, and each process has its own. */
static char g_cards[] = "/tmp/reference-XXXXXX";

static void GetCardPath(char *path, size_t size, s32 isOriginal)
{
    snprintf(path, size, "%s/%s.mcd", g_cards, isOriginal ? "original" : "port");
}

static void RemoveCards(void)
{
    char path[64];
    s32 i;

    for (i = 0; i < 2; i++) {
        GetCardPath(path, sizeof(path), i);
        unlink(path);
    }
    rmdir(g_cards);
}

static void ChooseCard(void)
{
    char path[64];

    GetCardPath(path, sizeof(path), g_isOriginal);
    setenv("UNHOLY_WAR_CARD", path, 1);
}

void Reference_Fail(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf(" (tick %u, meeting %u)\n", Reference_GetTick(), g_syncs);
    if (g_port > 0) {
        kill(g_port, SIGKILL);
        waitpid(g_port, NULL, 0);
    }
    RemoveCards();
    exit(2);
}

static void __attribute__((noreturn)) Finish(void)
{
    s32 differs = g_reports != 0;
    char *name;
    char *names;

    Match_ShowEnd();
    if (g_port > 0) {
        kill(g_port, SIGKILL);
        waitpid(g_port, NULL, 0);
        printf("%u ticks, %u meetings: %s\n", Reference_GetTick(), g_syncs,
               differs ? "DIFFERENT" : "the same");
    }
    if (g_checksCalls) {
        differs |= Calls_ShowResults(g_showsAll) != 0;
        if (g_trialCount != 0) {
            differs |= Vary_ShowResults() != 0;
        }
    }
    if (g_coverageFile != NULL) {
        Interpreter_MergeCoverage(g_coverageFile);
    }
    if (g_coverage != NULL && strcmp(g_coverage, "all") == 0) {
        Interpreter_ShowTotalCoverage();
    } else if (g_coverage != NULL) {
        names = strdup(g_coverage);
        for (name = strtok(names, ","); name != NULL; name = strtok(NULL, ",")) {
            Interpreter_ShowCoverage(name);
        }
    }
    RemoveCards();
    printf("%.1f s of computing\n", (double)(clock() - g_start) / CLOCKS_PER_SEC);
    exit(differs);
}

static void WaitForPort(void)
{
    struct timespec until;
    s32 seconds;
    s32 status;

    for (seconds = 0;; seconds++) {
        clock_gettime(CLOCK_REALTIME, &until);
        until.tv_sec++;
        if (sem_timedwait(&g_shared->portReady, &until) == 0) {
            return;
        }
        if (waitpid(g_port, &status, WNOHANG) == g_port) {
            printf("the port has ended (status %x)\n", status);
            g_port = 0;
        } else if (seconds < PATIENCE) {
            continue;
        } else {
            printf("the port does not answer\n");
        }
        printf("the original has reached:\n");
        Interpreter_ShowCalls();
        Reference_Fail("stopped");
    }
}

/* Gives the port the original's value, so that the run can go on to the next difference. */
static void Repair(const Difference *difference)
{
    const Function *function = FindFunction(difference->original);
    u32 value = function != NULL && function->native != NULL ? (u32)function->native : difference->original;

    if (difference->address < RAM_START) {
        *(u32 *)(g_portScratchpad + difference->address - SCRATCH_START) = value;
    } else {
        *(u32 *)(g_portRam + difference->address - RAM_START) = value;
    }
}

static void Compare(void)
{
    static Difference found[RAM_SIZE / 4];
    static u32 writers[MAX_WRITERS];
    static s32 writerCount;
    Memory original = {(const u8 *)RAM_START, (const u8 *)SCRATCH_START};
    Memory port = {g_portRam, g_portScratchpad};
    StackRange ranges = {g_lowestStack, RAM_END, g_lowestScratchStack, SCRATCH_END};
    s32 count = Compare_Memory(original, port, &ranges, found, RAM_SIZE / 4);
    s32 shown = 0;
    s32 i;
    s32 j;

    for (i = 0; i < count; i++) {
        u32 writer = Interpreter_GetWriter(found[i].address);

        /* One report for each place in the code */
        for (j = 0; j < writerCount && writers[j] != writer; j++) {
        }
        if ((j == writerCount || !g_keepGoing) && shown < MAX_FOUND) {
            if (shown++ == 0) {
                printf("different at tick %u (meeting %u), %d words:\n", Reference_GetTick(), g_syncs, count);
                Interpreter_ShowCalls();
            }
            Compare_Show(&found[i]);
            if (j == writerCount && writerCount < MAX_WRITERS) {
                writers[writerCount++] = writer;
            }
        }
        if (g_keepGoing) {
            Repair(&found[i]);
        }
    }
    if (count != 0) {
        g_reports++;
        if (!g_keepGoing) {
            Finish();
        }
    }
}

/* Both sides come here each time that the game waits or asks one of Sony's functions if something is done. */
void Reference_Sync(void)
{
    static u32 comparedTick = -1;

    g_syncs++;
    if (g_shared == NULL) {
        if (g_isOriginal && Reference_GetTick() >= g_stopAfter) {
            Finish();
        }
        Match_Update();
        return;
    }
    if (!g_isOriginal) {
        g_shared->portTime = Port_GetTime();
        sem_post(&g_shared->portReady);
        while (sem_wait(&g_shared->originalReady) != 0) {
        }
        Match_Update();
        return;
    }
    WaitForPort();
    if (g_shared->portTime != Port_GetTime()) {
        printf("the two are not at the same place: the port's time is %llu, the original's %llu\n",
               g_shared->portTime, Port_GetTime());
        Interpreter_ShowCalls();
        g_reports++;
        Finish();
    }
    /* The computer player's search asks for the time often: once a tick is enough. */
    if (Reference_GetTick() != comparedTick) {
        comparedTick = Reference_GetTick();
        Compare();
    }
    if (Reference_GetTick() >= g_stopAfter) {
        Finish();
    }
    sem_post(&g_shared->originalReady);
    Match_Update();
}

static void *MapFile(s32 file, u32 offset, u32 size, void *address)
{
    void *memory = mmap(address, size, PROT_READ | PROT_WRITE, MAP_SHARED | (address ? MAP_FIXED : 0), file, offset);

    if (memory == MAP_FAILED) {
        Reference_Fail("can't share memory");
    }
    return memory;
}

/* Files stay shared after a fork, with their position. The new process needs its own. */
void Reference_ReopenFiles(void)
{
    s32 file;

    for (file = 3; file < 32; file++) {
        char path[32];
        struct stat status;
        s32 copy;

        if (fstat(file, &status) != 0 || !S_ISREG(status.st_mode)) {
            continue;
        }
        snprintf(path, sizeof(path), "/proc/self/fd/%d", file);
        copy = open(path, O_RDONLY);
        if (copy >= 0) {
            lseek(copy, lseek(file, 0, SEEK_CUR), SEEK_SET);
            dup2(copy, file);
            close(copy);
        }
    }
}

/* Splits into the two processes. The port's memory gets shared, at its place. */
static void StartPort(void)
{
    s32 file = memfd_create("port", 0);

    if (file < 0 || ftruncate(file, RAM_SIZE + SCRATCH_SIZE) != 0) {
        Reference_Fail("can't share memory");
    }
    g_shared = mmap(NULL, sizeof(Shared), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    sem_init(&g_shared->portReady, 1, 0);
    sem_init(&g_shared->originalReady, 1, 0);
    g_portRam = MapFile(file, 0, RAM_SIZE, NULL);
    g_portScratchpad = MapFile(file, RAM_SIZE, SCRATCH_SIZE, NULL);
    g_port = fork();
    if (g_port < 0) {
        Reference_Fail("fork failed");
    }
    if (g_port == 0) {
        prctl(PR_SET_PDEATHSIG, SIGKILL);
        g_isOriginal = 0;
        g_options.verbose = 0; /* the other process says it */
        MapFile(file, 0, RAM_SIZE, (void *)RAM_START);
        MapFile(file, RAM_SIZE, SCRATCH_SIZE, (void *)SCRATCH_START);
        close(file);
        Reference_ReopenFiles();
    }
}

/* The game's data with the original's addresses of functions, which Memory_LoadGame replaces */
static void RestoreFunctionAddresses(void)
{
    u32 *word;

    for (word = (u32 *)CODE_END; word < (u32 *)RAM_END; word++) {
        const Function *function = FindNativeFunction(*word);

        if (function != NULL) {
            *word = function->address;
        }
    }
}

static const char g_usage[] =
    "usage: reference [options] <disc image>\n"
    "Runs the game in the port and in the original's code, and compares the memory whenever it waits.\n"
    "  --stop-after N       end after N ticks (128 a second; 5000 without this)\n"
    "  --keep-going         after a difference, give the port the original's value and go on\n"
    "  --buttons FILE       buttons to press; lines of: blank, controller, names\n"
    "  --random-buttons N   press buttons by chance; N chooses which ones. An odd N never goes back in menus\n"
    "  --computer-plays     in a strategy match against the computer, let it play the other side, too\n"
    "  --check-calls NAMES  instead, compare each call of these functions (a,b,c or all)\n"
    "  --from-tick N        begin with that at tick N\n"
    "  --max-checks N       all of the first N calls of a function, then fewer and fewer (100)\n"
    "  --vary N             repeat each of those calls N times with altered arguments and memory\n"
    "  --vary-at NAME       do that when the original calls NAME, for functions that it does not call\n"
    "  --replay CHANGES     do one trial with these changes, as a report shows them;\n"
    "                       with --vary, all trials begin with them\n"
    "  --seed N             chooses what is altered\n"
    "  --show-all           list the functions without differences, too\n"
    "  --coverage NAMES     list the parts of these functions that the original did not run\n"
    "                       or, with all, the functions that it did not reach\n"
    "  --coverage-file FILE add what ran in the runs before, which FILE holds\n"
    "  --movies             play the movies: 110 seconds before the title, unless a button skips them\n"
    "  --verbose            say which library functions are not done yet\n";

int main(int argc, char **argv)
{
    /* As in port/main.c, but at an address that is the same on both sides. */
    s32 *args = Reference_GetHostMemory();
    const char *calls = NULL;
    u32 maxChecks = 100;
    u32 trials = 0;
    s32 replays = 0;
    u32 seed = 1;
    const char *varyAt = NULL;
    s32 i;

    setvbuf(stdout, NULL, _IOLBF, 0);
    g_start = clock();
    g_options.headless = 1;
    g_options.fixedClock = 1;
    g_options.noMovies = 1;
    g_isOriginal = 1;
    for (i = 1; i < argc; i++) {
        const char *option = argv[i];
        s32 hasValue = i + 1 < argc;

        if (strcmp(option, "--stop-after") == 0 && hasValue) {
            g_stopAfter = strtoul(argv[++i], NULL, 10);
        } else if (strcmp(option, "--keep-going") == 0) {
            g_keepGoing = 1;
        } else if (strcmp(option, "--buttons") == 0 && hasValue) {
            Script_Load(argv[++i]);
        } else if (strcmp(option, "--random-buttons") == 0 && hasValue) {
            Script_SetRandom(strtoul(argv[++i], NULL, 10));
        } else if (strcmp(option, "--computer-plays") == 0) {
            g_computerPlays = 1;
        } else if (strcmp(option, "--check-calls") == 0 && hasValue) {
            calls = argv[++i];
        } else if (strcmp(option, "--from-tick") == 0 && hasValue) {
            g_fromTick = strtoul(argv[++i], NULL, 10);
        } else if (strcmp(option, "--max-checks") == 0 && hasValue) {
            maxChecks = strtoul(argv[++i], NULL, 10);
        } else if (strcmp(option, "--vary") == 0 && hasValue) {
            trials = strtoul(argv[++i], NULL, 10);
        } else if (strcmp(option, "--vary-at") == 0 && hasValue) {
            varyAt = argv[++i];
        } else if (strcmp(option, "--seed") == 0 && hasValue) {
            seed = strtoul(argv[++i], NULL, 10);
        } else if (strcmp(option, "--replay") == 0 && hasValue) {
            Vary_Replay(argv[++i]);
            replays = 1;
        } else if (strcmp(option, "--show-all") == 0) {
            g_showsAll = 1;
        } else if (strcmp(option, "--coverage") == 0 && hasValue) {
            g_coverage = argv[++i];
        } else if (strcmp(option, "--coverage-file") == 0 && hasValue) {
            g_coverageFile = argv[++i];
        } else if (strcmp(option, "--movies") == 0) {
            g_options.noMovies = 0;
        } else if (strcmp(option, "--verbose") == 0) {
            g_options.verbose = 1;
        } else if (option[0] != '-' && g_options.disc == NULL) {
            g_options.disc = option;
        } else {
            fputs(g_usage, stderr);
            return 2;
        }
    }
    if (g_options.disc == NULL || maxChecks == 0) {
        fputs(g_usage, stderr);
        return 2;
    }
    if (mkdtemp(g_cards) == NULL) {
        Reference_Fail("can't make a directory for the memory cards");
    }
    Memory_Reserve();
    Disc_Open(g_options.disc);
    Memory_LoadGame();
    Interpreter_Init();
    if (calls != NULL) {
        Calls_Select(calls);
        Calls_Start(maxChecks);
        if (trials != 0 || replays) {
            Vary_Start(trials, seed);
            if (varyAt != NULL) {
                Calls_VaryAt(varyAt);
            }
        }
    } else {
        StartPort();
    }
    ChooseCard();
    args[0] = 0;
    args[1] = 60;
    while (1) {
        Memory_LoadGame();
        if (g_isOriginal) {
            const u32 arguments[4] = {2, (u32)args};

            RestoreFunctionAddresses();
            Interpreter_Call(FindFunctionByName("main")->address, STACK_TOP, arguments);
        } else {
            GameMain(2, args);
        }
        args[0] = 1;
    }
}
