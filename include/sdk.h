#ifndef SDK_H
#define SDK_H

#include "types.h"

/* The parts of Sony's PSY-Q 4.2 library that the game uses, declared from their documented
 * interfaces. The library itself is linked from the original executable. */

/* libapi */
typedef struct {
    u32 pc0;
    u32 gp0;
    u32 t_addr;
    u32 t_size;
    u32 d_addr;
    u32 d_size;
    u32 b_addr;
    u32 b_size;
    u32 s_addr;
    u32 s_size;
    u32 sp;
    u32 fp;
    u32 gp;
    u32 ret;
    u32 base;
} EXEC;

typedef struct {
    char key[8];
    u32 text;
    u32 data;
    EXEC exec;
    char title[60];
} XF_HDR;

s32 EnterCriticalSection(void);
void ExitCriticalSection(void);
s32 Exec(EXEC *exec, s32 argc, char **argv);

/* libetc */
s32 ResetCallback(void);
s32 StopCallback(void);
s32 VSync(s32 mode);
s32 VSyncCallback(void (*func)(void));

/* libcd */
typedef struct {
    u8 minute;
    u8 second;
    u8 sector;
    u8 track;
} CdlLOC;

typedef struct {
    CdlLOC pos;
    u32 size;
    char name[16];
} CdlFILE;

#define CdlSetloc 0x02

#define CdlComplete 0x02
#define CdlDiskError 0x05

#define CdlModeSpeed 0x80

s32 CdInit(void);
s32 CdReset(s32 mode);
s32 CdSync(s32 mode, u8 *result);
s32 CdControl(u8 com, u8 *param, u8 *result);
CdlFILE *CdSearchFile(CdlFILE *file, char *name);
s32 CdRead(s32 sectors, u32 *buf, s32 mode);
s32 CdReadSync(s32 mode, u8 *result);
CdlLOC *CdIntToPos(s32 sector, CdlLOC *pos);
s32 CdPosToInt(CdlLOC *pos);

/* libspu */
#define SPU_ON 1

s32 SpuGetKeyStatus(u32 voice_bit);

#endif
