#ifndef TURN_H
#define TURN_H

#include "types.h"

extern s8 g_retireAnswer; /* the answer to the question whether to give a piece up, -1 before it */

void UpdateTurn(void);

/* Functions of other areas that no header declares yet. */
void OpenLoadMatchScreen(s32 player);
void OpenSaveMatchScreen(s32 player);

#endif
