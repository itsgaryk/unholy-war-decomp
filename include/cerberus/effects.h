#ifndef EFFECTS_H
#define EFFECTS_H

#include "object.h"
#include "u_8001D088.h"

/* The drawing functions of model_draw. They have a header of their own because the types of the
 * menus in the same unit conflict with those of other files. */
void DrawSquareShadow(ObjectNode *node);
void DrawBillboard(ObjectNode *node);
void DrawTrail(Trail *trail, ModelVertex *vertices, ModelFace *face);

#endif
