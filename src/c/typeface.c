#include "typeface.h"

static GFont s_fonts[FACE_COUNT];

void typeface_load(void)
{
	const uint32_t resources[FACE_COUNT] = {
		[FACE_LABEL] = RESOURCE_ID_FONT_REGULAR_12,
		[FACE_CONDITION_SMALL] = RESOURCE_ID_FONT_REGULAR_14,
		[FACE_CONDITION] = RESOURCE_ID_FONT_REGULAR_18,
		[FACE_TITLE] = RESOURCE_ID_FONT_BOLD_14,
		[FACE_ROW] = RESOURCE_ID_FONT_BOLD_16,
		[FACE_ITEM] = RESOURCE_ID_FONT_BOLD_20,
		[FACE_TEMP] = RESOURCE_ID_FONT_TEMP_50,
	};

	for (int i = 0; i < FACE_COUNT; i++) {
		s_fonts[i] = fonts_load_custom_font(
			resource_get_handle(resources[i]));
	}
}

void typeface_unload(void)
{
	for (int i = 0; i < FACE_COUNT; i++) {
		fonts_unload_custom_font(s_fonts[i]);
	}
}

GFont typeface(Face face)
{
	return s_fonts[face];
}
