/*
 * The console's memory at its original addresses. The game's variables are linked there, its files
 * hold addresses, and its code turns addresses into numbers and back, so all of it has to be at the
 * same place. This is the only file that knows where.
 */
#ifndef _WIN32
#define _GNU_SOURCE /* dl_iterate_phdr */
#endif
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <link.h>
#include <sys/mman.h>
#endif

#include "port.h"
#include "disc.h"

#define RAM ((u8 *)0x80000000)
#define RAM_SIZE 0x200000
#define SCRATCHPAD_MEMORY ((u8 *)0x1F800000)
#define SCRATCHPAD_SIZE 0x1000 /* 1 KB on the console, one page here */

/* The start of an executable for the console; the rest is not needed. */
typedef struct {
    char key[8];
    u32 unused[2];
    u32 start;
    u32 gp;
    u32 address;
    u32 size;
} ExeHeader;

#define EXE_PATH "\\CERBERUS.EXE;1"
#define EXE_SIZE 0x10D000
#define EXE_ADDRESS 0x80018800
#define EXE_CRC 0x896197D2 /* of the American version, SLUS-00676 */

static s32 ReserveAt(u8 *address, u32 size)
{
#ifdef _WIN32
    return VirtualAlloc(address, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE) == address;
#else
    return mmap(address, size, PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) == address;
#endif
}

/* The console can write to everything, and the game does: to show a name on two lines it puts a 0
 * into the string constant for a moment. Here constants are read-only until this has run. */
#ifdef _WIN32
static s32 UnlockConstants(void)
{
    u8 *program = (u8 *)GetModuleHandle(NULL);
    IMAGE_NT_HEADERS *headers =
        (IMAGE_NT_HEADERS *)(program + ((IMAGE_DOS_HEADER *)program)->e_lfanew);
    IMAGE_SECTION_HEADER *section = IMAGE_FIRST_SECTION(headers);
    DWORD before;
    s32 i;

    for (i = 0; i < headers->FileHeader.NumberOfSections; i++, section++) {
        if (memcmp(section->Name, ".rdata", 7) == 0) {
            return VirtualProtect(program + section->VirtualAddress, section->Misc.VirtualSize,
                                  PAGE_READWRITE, &before);
        }
    }
    return 0;
}
#else
static int UnlockSegments(struct dl_phdr_info *program, size_t size, void *result)
{
    s32 i;

    for (i = 0; i < program->dlpi_phnum; i++) {
        const ElfW(Phdr) *segment = &program->dlpi_phdr[i];
        u32 start = program->dlpi_addr + segment->p_vaddr;
        u32 page = start & ~0xFFF;

        if (segment->p_type == PT_LOAD && segment->p_flags == PF_R &&
            mprotect((void *)page, start + segment->p_memsz - page, PROT_READ | PROT_WRITE) != 0) {
            return 1;
        }
    }
    *(s32 *)result = 1;
    return 1; /* the first one is the program itself, the others are its libraries */
}

static s32 UnlockConstants(void)
{
    s32 result = 0;

    dl_iterate_phdr(UnlockSegments, &result);
    return result;
}
#endif

/* First thing in the program, before a library or a thread can take the place. */
void Memory_Reserve(void)
{
    if (!ReserveAt(RAM, RAM_SIZE) || !ReserveAt(SCRATCHPAD_MEMORY, SCRATCHPAD_SIZE)) {
        Port_Fail("Another program's code is where the game needs its memory (0x80000000).\n"
                  "This can come from an overlay, a recorder or an antivirus program. Close it and "
                  "try again.");
    }
    if (!UnlockConstants()) {
        Port_Fail("The system does not let the game write to its own memory.");
    }
}

s32 Memory_IsGame(const void *address)
{
    const u8 *place = address;

    return (place >= RAM && place < RAM + RAM_SIZE) ||
           (place >= SCRATCHPAD_MEMORY && place < SCRATCHPAD_MEMORY + SCRATCHPAD_SIZE);
}

static u32 GetCrc(const u8 *data, u32 size)
{
    u32 crc = 0xFFFFFFFF;
    s32 bit;

    while (size--) {
        crc ^= *data++;
        for (bit = 0; bit < 8; bit++) {
            crc = (crc >> 1) ^ (0xEDB88320 & -(crc & 1));
        }
    }
    return ~crc;
}

/* The same for each run with the same input and --fixed-clock. Holds addresses of functions, so another
 * build has another one. */
u32 Memory_GetChecksum(void)
{
    return GetCrc(RAM, RAM_SIZE) ^ GetCrc(SCRATCHPAD_MEMORY, SCRATCHPAD_SIZE);
}

void Memory_LoadGame(void)
{
    static u8 file[EXE_SIZE];
    ExeHeader *header = (ExeHeader *)file;
    s32 sector;
    u32 size;

    if (!Disc_FindFile(EXE_PATH, &sector, &size)) {
        Port_Fail("%s\n\nThis is not a disc image of The Unholy War. The game needs the American "
                  "version (SLUS-00676).\n\nTo choose another file, start the game again (delete unholy-war.ini "
                  "if it doesn't ask).",
                  g_options.disc);
    }
    if (size != EXE_SIZE || !Disc_Read(sector, EXE_SIZE / SECTOR_SIZE, file) || GetCrc(file, EXE_SIZE) != EXE_CRC ||
        header->address != EXE_ADDRESS || header->size != EXE_SIZE - SECTOR_SIZE) {
        Port_Fail("%s\n\nThis disc image is another version of The Unholy War, or it is damaged or "
                  "changed. Only the American version (SLUS-00676) works.",
                  g_options.disc);
    }
    memset(RAM, 0, RAM_SIZE);
    memset(SCRATCHPAD_MEMORY, 0, SCRATCHPAD_SIZE);
    memcpy((void *)EXE_ADDRESS, file + SECTOR_SIZE, EXE_SIZE - SECTOR_SIZE);
    Memory_ReplaceFunctions();
}
