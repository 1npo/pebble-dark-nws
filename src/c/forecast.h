#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

/* The data model. No Pebble calls, so the host tests can build it. */

#define FORECAST_ROWS 49 /* the current hour and the next 48 */
#define FORECAST_ROW_BYTES 10
#define FORECAST_MISSING (-32768)
#define FORECAST_MISSING_U8 255
#define FORECAST_DIR_CALM 8

#define FORECAST_FLAG_METRIC (1 << 0)
#define FORECAST_FLAG_THUNDER_ESTIMATED (1 << 1)

/* In the order that the Select button cycles through them. */
typedef enum {
	METRIC_TEMP,
	METRIC_DEWPOINT,
	METRIC_WIND,
	METRIC_PRECIP,
	METRIC_THUNDER,
	METRIC_COUNT,
} Metric;

typedef struct {
	int16_t temp;
	int16_t dewpoint;
	uint8_t wind;
	uint8_t gust;
	uint8_t dir; /* 0-7 for N to NW, where the wind comes from */
	uint8_t precip;
	uint8_t thunder;
	uint8_t sky;
} HourRow;

typedef struct {
	time_t start; /* the hour of rows[0] */
	time_t observed; /* 0 if there is no observation */
	uint8_t flags;
	char condition[32];
	int count;
	HourRow rows[FORECAST_ROWS];
} Forecast;

/* Decode the phone's packed rows. False, with f unchanged, on a bad length. */
bool forecast_decode_rows(Forecast *f, const uint8_t *data, size_t len);

/* One metric of a row, or FORECAST_MISSING. */
int forecast_value(const HourRow *row, Metric metric);
