#include "scale.h"

/* The least a full-width swing can mean, so a small wobble looks small. */
#define MIN_TEMP_SPAN_F 20
#define MIN_TEMP_SPAN_C 11
#define MIN_WIND_MPH 20
#define MIN_WIND_KMH 32

Range scale_range(const Forecast *f, Metric metric)
{
	const bool is_metric = f->flags & FORECAST_FLAG_METRIC;
	Range range = { 0, 0 };
	bool found = false;

	if (metric == METRIC_PRECIP || metric == METRIC_THUNDER) {
		return (Range){ 0, 100 };
	}

	for (int i = 0; i < f->count; i++) {
		const int value = forecast_value(&f->rows[i], metric);

		if (value == FORECAST_MISSING) {
			continue;
		}
		if (!found || value < range.lo) {
			range.lo = value;
		}
		if (!found || value > range.hi) {
			range.hi = value;
		}
		found = true;
	}

	if (metric == METRIC_WIND) {
		const int least = is_metric ? MIN_WIND_KMH : MIN_WIND_MPH;

		range.lo = 0;
		if (range.hi < least) {
			range.hi = least;
		}
	} else {
		const int least = is_metric ? MIN_TEMP_SPAN_C : MIN_TEMP_SPAN_F;
		const int extra = least - (range.hi - range.lo);

		if (extra > 0) {
			range.lo -= extra / 2;
			range.hi = range.lo + least;
		}
	}
	return range;
}

int scale_x(Range range, int value, int x_min, int x_max)
{
	if (value == FORECAST_MISSING || value <= range.lo) {
		return x_min;
	}
	if (value >= range.hi) {
		return x_max;
	}
	return x_min +
	       (value - range.lo) * (x_max - x_min) / (range.hi - range.lo);
}
