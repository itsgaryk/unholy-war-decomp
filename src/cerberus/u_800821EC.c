#include "common.h"
#include "sdk.h"
#include "scratch.h"
#include "cerberus/frontend_imports.h"
#include "cerberus/u_800821EC.h"

char *D_800DE6B0;
char *D_800DE6B8;

/* Opens the message box with a text of up to five lines, sized to fit it. */
#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800821EC", func_800821EC);
#else
/* What is left: one instruction order (the text address is loaded before the first call, not after it) and the message height is stored before the player byte instead of after it. */
void func_800821EC(char *text)
{
    TextSize size;
    char *line;
    char *end;

    func_8005CBDC((SfxBank *)D_800DE9B0, 0x16);
    line = D_800E09A8.text;
    strcpy(line, text);
    D_800E09A8.source = line;
    D_800E09A8.lineCount = 0;
    D_800E09A8.width = 0;
    D_800E09A8.openTime = g_scratch.time;
    while ((end = strchr(line, '\n')) != NULL) {
        D_800E09A8.lines[D_800E09A8.lineCount++] = line;
        *end = 0;
        func_800371D0(line, &size, D_8011BF48);
        if (size.width > D_800E09A8.width) {
            D_800E09A8.width = size.width;
        }
        line = end + 1;
    }
    D_800E09A8.lines[D_800E09A8.lineCount++] = line;
    func_800371D0(line, &size, D_8011BF48);
    if (size.width > D_800E09A8.width) {
        D_800E09A8.width = size.width;
    }
    if (D_800E09A8.kind == 2) {
        D_800E09A8.lines[D_800E09A8.lineCount++] = D_800DE6B0;
        func_800371D0(D_800DE6B0, &size, D_8011BF48);
        if (size.width > D_800E09A8.width) {
            D_800E09A8.width = size.width;
        }
        D_800E09A8.lines[D_800E09A8.lineCount++] = D_800DE6B8;
        func_800371D0(D_800DE6B8, &size, D_8011BF48);
        if (size.width > D_800E09A8.width) {
            D_800E09A8.width = size.width;
        }
    }
    D_800E09A8.width += 8;
    D_800E09A8.lineHeight = size.height + 1;
    D_800E09A8.height = D_800E09A8.lineHeight * (1 + D_800E09A8.lineCount);
    D_800E09A8.player = D_800DE94C;
    D_800E09A8.x = D_800E09A8.player == 1 ? 0x14 : 300 - D_800E09A8.width;
    D_800E09A8.y = 0x3C;
    if (D_800E09A8.kind == 2) {
        func_8005E9FC(&D_800E09A8.pulse, 7, 0x70000, 0xFF007F);
    }
}
#endif
