#ifndef FLORA_ASSETS_H
#define FLORA_ASSETS_H

#include <stddef.h>
#include <stdint.h>

typedef struct { int width, height; uint32_t *pixels; } Sprite;
typedef struct { Sprite shiseido, maeda2, r_digits[10], b_digits[10]; } Assets;

/* Borrowed, module-owned data, loaded on first use. NULL reports an error.
   Mirrors media::images(); single-threaded like the native application. */
const Assets *media_images(char *error, size_t error_size);
/* C counterpart of destruction of the C++ function-local static Assets. */
void media_shutdown(void);

#endif
