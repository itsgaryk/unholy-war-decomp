#include "common.h"
#include "settings.h"
#include "gte.h"
#include "u_8002F7F4.h"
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
#include "u_8009D838.h"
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

/* A place at a distance from where a view looks from, a little above the middle of it. */
#define PLACE_BEFORE_VIEW(position, view, distance)                              \
    do {                                                                         \
        s32 distance_;                                                           \
        s16 pitch_;                                                              \
                                                                                 \
        *(position) = (view).from;                                               \
        distance_ = (distance);                                                  \
        pitch_ = (view).unk00 - 0x20;                                            \
        (position)->x += FixedMul(                                               \
            FixedMul(func_8005BC24((view).heading) >> 2, distance_, 12),         \
            func_8005BC24(0x400 - pitch_) >> 2, 12);                             \
        (position)->y -= FixedMul(distance_, func_8005BC24(pitch_) >> 2, 12);    \
        (position)->z += FixedMul(                                               \
            FixedMul(func_8005BC24(0x400 - (view).heading) >> 2, distance_, 12), \
            func_8005BC24(0x400 - pitch_) >> 2, 12);                             \
    } while (0)

/* Fills in a Turn around an axis: the cosine of half the angle, and the axis times its sine. */
#define SET_AXIS_TURN(turn, axis, angle)                  \
    do {                                                  \
        s32 half_ = (angle) >> 1; /* and then its sine */ \
                                                          \
        (turn)->w = func_8005BC24(0x400 - half_);         \
        half_ = func_8005BC24(half_);                     \
        (turn)->x = (((axis)->x << 2) * half_) >> 14;     \
        (turn)->y = (((axis)->y << 2) * half_) >> 14;     \
        (turn)->z = (((axis)->z << 2) * half_) >> 14;     \
    } while (0)

/* The buttons of a side that picks the next piece to place, and the model of the character. */
void func_8006CC2C(s32 side, Team *team)
{
    u32 allowed;
    s32 current;
    s32 before;
    s32 cost;
    s32 pressed;
    s32 i;
    Object *model;

    allowed = (team->characters & 0x7F) != 0 ? 0x7F : 0;
    if (team->characters & 0x3F80) {
        allowed |= 0x3F80;
    }
    current = D_8011BEE4[side + 1];
    if (!(allowed & (1 << current))) {
        do {
            current++;
        } while (!(allowed & (1 << current)));
        D_8011BEE4[side + 1] = current;
    }
    cost = ((Side *)D_800DE8EC)[current].unk3E;
    before = current;
    D_8011BE5C.unk02 = 0;
    if (((team->characters >> current) & 1) && team->unk04 >= cost) {
        D_8011BE5C.unk02 = 1;
    }
    pressed = D_800DDD00[side] & ~D_800DDD08[side];
    if (pressed & 0x10) {
        func_8005CBDC(D_800DE8E4, 1);
        current = -1;
        func_8003E0E8();
    } else if (pressed & 0x40) {
        if (!((team->characters >> before) & 1)) {
            func_8005CBDC(D_800DE9B0, 25);
        } else if (D_8011BE5C.unk02 & 1) {
            if (func_8007B420(side)) {
                func_8005CBDC(D_800DE9B0, 17);
                current = -1;
                D_8011BE5C.state = 11;
                func_80078F34();
                func_80079224(&D_8011CFEC[D_800DE9C4++], D_8011C1C8.state.side);
                for (i = 0; i < 6; i++) {
                    MapPos pos;

                    pos.x = D_8011CFEC[0].x + D_800C5F64[i].x;
                    pos.y = D_8011CFEC[0].y + D_800C5F64[i].y;
                    if (func_8003D2F4(&pos)) {
                        D_8011CFEC[D_800DE9C4++] = pos;
                    }
                }
                func_80078CD4();
            } else {
                func_80082498(0x8000000B);
            }
        } else {
            func_80082498(0x80000007);
        }
    } else if (pressed & 0xA000) {
        func_8005CBDC(D_800DE8E4, 0);
        if (pressed & 0x8000) {
            do {
                current--;
                if (current < 0) {
                    current = 13;
                }
            } while (!(allowed & (1 << current)));
        } else {
            do {
                current++;
                if (current >= 14) {
                    current = 0;
                }
            } while (!(allowed & (1 << current)));
        }
    }
    if (before != current || D_8011BEE8[0] == NULL) {
        if (D_8011BEE8[0] != NULL) {
            D_8011BEE8[0]->nodeFlags |= NODE_DELETE;
            if (D_8011BEE8[0]->unkC8 != NULL) {
                D_8011BEE8[0]->unkC8->flags &= ~NODE_VISIBLE;
            }
            D_8011BEE8[0] = NULL;
        }
        if (current != -1) {
            D_8011BEE4[0] = 0;
            D_8011BEE4[side + 1] = current;
            D_8011BEE8[0] = model = func_8003DC44(current + 12);
            if (model != NULL) {
                if (model->unkC8 != NULL) {
                    model->unkC8->flags |= NODE_VISIBLE;
                }
                if (!((team->characters >> current) & 1)) {
                    D_8011BEE8[0]->flags |= 0x100000;
                    *(s32 *)&D_8011BEE8[0]->red = 0x404040;
                }
                D_8011BEE8[0]->flags |= 0x8100;
                D_8011BEE8[0]->heading = D_8011BEE8[0]->targetHeading = 0x800;
                PLACE_BEFORE_VIEW(&D_8011BEE8[0]->position, D_80124764[0].view,
                                  FixedMul(0x19000, D_800DE980[current].distance, 12));
                D_8011BEE8[0]->lastPosition = D_8011BEE8[0]->position;
                D_8011BEE8[0]->unk74 = D_8011BEE8[0]->unk76 =
                    D_8011BEE8[0]->unk78 = D_8011BEE8[0]->unk7A = D_800DE958->unk04 >> 5;
            }
        }
    }
    if (D_8011BEE8[0] != NULL) {
        Vec3 axis;
        Vec3 turned;
        RotMatrix rotation;
        Turn turn;
        RotMatrix saved;

        axis.x = D_8011BEE8[0]->position.x - D_80124764[0].view.from.x;
        axis.y = D_8011BEE8[0]->position.y - D_80124764[0].view.from.y;
        axis.z = D_8011BEE8[0]->position.z - D_80124764[0].view.from.z;
        /* Turns it a quarter around, with y to hold the old x. */
        axis.y = axis.x;
        axis.x = -axis.z;
        axis.z = axis.y;
        axis.y = 0;
        func_8009EB70(&rotation, -(D_8011BEE8[0]->heading + 0x800));
        ROTATE_VECTOR(&rotation, &axis, &turned, &saved);
        VEC_NORMALIZE(&turned);
        SET_AXIS_TURN(&turn, &turned, (D_80124764[0].view.unk00 - 0x155) & 0xFFF);
        func_8009EB70(&D_8011BEE8[0]->rotation, D_8011BEE8[0]->heading + 0x800);
        gte_SetRotMatrix(&D_8011BEE8[0]->rotation);
        func_8009E338((MATRIX *)&D_8011BEE8[0]->rotation, &turn);
        D_8011BEE8[0]->heading = (D_8011BEE8[0]->heading + 0x33) & 0xFFF;
    }
}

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

/* Changes one of the counts of the match. */
static __inline__ void ChangeCount(s8 *count, s32 change)
{
    *count += change;
}

/* The piece whose turn it is has arrived somewhere: moves the camera there and gives it the
 * cell. */
void func_8006E6A0(void)
{
    MapPos from;
    MapPos to;
    View view;
    Object *object;
    s32 index;

    func_8003C8F4(&D_8011BE5C.unit->object->position, &to);
    if (!func_8003D2F4(&to)) {
        return;
    }
    object = func_800572CC(D_8011C1C8.state.side);
    func_8003C8F4(&object->position, &from);
    if (!SAME_CELL(&from, &to)) {
        GET_VIEW(&view);
        view.to = D_8011BE5C.unit->object->position;
        func_80031220(&view, 0);
    }
    func_8003C8F4(&D_8011BE5C.unit->position, &from);
    SET_CELL_OWNER(&from, -1, -1);
    object->position = D_8011BE5C.unit->object->position;
    index = D_8011C1C8.teams[D_8011C1C8.state.side].current;
    SET_CELL_OWNER(&to, D_8011C1C8.state.side, index);
    if (D_8011BE5C.unk03 != -2 && D_8011BE5C.state != 8 && func_8006C3CC(&to)) {
        func_8005CBDC(D_800DE9B0, 14);
        D_8011BE5C.state = 8;
        return;
    }
    func_8003F524(D_8011C1C8.state.side, !SAME_CELL(&from, &to));
    if (D_8011BE5C.unk03 == -2) {
        D_8011BE5C.unit->position = D_8011BE5C.unit->object->position;
        func_8007809C(D_8011BE5C.unit, D_8011C1C8.state.side, index);
        D_8011C1C8.state.first |= 1 << index;
        D_8011C1C8.state.second |= 1 << index;
    } else if (!SAME_CELL(&from, &to)) {
        func_8005CBDC(D_800DE9B0, 14);
        func_8005CBDC(D_800DE9B0, 12);
        D_800DE955 = 7;
        ChangeCount(&D_8011C1C8.state.highlight, -1);
        D_8011C1C8.state.first |= 1 << index;
    }
}

/* Brings in the warrior of the current piece. */
static __inline__ void BringWarrior(void)
{
    func_800572F0(D_8011C1C8.state.side, D_8011BF0C[0]->character);
    func_80058DD8(D_8011C1C8.state.side, 0);
    D_8011BE5C.unk01 = 0;
    D_8011BE5C.unk02 = 0;
    if (D_800DE980[D_8011BF0C[0]->character].power != 0) {
        D_8011BE5C.unk02++; /* sets it to 1, but the original adds */
    }
}

/* Goes on with the first piece of a side that has a turn to lose (TeamUnit.unk02): the computer
 * moves it to one of the nearest cells. Returns 0 when there is none left. */
s32 func_8006EBF4(Team *team, PieceInfo **info)
{
    s32 side;
    MapPos pos;
    View view;

    if (D_8011BE5C.unk07 != 0) {
        func_8006E454();
        if (D_8011BE5C.unk07 != 0) {
            return 1;
        }
    }
    side = D_8011C1C8.state.side;
    if (D_8011BE5C.state == 1) {
        s32 i;
        TeamUnit *unit;

        for (i = 0, unit = team->units; i < TEAM_UNITS; i++, unit++) {
            if (unit->health > 0 && !((D_8011C1C8.state.first >> i) & 1) && unit->unk02 > 0) {
                if (!(g_flags & 0x6000) && !func_800311E8()) {
                    team->current = i;
                    D_8011BF0C[0] = unit;
                    func_8003CD1C();
                    func_8003CCF0();
                    func_8003C8F4(&unit->position, &pos);
                    if (!SAME_CELL(&pos, D_8011D670)) {
                        func_8003F760();
                        D_8011D670[0] = pos;
                    }
                    D_8011BE5C.state = 7;
                    BringWarrior();
                    func_80058DD8(side, 1);
                    func_8006E454();
                    func_80082498(0x80000035);
                    D_8011BE5C.unk10 = &unit->position;
                    D_8011BE5C.unk1C = 7;
                }
                *info = &D_800DE980[unit->character];
                return 1;
            }
        }
        return 0;
    }
    if (D_8011BE5C.state == 3 && !(g_flags & 0x6000) && !func_800311E8()) {
        if (D_8011BE5C.unk01 == -1) {
            if ((D_800DDD00[side] & 0x40) && !(D_800DDD08[side] & 0x40)) {
                func_8006E6A0();
            }
        } else {
            MapPos found[50];
            s32 count = 0;
            s32 nearest = -1;
            s32 left = D_800DE9C4;

            while (left-- != 0) {
                MapPos *cell = &D_8011CFEC[left];
                s32 distance = func_8003BF58(cell) >> 12;

                if (distance < nearest) {
                    break;
                }
                if (func_8007B93C((CellRef *)cell, &D_800DE980[D_8011BF0C[0]->character],
                                  D_8011BF0C[0]->character) <= 0) {
                    found[count++] = *cell;
                    nearest = distance;
                }
            }
            if (count != 0) {
                pos = found[func_8005BAE0() % count];
                GET_VIEW(&view);
                view.to = D_8011BF0C[0]->object->position;
                func_80031220(&view, 0);
                D_8011BE5C.unk01 = -1;
                func_8003A700(&pos, &D_8011BF0C[0]->object->position);
            } else {
                func_8003F524(side, 1);
                D_8011C1C8.state.first |= 1 << team->current;
                D_8011C1C8.state.second |= 1 << team->current;
            }
        }
    }
    return 1;
}

void func_8006F2AC(s32 side, s32 index)
{
    s32 value;

    func_8005CBDC(D_800DE9B0, 18);
    value = ((Side *)D_800DE8EC)[D_8011C1C8.teams[side].units[index].character].unk3E >> 1;
    D_8011C1C8.teams[side].unk04 += value;
    D_8011C1C8.teams[side].totals[TOTAL_AUR] += value;
    func_8003DF18(&D_8011C1C8.teams[side].units[index], side, index, 0);
}
