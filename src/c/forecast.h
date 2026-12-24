#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

/* The data model. No Pebble calls, so the host tests can build it. */

#define FORECAST_ROWS 49 /* the current hour and the next 48 */
#define FORECAST_ROW_BYTES 11
#define FORECAST_MISSING (-32768)
#define FORECAST_MISSING_U8 255
#define FORECAST_DIR_CALM 8
#define FORECAST_LABELS 16
#define FORECAST_FRESH_SECS (10 * 60)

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
	uint8_t label; /* index into Forecast.labels */
} HourRow;

/* Condition words for a chart row, and a version for when space is tight. */
typedef struct {
	char full[28];
	char brief[14];
} Label;

typedef struct {
	time_t start; /* the hour of rows[0] */
	time_t observed; /* 0 if there is no observation */
	time_t received; /* when the phone sent it */
	uint8_t flags;
	char condition[40];
	int count;
	HourRow rows[FORECAST_ROWS];
	int label_count;
	Label labels[FORECAST_LABELS];
} Forecast;

/* Decode the phone's packed rows. False, with f unchanged, on a bad length. */
bool forecast_decode_rows(Forecast *f, const uint8_t *data, size_t len);

/*
 * Decode "FULL|BRIEF" lines separated by newlines. Long text is cut, and lines
 * past FORECAST_LABELS are ignored.
 */
void forecast_decode_labels(Forecast *f, const char *text);

/*
 * Drop the rows for hours before now, so that rows[0] is the current hour. The
 * condition then comes from that row's label. Leaves no rows if all are past.
 */
void forecast_drop_past(Forecast *f, time_t now);

/* Whether f was received recently enough not to fetch again at launch. */
bool forecast_is_fresh(const Forecast *f, time_t now);

/* The label of a row where the conditions change (or of row 0), else NULL. */
const Label *forecast_new_label(const Forecast *f, int index);

/* One metric of a row, or FORECAST_MISSING. */
int forecast_value(const HourRow *row, Metric metric);
