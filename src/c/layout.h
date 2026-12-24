#pragma once

/* Geometry and colors for emery (200x228). All values are pixels. */

#define SCREEN_W 200

/* Conditions: temperature and words on the left, the rest stacked on the right */
#define COND_H 72
#define COND_MARGIN 6
#define COND_COLUMN_GAP 6

/* The digits, in FONT_TEMP_56. The minus and degree signs are drawn. */
#define TEMP_TEXT_Y (-12)
#define TEMP_TEXT_H 66
#define TEMP_TOP 4 /* the top of the digits themselves */
#define TEMP_DIGIT_H 40
#define TEMP_MINUS_W 12
#define TEMP_MINUS_H 5
#define TEMP_SIGN_GAP 3
#define TEMP_DEGREE_RADIUS 5

#define COND_TEXT_Y 45
#define COND_TEXT_H 28

/* Dew point, wind and precipitation */
#define ITEM_FIRST_Y 13 /* the center of the first */
#define ITEM_STEP 23
#define ITEM_TEXT_Y (-17) /* from the center */
#define ITEM_TEXT_H 28
#define ITEM_ICON_GAP 5
#define ITEMS_MAX_W 74 /* the gust is dropped if they are wider */

/* Chart title, relative to the chart layer */
#define TITLE_H 16
#define TITLE_X 5
#define TITLE_TEXT_Y (-2)
#define DOT_RADIUS 2
#define DOT_STEP 9
#define DOT_RIGHT 7 /* from the last dot's center to the screen edge */

/* Chart rows, relative to each row */
#define CHART_Y COND_H
#define ROW_H 20
#define ROWS_VISIBLE 7
#define SCROLL_ROWS 3
#define ROW_TEXT_Y (-3)
#define ROW_TEXT_H 22

#define CLOUD_X 0
#define CLOUD_W 12
#define TIME_X 13
#define TIME_W 32
#define LINE_X 51 /* also the left edge of the condition words */
#define LINE_GAP 3
#define PILL_X_MIN 103
#define PILL_X_MAX 198 /* the right edge */
#define PILL_H 18
#define PILL_RADIUS 9
#define PILL_ARROW_GAP 4

/* Condition words on a row. The brief ones are up to 49 px wide. */
#define LABEL_Y 0
#define LABEL_H 16
#define LABEL_GAP 3

#define COLOR_LINE GColorLightGray
#define COLOR_PILL_BORDER GColorDarkGray
#define COLOR_TITLE_BG GColorBlack
#define COLOR_TITLE_FG GColorWhite
