#ifndef PORT_STACK_H
#define PORT_STACK_H

/*
 * The macros of include/scratch.h that move the stack to the scratchpad. That was only a trick for
 * speed, so the port leaves its stack alone, but two places use the free memory below it. They get
 * the addresses the stack had there in the original.
 */

/* $sp in DrawPartShadow: 152 bytes below the top, on each way there. */
#define SCRATCH_STACK_SHADOW ((u8 *)0x1F800364)

/* $sp when a face is cut (ClipNearFace): 224, 240 or 248 bytes below the top, depending on the
 * function. What is below holds the corners only during that call, so the lowest one does for all. */
#define SCRATCH_STACK_FACES ((void *)0x1F800304)

/* The game only tests if scratchStack is set, and never follows it. */
#define SCRATCH_STACK_MAIN ((void *)0x801FFF00)

#define USE_SCRATCH_STACK(saved) ((void)((saved) = NULL))
#define LEAVE_SCRATCH_STACK(saved) ((void)(saved))
#define GET_STACK(stack) ((void)((stack) = SCRATCH_STACK_SHADOW))
#define SET_STACK(stack) ((void)(stack))
#define STACK_TO_SCRATCHPAD() ((void)(SCRATCHPAD->scratchStack = SCRATCH_STACK_MAIN))
#define STACK_FROM_SCRATCHPAD() ((void)(SCRATCHPAD->scratchStack = NULL))
#define STACK_TO_SAVED_SCRATCH() ((void)(SCRATCHPAD->savedStack = SCRATCH_STACK_FACES))
#define STACK_FROM_SAVED_SCRATCH() ((void)0)

#endif
