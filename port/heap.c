/*
 * The heap of Sony's library (InitHeap3, malloc3, free3), from its machine code. It has to give out the
 * same addresses as the original, so that the game's memory can be compared with it.
 *
 * It is the well-known ring of free blocks, ordered by address. Sizes count headers of 8 bytes.
 */
#include "port.h"
#include "sdk.h"

typedef struct HeapBlock {
    struct HeapBlock *next; /* free block */
    s32 size; /* with this header */
} HeapBlock;

extern HeapBlock *D_800DDC98; /* where the next search starts */

#define g_freeBlocks D_800DDC98

void InitHeap3(void *head, u32 size)
{
    HeapBlock *first = head;
    HeapBlock *end;

    if (head == NULL || size == 0) {
        return;
    }
    size &= ~7;
    end = (HeapBlock *)((u8 *)head + size) - 1;
    end->next = first;
    end->size = 0;
    first->next = end;
    first->size = (size + 7) / 8 - 1;
    g_freeBlocks = first;
}

void *malloc3(u32 size)
{
    HeapBlock *before;
    HeapBlock *block;
    s32 count;

    if (size == 0) {
        return NULL;
    }
    count = (size + 7) / 8 + 1;
    before = g_freeBlocks;
    for (block = before->next; block->size < count; before = block, block = block->next) {
        if (block == g_freeBlocks) {
            return NULL;
        }
    }
    if (block->size == count) {
        before->next = block->next;
    } else {
        /* The end of the block is given out. */
        block->size -= count;
        block += block->size;
        block->size = count;
    }
    g_freeBlocks = before;
    return block + 1;
}

void free3(void *data)
{
    HeapBlock *block = (HeapBlock *)data - 1;
    HeapBlock *before = g_freeBlocks;

    while (!(before < block && block < before->next)) {
        if (before >= before->next && (before < block || block < before->next)) {
            break;
        }
        before = before->next;
    }
    /* A block of size 0 is the end of the heap and stays by itself. */
    if (block + block->size == before->next && before->next->size != 0) {
        block->size += before->next->size;
        block->next = before->next->next;
    } else {
        block->next = before->next;
    }
    if (before + before->size == block) {
        before->size += block->size;
        before->next = block->next;
    } else {
        before->next = block;
    }
    g_freeBlocks = before;
}
