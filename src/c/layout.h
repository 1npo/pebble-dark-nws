#pragma once

/*
 * Geometry, fonts and colors. All values are pixels. One set is for emery
 * (200x228) and one for the 144x168 watches: basalt, diorite and flint.
 */

#ifdef PBL_PLATFORM_EMERY

#define SCREEN_W 200

/* Conditions: temperature, condition and the other values, stacked */
#define COND_H 79
#define COND_MARGIN 6

/* The temperature font has digits only. The minus and degree signs are drawn. */
#define TEMP_FONT RESOURCE_ID_FONT_TEMP_50
#define TEMP_TEXT_Y (-8)
#define TEMP_TEXT_H 62
#define TEMP_TOP 4 /* the top of the digits themselves */
#define TEMP_DIGIT_H 38
#define TEMP_MINUS_W 12
#define TEMP_MINUS_H 5
#define TEMP_SIGN_GAP 3
#define TEMP_DEGREE_RADIUS 5
#define TEMP_DEGREE_STROKE 3
#define TEMP_UNIT_Y (-6) /* level with the top of the digits */
#define TEMP_SMALL_FONT FONT_KEY_GOTHIC_24_BOLD /* "~" and the unit */
#define TEMP_SMALL_Y (-17) /* "~", from the middle of the digits */
#define TEMP_SMALL_H 28

/* A condition too wide for the first font gets the second, lower down. */
#define COND_FONT FONT_KEY_GOTHIC_18
#define COND_FONT_NARROW FONT_KEY_GOTHIC_14
#define COND_NARROW_DROP 3
#define COND_TEXT_Y 39
#define COND_TEXT_H 22

/* Dew point, wind and precipitation, in a row */
#define ITEM_FONT FONT_KEY_GOTHIC_24_BOLD
#define ITEMS_CENTER_Y 69
#define ITEM_TEXT_Y (-17) /* from the center */
#define ITEM_TEXT_H 28
#define ITEM_ICON_GAP 4
#define ITEM_MAX_GAP 18
#define ITEM_MIN_GAP 3 /* below this, the gust is dropped */

/* Chart title, relative to the chart layer */
#define TITLE_H 16
#define TITLE_X 5
#define TITLE_TEXT_Y (-2)
#define DOT_RADIUS 2
#define DOT_STEP 9
#define DOT_RIGHT 7 /* from the last dot's center to the screen edge */

/* Chart rows, relative to each row */
#define ROW_H 19
#define ROWS_VISIBLE 7
#define ROW_FONT FONT_KEY_GOTHIC_18_BOLD
#define ROW_TEXT_Y (-3)
#define ROW_TEXT_H 22
#define PILL_TEXT_Y (-3) /* from the top of the pill */

#define CLOUD_W 12
#define TIME_X 13
#define TIME_W 32
#define LINE_X 51 /* also the left edge of the condition words */
#define PILL_X_MIN 103
#define PILL_X_MAX 195 /* the right edge */
#define PILL_H 17
#define PILL_RADIUS 8
#define PILL_ARROW_GAP 4
#define PILL_W_TEMP 38
#define PILL_W_WIND 44
#define PILL_W_PERCENT 45
#define PILL_WIDE_EXTRA 0 /* added for a value of 3 characters */

/* Condition words on a row */
#define LABEL_Y 0

#else

#define SCREEN_W 144

#define COND_H 52
#define COND_MARGIN 2

#define TEMP_FONT RESOURCE_ID_FONT_TEMP_26
#define TEMP_TEXT_Y (-4)
#define TEMP_TEXT_H 34
#define TEMP_TOP 2
#define TEMP_DIGIT_H 20
#define TEMP_MINUS_W 7
#define TEMP_MINUS_H 3
#define TEMP_SIGN_GAP 2
#define TEMP_DEGREE_RADIUS 3
#define TEMP_DEGREE_STROKE 1
#define TEMP_UNIT_Y (-3)
#define TEMP_SMALL_FONT FONT_KEY_GOTHIC_14_BOLD
#define TEMP_SMALL_Y (-10)
#define TEMP_SMALL_H 16

#define COND_FONT FONT_KEY_GOTHIC_14
#define COND_FONT_NARROW FONT_KEY_GOTHIC_14
#define COND_NARROW_DROP 0
#define COND_TEXT_Y 20
#define COND_TEXT_H 16

#define ITEM_FONT FONT_KEY_GOTHIC_18_BOLD
#define ITEMS_CENTER_Y 43
#define ITEM_TEXT_Y (-12)
#define ITEM_TEXT_H 20
#define ITEM_ICON_GAP 2
#define ITEM_MAX_GAP 12
#define ITEM_MIN_GAP 3

#define TITLE_H 14
#define TITLE_X 3
#define TITLE_TEXT_Y (-2)
#define DOT_RADIUS 2
#define DOT_STEP 8
#define DOT_RIGHT 5

#define ROW_H 17
#define ROWS_VISIBLE 6
#define ROW_FONT FONT_KEY_GOTHIC_14_BOLD
#define ROW_TEXT_Y 0
#define ROW_TEXT_H 16
#define PILL_TEXT_Y (-1)

#define CLOUD_W 6
#define TIME_X 6
#define TIME_W 29 /* "NOW" */
#define LINE_X 37
#define PILL_X_MIN 89
#define PILL_X_MAX 140
#define PILL_H 15
#define PILL_RADIUS 7
#define PILL_ARROW_GAP 2
#define PILL_W_TEMP 29
#define PILL_W_WIND 34
#define PILL_W_PERCENT 31
#define PILL_WIDE_EXTRA 4

#define LABEL_Y 0

#endif

/* The same on every watch */
#define CHART_Y COND_H
#define SCROLL_ROWS 3
#define SCROLL_MS 120 /* under the buttons' repeat time */
#define CLOUD_X 0
#define LINE_GAP 3

/* The brief condition words are up to 49 px wide. */
#define LABEL_H 16
#define LABEL_GAP 3

/* Scrollbar beside the rows: the top of the track is now. */
#define SCROLLBAR_W 3
#define SCROLLBAR_X (SCREEN_W - SCROLLBAR_W)

/* Black and white screens have no grays for thin lines. */
#define COLOR_LINE PBL_IF_COLOR_ELSE(GColorLightGray, GColorBlack)
#define COLOR_PILL_BORDER PBL_IF_COLOR_ELSE(GColorDarkGray, GColorBlack)
#define COLOR_CLOUD_BORDER PBL_IF_COLOR_ELSE(GColorDarkGray, GColorBlack)
#define COLOR_TITLE_BG GColorBlack
#define COLOR_TITLE_FG GColorWhite
