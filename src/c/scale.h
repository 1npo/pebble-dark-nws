#pragma once
#include "forecast.h"

/* Where a value sits across a chart. No Pebble calls. */

typedef struct {
	int lo;
	int hi;
} Range;

/* The range covers every row, so the curve doesn't shift while scrolling. */
Range scale_range(const Forecast *f, Metric metric);

/* Missing values go to x_min. */
int scale_x(Range range, int value, int x_min, int x_max);
