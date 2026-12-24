#pragma once
#include <pebble.h>

#include "forecast.h"

/* AppMessage and persistence. */

/* 0-6 are the phone's Status values. The rest are the watch's own. */
typedef enum {
	COMM_OK = 0,
	COMM_NO_DATA = 1,
	COMM_NETWORK = 3,
	COMM_NOT_FOUND = 4,
	COMM_NO_LOCATION = 5,
	COMM_OUTSIDE = 6,
	COMM_WAITING,
	COMM_NO_PHONE,
} CommState;

/* Called when the forecast or the state changes. */
typedef void (*CommHandler)(void);

/* Restore the saved forecast into f, then listen for the phone's. */
void comm_init(Forecast *f, CommHandler changed);
void comm_deinit(void);

/* Ask the phone for a new forecast. */
void comm_refresh(void);

CommState comm_state(void);

/* The "Cloud bar colors" setting, as the phone last sent it. */
bool comm_cloud_gray(void);
