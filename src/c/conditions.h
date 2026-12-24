#pragma once
#include <pebble.h>

#include "forecast.h"

/* The current conditions, at the top of the screen. */
void conditions_load(Layer *parent, const Forecast *forecast);
void conditions_unload(void);
