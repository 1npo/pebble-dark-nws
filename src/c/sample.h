#pragma once
#include "forecast.h"

/* Set to 1 to show made-up weather instead of the phone's, to test layouts. */
#define SAMPLE_DATA 0

/* Made-up weather that starts at the current hour. */
void sample_forecast(Forecast *f);
