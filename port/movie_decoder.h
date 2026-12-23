#ifndef MOVIE_DECODER_H
#define MOVIE_DECODER_H

/* Decodes the pictures of the movies for movie.c, like the console's movie decoder and its library. */

#include "port.h"

#define MACROBLOCK_SIZE 16
#define MACROBLOCK_BLOCKS 6 /* two of colour, four of brightness */

/* The most codes that a picture can have, with a word before them */
#define GET_CODE_COUNT(width, height) \
    (2 + (width) * (height) / (MACROBLOCK_SIZE * MACROBLOCK_SIZE) * MACROBLOCK_BLOCKS * 65)

/*
 * Unpacks a frame from the disc into the decoder's codes, as DecDCTvlc did. Returns how many there are,
 * or 0 for a frame that is damaged or of another format.
 */
s32 Movie_UnpackFrame(const u8 *data, s32 size, s32 blocks, u16 *codes, s32 mostCodes);

/* Makes the picture from the codes: rows of width * 3 bytes, red, green and blue. */
void Movie_DrawFrame(const u16 *codes, s32 count, s32 width, s32 height, u8 *pixels);

#endif
