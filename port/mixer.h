#ifndef MIXER_H
#define MIXER_H

/* What sequencer.c needs from the mixer besides the functions of sdk.h. */

#include "port.h"

#define VOICES 24

/* How far the voice has got with its envelope: 0 when it is silent, up to 0x7FFF. */
s32 Mixer_GetEnvelope(s32 voice);

/* The voices that go through the reverb, as bits. */
void Mixer_SetReverbVoices(u32 voices);

/* Clears the voices, the reverb and the sound memory. */
void Mixer_Reset(void);

#endif
