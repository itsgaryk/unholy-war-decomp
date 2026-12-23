#include "common.h"
#include "settings.h"
#include "u_80037384.h"
#include "u_8003A648.h"
#include "u_800539F8.h"
#include "u_8005CCB0.h"
#include "u_800634F0.h"
#include "u_8006CA3C.h"
#include "u_80071BFC.h"
#include "u_80079138.h"
#include "u_8007E290.h"
#include "u_800821EC.h"
#include "u_80082498.h"
#include "u_800A8698.h"

void func_8006CA3C(s32 side, Team *team)
{
    SelectPanel panel;
    char text[40];
    Side *stats;

    panel.portrait = D_8011BEE4[side + 1];
    panel.side = side;
    stats = &((Side *)D_800DE8EC)[panel.portrait];
    panel.visible = panel.unk06 = stats->maxHealth;
    panel.unk0A = 0;
    panel.flags = 0;
    panel.picture = D_8011CC6C[panel.portrait + 26].id;
    panel.value = (s32)stats->name;
    func_80098F48((u8 *)panel.unk0C, 0xFF, sizeof(panel.unk0C));
    if (D_8011BEE4[0] < 20) {
        D_8011BEE4[0]++;
    }
    func_8006409C(&panel, D_8011BEE4[0], 70, 136);
    sprintf(text, "Player %d  -  Summon Warrior", side + 1);
    func_80037384(XY(160, 20), (s32)text, 9, (s32)D_8011BF38);
    sprintf(text, "You have %d AUR", team->unk04);
    func_80037384(XY(160, 30), (s32)text, 9, (s32)D_8011BF38);
    if (!((team->characters >> panel.portrait) & 1)) {
        func_80037384(XY(160, 80), (s32) "UNAVAILABLE", 9, (s32)D_8011BF38);
        D_800DE994 = 0x80404040;
    }
    sprintf(text, "Cost: %d", ((Side *)D_800DE8EC)[panel.portrait].unk3E);
    func_80037384(XY(160, 186), (s32)text, 9, (s32)D_8011BF38);
    D_800DE994 = 0;
    func_80037AD8(16);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006CA3C", func_8006CC2C);

void func_8006D530(void)
{
    s32 scene = func_8003C768();
    s32 tip;
    s32 y; /* the colour and the number of lines before */
    char *text;
    char *end;

    tip = scene - 125;
    if (D_800C9FA4.unk03 >= 4) {
        tip = scene - 113;
        y = 0x3C3C80;
    } else {
        y = 0x803C3C;
    }
    D_800DE994 = (((((y >> 16) & 0xFF) * 4915 >> 12) & 0xFF) << 16) |
                 (((((y >> 8) & 0xFF) * 4915 >> 12) & 0xFF) << 8) | ((y & 0xFF) * 4915 >> 12) |
                 0x80000000;
    text = func_800825CC(tip);
    end = text;
    y = 1;
    while ((end = strchr(end, '\n')) != NULL) {
        end++;
        y++;
    }
    y = 120 - (y * 9 >> 1);
    while ((end = strchr(text, '\n')) != NULL) {
        if (text != end) {
            *end = '\0';
            func_80037384(XY(160, y), (s32)text, 1, (s32)D_8011BF48);
            *end = '\n';
        }
        y += 9;
        text = end + 1;
    }
    func_80037384(XY(160, y), (s32)text, 1, (s32)D_8011BF48);
    D_800DE994 = 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006CA3C", func_8006D6F8);

void func_8006E454(void)
{
    if (!func_80058DD8(D_8011C1C8.state.side, 1)) {
        if (D_8011BE5C.unk07 == 0) {
            D_8011BE5C.unk07 = 1;
            if (D_8011BE5C.unk01 == 0) {
                if (D_8011BE5C.unk03 != -2) {
                    func_8005CBDC(D_800DE9B0, 13);
                    func_80078CD4();
                }
            } else if (D_8011BE5C.unk01 == 2) {
                func_8005CBDC(D_800DE9B0, 7);
                func_80078F34();
                func_8007E9D8(1);
                func_80078CD4();
            }
        }
    } else {
        Team *team = &D_8011C1C8.teams[D_8011C1C8.state.side];
        Object *object;

        func_80058DD8(D_8011C1C8.state.side, 2);
        D_8011BF0C[0]->object->nodeFlags |= NODE_VISIBLE;
        object = func_800572CC(D_8011C1C8.state.side);
        func_80078000(object, D_8011C1C8.state.side, team->current);
        D_800DE90C = 0;
        object->flags |= 0x8000;
        func_8003C8F4(&object->position, D_8011D670);
        if (D_8011BE5C.unk01 == 0) {
            D_8011BE5C.state = 3;
            if (D_8011BE5C.unk03 != -2) {
                object->flags &= ~0x400;
                if (D_8011BE5C.unk07 == 0) {
                    func_8005CBDC(D_800DE9B0, 13);
                    func_80078CD4();
                }
            }
        } else if (D_8011BE5C.unk01 == 2) {
            func_8003BF1C();
            D_8011BE5C.state = 6;
            D_8011BE5C.unk01 = -1;
            if (D_8011BE5C.unk07 == 0) {
                func_8005CBDC(D_800DE9B0, 7);
                func_80078F34();
                func_8007E9D8(1);
                func_80078CD4();
            }
        }
        D_8011BE5C.unk07 = 0;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006CA3C", func_8006E6A0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006CA3C", func_8006EBF4);

void func_8006F2AC(s32 side, s32 index)
{
    s32 value;

    func_8005CBDC(D_800DE9B0, 18);
    value = ((Side *)D_800DE8EC)[D_8011C1C8.teams[side].units[index].character].unk3E >> 1;
    D_8011C1C8.teams[side].unk04 += value;
    D_8011C1C8.teams[side].unk0C += value;
    func_8003DF18(&D_8011C1C8.teams[side].units[index], side, index, 0);
}
