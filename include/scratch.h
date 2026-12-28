#ifndef SCRATCH_H
#define SCRATCH_H

#include "sdk.h"
#include "fixed.h"

/* A rotation without the translation of Sony's MATRIX. The first 20 bytes of the two are the same. */
typedef struct {
    s16 m[3][3];
} RotMatrix;

#define SET_IDENTITY(matrix)                    \
    do {                                        \
        *(s32 *)&(matrix)->m[0][0] = 0x1000;    \
        *(s32 *)&(matrix)->m[1][1] = 0x1000;    \
        *(s32 *)&(matrix)->m[0][2] = 0;         \
        *(s32 *)&(matrix)->m[2][0] = 0;         \
        (matrix)->m[2][2] = 0x1000;             \
    } while (0)

/* The game's globals in the 1 KB of fast memory at 0x1F800000. */
typedef struct {
    u32 time; /* g_time */
    void *lights[4]; /* the lights in use, ended by NULL */
    s32 unk14;
    RotMatrix lightDirections; /* the direction of each light, with its strength */
    u8 unk2A[0x2A];
    SVECTOR unk54;
    u8 unk5C[0x28]; /* g_rotationX and g_rotationY */
    u8 unk84[0x20];
    s32 unkA4;
    s32 partColors; /* Name guessed. Where the part being drawn keeps its colours (model_draw) */
    s32 unkAC;
    u8 unkB0[8]; /* g_flags and g_flags2 */
    u8 activeLightCount; /* of g_activeLights */
    u8 totalLightCount; /* those, and the nearby ones (AddNearbyLights) */
    s16 unkBA; /* g_unkBA */
    u8 unkBC[0xC];
    void *scratchStack; /* $sp, while the stack is in this memory (UpdateObjects) */
    u8 unkCC[0x40];
    SVECTOR normal; /* result of NormalizeToScratch */
    u8 unk114[4];
    SVECTOR shadowCenter; /* shadows are flat at vy and are scaled by pad from here */
    u8 unk120[8]; /* g_eyeDirection */
    u32 *orderingTable;
    void *nextPrim; /* where the next drawing packet goes */
    volatile u32 ticks; /* counted up by an interrupt, and waited on in loops */
    void *corners; /* of the face that SubdivideNearFace looks at: ModelVertex *[4] */
    u32 flags; /* bit 17 of the coprocessor's FLAG for that face: a corner is too near */
    u32 code; /* the code of its packet */
    s32 done; /* the face is drawn after all */
    u32 nextTag; /* of the packet that is overwritten first, to put it back */
    u32 lastUv;  /* the upper halves of the packet's words with texture coordinates, */
    u32 firstUv; /* where the first two name the page and the palette */
    s32 splits;  /* how many times SubdivideFlatFace and the like have called themselves */
    void *savedStack; /* $sp during that call */
} Scratch;

/* Two ways to the same memory. SCRATCHPAD gives the plain `lui`, `lw 0xB0` form, and a second `lui`
 * for the store of a read-modify-write. g_scratch puts the address in a register first. */
#define SCRATCHPAD ((Scratch *)0x1F800000)

/* Nothing interrupts the game in the port, so the ticks are counted only in Sony's functions and here:
 * WAIT_TICK in a loop that does nothing but wait for them, LET_TICKS_PASS in work that looks at them. */
#ifdef PORT
#include "port_wait.h"
#define WAIT_TICK() Port_Wait()
#define LET_TICKS_PASS() Port_Update()
#else
#define WAIT_TICK()
#define LET_TICKS_PASS()
#endif

/* For the port's pictures between two of the game (port/in_between.h). MARK_THING names the node or prop
 * that is drawn next, at g_viewPosition, or NULL for what doesn't move. COPY_POINT is for a corner of a
 * packet that is made from the x of one that was stored before and the y of another. */
#ifdef PORT
void Port_MarkThing(const void *node);
void Port_CopyPoint(void *to, const void *fromX, const void *fromY);
#define MARK_THING(node) Port_MarkThing(node)
#define COPY_POINT(to, fromX, fromY) Port_CopyPoint(to, fromX, fromY)
#else
#define MARK_THING(node)
#define COPY_POINT(to, fromX, fromY)
#endif

#ifdef PORT
#include "port_stack.h" /* the macros below, without moving the real stack */
#else
/* Moves the stack to the scratchpad and back. Inline assembly in the original too. */
#define USE_SCRATCH_STACK(saved)                       \
    __asm__ volatile("move %0,$29\n\tmove $29,%1" \
                     : "=&r"(saved)                    \
                     : "r"(SCRATCHPAD->scratchStack))
#define LEAVE_SCRATCH_STACK(saved) __asm__ volatile("move $29,%0" : : "r"(saved))

/* Where the stack ends now. */
#define GET_STACK(stack) __asm__ volatile("move %0,$29" : "=r"(stack))
#define SET_STACK(stack) __asm__ volatile("move $29,%0" : : "r"(stack))

/* The same around a call, with the old stack pointer kept in scratchStack. */
#define STACK_TO_SCRATCHPAD()                                                 \
    do {                                                                      \
        void *stack_;                                                         \
        __asm__ volatile("move %0,$29" : "=r"(stack_));                       \
        SCRATCHPAD->scratchStack = stack_;                                           \
        __asm__ volatile("move $29,%0" : : "r"(0x1F8003FC));                  \
    } while (0)
#define STACK_FROM_SCRATCHPAD()                                               \
    do {                                                                      \
        __asm__ volatile("move $29,%0" : : "r"(SCRATCHPAD->scratchStack));           \
        SCRATCHPAD->scratchStack = NULL;                                             \
    } while (0)

/* Back to the stack that scratchStack holds, for a call from code that runs on another one. */
#define STACK_TO_SAVED_SCRATCH()                                              \
    do {                                                                      \
        void *stack_;                                                         \
        __asm__ volatile("move %0,$29" : "=r"(stack_));                       \
        SCRATCHPAD->savedStack = stack_;                                      \
        __asm__ volatile("move $29,%0" : : "r"(SCRATCHPAD->scratchStack));           \
    } while (0)
#define STACK_FROM_SAVED_SCRATCH()                                            \
    __asm__ volatile("move $29,%0" : : "r"(SCRATCHPAD->savedStack))
#endif /* PORT */

extern Scratch g_scratch;

/* Words in the same memory that are variables of their own: the original never takes their address
 * or reaches one from another. */
extern u32 g_time;   /* 0x1F800000, compared with the times at which something ends */
extern s32 g_flags;  /* 0x1F8000B0, state of the whole game, tested everywhere */
extern s32 g_flags2; /* 0x1F8000B4 */
extern s16 g_unkBA;  /* 0x1F8000BA, -1 for a fight outside strategy mode? (UpdatePickupSpawns) */
extern void *g_scratchStack; /* 0x1F8000C8, SCRATCHPAD->scratchStack */

extern RotMatrix g_lightDirections; /* 0x1F80002C, a row for each light in use */
extern u8 *D_8001C26C; /* the part of the scratchpad that is free while a scene is drawn */

#endif
