#include "common.h"
#include "sdk.h"
#include "scratch.h"
#include "cerberus/frontend_imports.h"
#include "cerberus/message_box.h"

char *g_firstAnswerText;
char *g_secondAnswerText;

/* Opens the message box with a text of up to five lines, sized to fit it. */
void OpenMessageBox(char *text)
{
    TextSize size;
    char *line;
    char *end;

    QueueBankSfx((SfxBank *)D_800DE9B0, 0x16);
    strcpy(g_messageBox.text, text);
    line = g_messageBox.text;
    g_messageBox.source = line;
    g_messageBox.lineCount = 0;
    g_messageBox.width = 0;
    g_messageBox.openTime = g_time;
    while ((end = strchr(line, '\n')) != NULL) {
        g_messageBox.lines[g_messageBox.lineCount++] = line;
        *end = 0;
        func_800371D0(line, &size, D_8011BF48);
        if (size.width > g_messageBox.width) {
            g_messageBox.width = size.width;
        }
        line = end + 1;
    }
    g_messageBox.lines[g_messageBox.lineCount++] = line;
    func_800371D0(line, &size, D_8011BF48);
    if (size.width > g_messageBox.width) {
        g_messageBox.width = size.width;
    }
    if (g_messageBox.kind == 2) {
        g_messageBox.lines[g_messageBox.lineCount++] = g_firstAnswerText;
        func_800371D0(g_firstAnswerText, &size, D_8011BF48);
        if (size.width > g_messageBox.width) {
            g_messageBox.width = size.width;
        }
        g_messageBox.lines[g_messageBox.lineCount++] = g_secondAnswerText;
        func_800371D0(g_secondAnswerText, &size, D_8011BF48);
        if (size.width > g_messageBox.width) {
            g_messageBox.width = size.width;
        }
    }
    g_messageBox.width += 8;
    g_messageBox.lineHeight = size.height + 1;
    g_messageBox.height = g_messageBox.lineHeight * (1 + g_messageBox.lineCount);
    g_messageBox.player = D_800DE94C;
    g_messageBox.x = g_messageBox.player == 1 ? 0x14 : 300 - g_messageBox.width;
    g_messageBox.y = 0x3C;
    if (g_messageBox.kind == 2) {
        InitPingPong(&g_messageBox.pulse, 7, 0x70000, 0xFF007F);
    }
}
