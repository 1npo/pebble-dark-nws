#pragma once
#include <pebble.h>

#include "forecast.h"

/* The hourly chart: a title and a scrolling list of rows. */
void chart_load(Layer *parent, const Forecast *forecast);
void chart_unload(void);

/* A short note in the title strip, in place of the dots, or NULL for none. */
void chart_set_note(const char *note);

/* Draw the cloud bar in grays rather than in color. */
void chart_set_gray(bool gray);

/*
 * Redraw after the forecast changes. rows_past is how much later its first row
 * is than before: a scrolled list stays on the same hours.
 */
void chart_update(int rows_past);

/* Show the next metric at the same scroll position. */
void chart_next(void);

/* Scroll by a number of rows, stopping at the ends. */
void chart_scroll(int rows);
