#pragma once
#include <pebble.h>

/*
 * IosevkaTerm at the sizes the app uses. Every character is half as wide as the
 * size, which is what the layout counts on.
 */
typedef enum {
	FACE_LABEL, /* Regular 12: condition words on rows, long conditions */
	FACE_CONDITION_SMALL, /* Regular 14 */
	FACE_CONDITION, /* Regular 18 */
	FACE_TITLE, /* Bold 14 */
	FACE_ROW, /* Bold 16: hours and values */
	FACE_ITEM, /* Bold 20: dew point, wind, precipitation, F or C */
	FACE_TEMP, /* Bold 50, digits only */
	FACE_COUNT,
} Face;

void typeface_load(void);
void typeface_unload(void);
GFont typeface(Face face);
