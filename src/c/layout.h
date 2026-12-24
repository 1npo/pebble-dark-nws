#pragma once

/* Geometry and colors for emery (200x228). All values are pixels. */

#define SCREEN_W 200

/* Conditions */
#define COND_H 72
#define COND_MARGIN 5
#define COND_TEMP_Y (-4)
#define COND_TEMP_H 48
#define COND_TEXT_GAP 6
#define COND_TEXT_H 42 /* centered in this, from the top */
#define COND_ITEMS_Y 40
#define COND_ITEMS_H 28
#define COND_ITEMS_CENTER_Y 57
#define COND_ICON_GAP 4
#define COND_MIN_GAP 3 /* between items, before the gust is dropped */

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
#define LINE_X 49
#define LINE_GAP 3
#define PILL_X_MIN 54
#define PILL_X_MAX 197 /* the right edge */
#define PILL_H 18
#define PILL_RADIUS 9
#define PILL_ARROW_GAP 4

/* Condition words on a row: before the pill if they fit, else after it. */
#define LABEL_Y 0
#define LABEL_H 16
#define LABEL_GAP 3
#define LABEL_MIN_LINE 4 /* the least line to leave before the pill */

#define COLOR_LINE GColorLightGray
#define COLOR_PILL_BORDER GColorDarkGray
#define COLOR_TITLE_BG GColorBlack
#define COLOR_TITLE_FG GColorWhite
