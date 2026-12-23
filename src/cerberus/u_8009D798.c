#include "common.h"
#include "u_8009D798.h"
#include "u_800991D4.h"
#include "u_80098270.h"

s32 *D_800DE970;

void func_8009D798(void)
{
    s32 *tag;
    s32 value;

    tag = D_800DE970;
    if (tag != NULL) {
        value = *tag;
        D_800DE970 = NULL;
        *tag = value | 0xFFFFFF;
    }
    func_80034AF0(tag);
    func_80099664(D_800DE96C);
}

void func_8009D7E8(void)
{
    if (D_800DE934 == NULL) {
        func_80098B2C(0xF00140, 0x10001, 0x1000, 0);
    }
    D_800DE970 = (s32 *)D_800DE934;
}
