/*
 * The console's memory at its original addresses. The game's variables are linked there, its files
 * hold addresses, and its code turns addresses into numbers and back, so all of it has to be at the
 * same place. This is the only file that knows where.
 */
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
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

/* First thing in the program, before a library or a thread can take the place. */
void Memory_Reserve(void)
{
    if (!ReserveAt(RAM, RAM_SIZE) || !ReserveAt(SCRATCHPAD_MEMORY, SCRATCHPAD_SIZE)) {
        Port_Fail("Another program's code is where the game needs its memory (0x80000000).\n"
                  "This can come from an overlay, a recorder or an antivirus program. Close it and "
                  "try again.");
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

    if (!Disc_FindFile(EXE_PATH, &sector, &size) || size != EXE_SIZE ||
        !Disc_Read(sector, EXE_SIZE / SECTOR_SIZE, file) || GetCrc(file, EXE_SIZE) != EXE_CRC ||
        header->address != EXE_ADDRESS || header->size != EXE_SIZE - SECTOR_SIZE) {
        Port_Fail("This is not a disc image of The Unholy War, American version (SLUS-00676).");
    }
    memset(RAM, 0, RAM_SIZE);
    memset(SCRATCHPAD_MEMORY, 0, SCRATCHPAD_SIZE);
    memcpy((void *)EXE_ADDRESS, file + SECTOR_SIZE, EXE_SIZE - SECTOR_SIZE);
    Memory_ReplaceFunctions();
}
