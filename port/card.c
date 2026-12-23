/*
 * The memory card library (Sony's libmcrd), as far as the game uses it. DECOMP-306.
 *
 * There is one card, in slot 1: the file memcard1.mcd next to the program. It is the plain 128 KB
 * image that PlayStation emulators use. A card that has no file yet is an empty, formatted one. The
 * environment variable UNHOLY_WAR_CARD names another file.
 *
 * On the console the card answers later, through a callback. Here each command is done at once and
 * the callback runs before the function returns. The file is read again for each command, and a
 * change is written to a second file which then takes the card's place, so that the card is never
 * half written.
 */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "port.h"
#include "card_screens.h"

#define FRAME_SIZE 128
#define BLOCK_SIZE 0x2000
#define BLOCKS 16 /* the first holds the directory */
#define CARD_BYTES (BLOCKS * BLOCK_SIZE)
#define NAME_LENGTH 20
#define PATH_LENGTH 1024

/* Results, with libmcrd's numbers. */
enum {
    MC_OK = 0,
    MC_NONE = 1,
    MC_BAD = 2, /* the file is no card image, or cannot be read or written */
    MC_UNFORMATTED = 4,
    MC_NO_FILE = 5,
    MC_EXISTS = 6,
    MC_FULL = 7
};

/* Commands that answer through the callback. */
enum { COMMAND_EXIST = 1, COMMAND_ACCEPT = 2, COMMAND_READ = 5, COMMAND_WRITE = 6 };

/* What a directory entry's block is. */
enum { BLOCK_FIRST = 0x51, BLOCK_MIDDLE = 0x52, BLOCK_LAST = 0x53, BLOCK_FREE = 0xA0 };

/* A frame of the directory, one for each block after the first. */
typedef struct {
    u32 state;
    u32 size; /* of the file in bytes, in its first block's entry */
    u16 next; /* the next block's number less 1, or 0xFFFF */
    char name[NAME_LENGTH + 1];
    u8 unused[96];
    u8 checksum;
} Entry;

_Static_assert(sizeof(Entry) == FRAME_SIZE, "a directory entry is one frame");

static u8 s_card[CARD_BYTES];
static s32 s_openBlock; /* the first block of the open file, 0: none */
static s32 s_command;
static s32 s_result;
static void (*s_callback)(u8, u8);

static Entry *GetEntry(s32 block)
{
    return (Entry *)(s_card + block * FRAME_SIZE);
}

/* Sets the last byte of a frame, which makes all of its bytes XOR to 0. */
static void SealFrame(u8 *frame)
{
    u8 sum = 0;
    s32 i;

    for (i = 0; i < FRAME_SIZE - 1; i++) {
        sum ^= frame[i];
    }
    frame[FRAME_SIZE - 1] = sum;
}

static void FormatImage(void)
{
    s32 i;

    memset(s_card, 0, sizeof(s_card));
    memcpy(s_card, "MC", 2);
    SealFrame(s_card);
    for (i = 1; i < BLOCKS; i++) {
        GetEntry(i)->state = BLOCK_FREE;
        GetEntry(i)->next = 0xFFFF;
        SealFrame((u8 *)GetEntry(i));
    }
    /* The list of broken sectors (none), their replacements and the unused frames. */
    for (i = 16; i < 36; i++) {
        u8 *frame = s_card + i * FRAME_SIZE;

        memset(frame, 0xFF, 4);
        memset(frame + 8, 0xFF, 2);
        SealFrame(frame);
    }
    memset(s_card + 36 * FRAME_SIZE, 0xFF, 27 * FRAME_SIZE);
    memcpy(s_card + 63 * FRAME_SIZE, s_card, FRAME_SIZE);
}

static const char *GetCardPath(void)
{
    static char path[PATH_LENGTH];
    const char *given;
    char *name;
    s32 length;

    if (path[0] != '\0') {
        return path;
    }
    given = getenv("UNHOLY_WAR_CARD");
    if (given != NULL && given[0] != '\0') {
        snprintf(path, sizeof(path), "%s", given);
        return path;
    }
#ifdef _WIN32
    length = GetModuleFileNameA(NULL, path, sizeof(path));
#else
    length = readlink("/proc/self/exe", path, sizeof(path) - 1);
#endif
    if (length < 0 || length >= (s32)sizeof(path)) {
        length = 0;
    }
    path[length] = '\0';
    name = path + length;
    while (name > path && name[-1] != '/' && name[-1] != '\\') {
        name--;
    }
    snprintf(name, sizeof(path) - (name - path), "memcard1.mcd");
    return path;
}

/* Reads the card of a slot into s_card. */
static s32 LoadCard(s32 port)
{
    FILE *file;
    size_t size;
    s32 more;

    if (port != 0) {
        return MC_NONE;
    }
    file = fopen(GetCardPath(), "rb");
    if (file == NULL) {
        /* Only a missing file is an empty card: one that cannot be opened is not to be replaced. */
        if (errno != ENOENT) {
            return MC_BAD;
        }
        FormatImage();
        return MC_OK;
    }
    size = fread(s_card, 1, sizeof(s_card), file);
    more = fgetc(file) != EOF;
    fclose(file);
    if (size != sizeof(s_card) || more) {
        return MC_BAD;
    }
    return memcmp(s_card, "MC", 2) == 0 ? MC_OK : MC_UNFORMATTED;
}

/* Writes s_card to the file. */
static s32 StoreCard(void)
{
    char temporary[PATH_LENGTH + 4];
    FILE *file;
    s32 ok;

    snprintf(temporary, sizeof(temporary), "%s.new", GetCardPath());
    file = fopen(temporary, "wb");
    if (file == NULL) {
        Port_Log("cannot write the memory card %s", temporary);
        return MC_BAD;
    }
    ok = fwrite(s_card, 1, sizeof(s_card), file) == sizeof(s_card) && fflush(file) == 0;
#ifdef _WIN32
    ok = ok && _commit(_fileno(file)) == 0;
    ok = fclose(file) == 0 && ok;
    ok = ok && MoveFileExA(temporary, GetCardPath(),
                           MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
#else
    ok = ok && fsync(fileno(file)) == 0;
    ok = fclose(file) == 0 && ok;
    ok = ok && rename(temporary, GetCardPath()) == 0;
#endif
    if (!ok) {
        Port_Log("cannot write the memory card %s", GetCardPath());
        remove(temporary);
        return MC_BAD;
    }
    return MC_OK;
}

/* The first block of a file, or 0. */
static s32 FindFile(const char *name)
{
    s32 i;

    for (i = 1; i < BLOCKS; i++) {
        if (GetEntry(i)->state == BLOCK_FIRST &&
            strncmp(GetEntry(i)->name, name, NAME_LENGTH) == 0) {
            return i;
        }
    }
    return 0;
}

/* Where a byte of the open file is in s_card, or NULL. */
static u8 *FindByte(s32 offset)
{
    s32 block = s_openBlock;
    s32 i;

    for (i = offset / BLOCK_SIZE; block != 0 && i > 0; i--) {
        u16 next = GetEntry(block)->next;

        block = next < BLOCKS - 1 ? next + 1 : 0;
    }
    return block != 0 ? s_card + block * BLOCK_SIZE + offset % BLOCK_SIZE : NULL;
}

/* Copies between the open file and memory. */
static s32 Transfer(void *buffer, s32 offset, s32 size, s32 write)
{
    u8 *bytes = buffer;
    s32 result;

    result = LoadCard(0);
    if (result != MC_OK) {
        return result;
    }
    if (offset < 0 || size < 0) {
        return MC_BAD;
    }
    while (size > 0) {
        u8 *at = FindByte(offset);
        s32 count = BLOCK_SIZE - offset % BLOCK_SIZE;

        if (at == NULL) {
            return MC_BAD;
        }
        if (count > size) {
            count = size;
        }
        if (write) {
            memcpy(at, bytes, count);
        } else {
            memcpy(bytes, at, count);
        }
        bytes += count;
        offset += count;
        size -= count;
    }
    return write ? StoreCard() : MC_OK;
}

/* Ends a command: the game hears of it through its callback, or asks with MemCardSync. */
static s32 Answer(s32 command, s32 result)
{
    s_command = command;
    s_result = result;
    if (s_callback != NULL) {
        s_callback(command, result);
    }
    return 1;
}

void MemCardInit(s32 shared)
{
}

void MemCardStart(void)
{
    s_openBlock = 0;
}

void MemCardStop(void)
{
    s_openBlock = 0;
}

void MemCardCallback(void (*callback)(u8, u8))
{
    s_callback = callback;
}

/* The last command and its result. Each command is over at once, so mode (wait or not) says
 * nothing. */
s32 MemCardSync(s32 mode, s32 *command, s32 *result)
{
    if (command != NULL) {
        *command = s_command;
    }
    if (result != NULL) {
        *result = s_result;
    }
    return 1;
}

s32 MemCardExist(s32 port)
{
    return Answer(COMMAND_EXIST, LoadCard(port));
}

/* The console answers once that a card is new. This one never is. */
s32 MemCardAccept(s32 port)
{
    return Answer(COMMAND_ACCEPT, LoadCard(port));
}

s32 MemCardOpen(s32 port, char *file, s32 mode)
{
    s32 result = LoadCard(port);

    s_openBlock = 0;
    if (result != MC_OK) {
        return result;
    }
    s_openBlock = FindFile(file);
    return s_openBlock != 0 ? MC_OK : MC_NO_FILE;
}

void MemCardClose(void)
{
    s_openBlock = 0;
}

s32 MemCardReadData(void *buffer, s32 offset, s32 size)
{
    return Answer(COMMAND_READ, Transfer(buffer, offset, size, 0));
}

void MemCardWriteData(void *buffer, s32 offset, s32 size)
{
    Answer(COMMAND_WRITE, Transfer(buffer, offset, size, 1));
}

s32 MemCardCreateFile(s32 port, char *name, s32 blocks)
{
    s32 slots[BLOCKS];
    s32 count = 0;
    s32 result = LoadCard(port);
    s32 i;

    if (result != MC_OK) {
        return result;
    }
    if (FindFile(name) != 0) {
        return MC_EXISTS;
    }
    for (i = 1; i < BLOCKS && count < blocks; i++) {
        if ((GetEntry(i)->state & 0xF0) == BLOCK_FREE) {
            slots[count++] = i;
        }
    }
    if (blocks < 1 || count < blocks) {
        return MC_FULL;
    }
    for (i = 0; i < blocks; i++) {
        Entry *entry = GetEntry(slots[i]);

        memset(entry, 0, sizeof(*entry));
        entry->state = i == 0 ? BLOCK_FIRST : i == blocks - 1 ? BLOCK_LAST : BLOCK_MIDDLE;
        entry->next = i < blocks - 1 ? slots[i + 1] - 1 : 0xFFFF;
        if (i == 0) {
            entry->size = blocks * BLOCK_SIZE;
            strncpy(entry->name, name, NAME_LENGTH);
        }
        SealFrame((u8 *)entry);
        memset(s_card + slots[i] * BLOCK_SIZE, 0, BLOCK_SIZE);
    }
    return StoreCard();
}

s32 MemCardFormat(s32 port)
{
    s32 result = LoadCard(port);

    if (result != MC_OK && result != MC_UNFORMATTED) {
        return result;
    }
    FormatImage();
    return StoreCard();
}

/* Whether a name fits a pattern with ? and *. */
static s32 Fits(const char *pattern, const char *name, s32 length)
{
    if (*pattern == '*') {
        return Fits(pattern + 1, name, length) ||
               (length > 0 && *name != '\0' && Fits(pattern, name + 1, length - 1));
    }
    if (length == 0 || *name == '\0') {
        return *pattern == '\0';
    }
    return (*pattern == '?' || *pattern == *name) && Fits(pattern + 1, name + 1, length - 1);
}

/* Lists up to max files whose names fit the pattern, after the first skip of them. */
s32 MemCardGetDirentry(s32 port, char *name, CardFile *files, s32 *count, s32 skip, s32 max)
{
    s32 result = LoadCard(port);
    s32 found = 0;
    s32 i;

    *count = 0;
    if (result != MC_OK) {
        return result;
    }
    for (i = 1; i < BLOCKS && *count < max; i++) {
        Entry *entry = GetEntry(i);
        CardFile *file;

        if (entry->state != BLOCK_FIRST || !Fits(name, entry->name, NAME_LENGTH) ||
            found++ < skip) {
            continue;
        }
        file = &files[(*count)++];
        memset(file, 0, sizeof(*file));
        memcpy(file->name, entry->name, NAME_LENGTH);
        file->attributes = entry->state & 0xF0;
        file->size = entry->size;
        file->head = i * (BLOCK_SIZE / FRAME_SIZE);
    }
    return MC_OK;
}
