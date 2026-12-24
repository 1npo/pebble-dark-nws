#pragma once
#include <pebble.h>

#include "forecast.h"

/* The hourly chart: a title and a scrolling list of rows. */
void chart_load(Layer *parent, const Forecast *forecast);
void chart_unload(void);

/* Show the next metric at the same scroll position. */
void chart_next(void);

/* Scroll by a number of rows, stopping at the ends. */
void chart_scroll(int rows);
