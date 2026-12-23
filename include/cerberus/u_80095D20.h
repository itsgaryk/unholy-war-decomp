#ifndef U_80095D20_H
#define U_80095D20_H

#include "settings.h"
#include "types.h"

#define XY(x, y) (((y) << 16) | (x))

/* An entry of the memory card's directory. */
typedef struct {
    char name[20];
    s32 attributes;
    s32 size;
    void *next;
    s32 head;
    char system[4];
} CardFile;

typedef struct {
    u8 header[0x100];
    Settings settings;
    u8 unused[0x70];
} SaveFile;

extern char *D_800DE6CC;  /* name of the save file */
extern char D_800DE6FC[]; /* "*" */
extern s8 D_800E0AFA;     /* the player whose controller works the menus */

/* Unnamed library functions. */
void func_800C1470(s32 arg0);
void func_800C14BC(void);

s32 func_800C1554(s32 port);
s32 func_800C1770(s32 port);
s32 func_800C19F8(s32 port, char *file, s32 mode);
void func_800C1B28(void);
s32 func_800C1B70(void *buffer, s32 offset, s32 size);
s32 func_800C2398(s32 port, char *name, CardFile *files, s32 *count, s32 skip, s32 max);
s32 func_800C25B8(s32 mode, s32 *command, s32 *result);

/* Functions of other areas that no header declares yet. */
void func_8003814C(s32 a);
void func_8005D1B4(s32 a);
void func_800986F0(s32 xy, char *text, s32 a, u8 *b);
void func_800993E4(void);

void func_800973F8(void);
void func_80097738(s8 merge);
void func_80097924(void);

#endif
