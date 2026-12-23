#ifndef EFFECTS_H
#define EFFECTS_H

#include "object.h"
#include "u_8001D088.h"

/* The drawing functions of u_8008E61C. They have a header of their own because the types of the menus
 * in the same unit conflict with those of other files. */
void func_80092FD4(ObjectNode *node);
void func_80093278(ObjectNode *node);
void func_800942EC(Trail *trail, ModelVertex *vertices, ModelFace *face);

#endif
