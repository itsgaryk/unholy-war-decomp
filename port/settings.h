#ifndef SETTINGS_H
#define SETTINGS_H

/*
 * The player's settings, in unholy-war.ini next to the program, or in the file that the environment
 * variable UNHOLY_WAR_SETTINGS names. A run with --headless doesn't load it, so tests don't depend on
 * it.
 */

#include "port.h"

#define SETTING_SIZE 1024 /* the longest value, with its 0 */

void Settings_Load(void); /* writes the file with the defaults if it isn't there */
void Settings_Save(void);

/* The value of a setting; its default if the file has none. */
const char *Settings_Get(const char *name);
/* The value as a number from least to most; the default if it isn't one. */
s32 Settings_GetNumber(const char *name, s32 least, s32 most);
void Settings_Set(const char *name, const char *value);

#endif
