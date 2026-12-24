#include "sample.h"

#include <pebble.h>

/* By local hour. A cold front passes at noon on the first day. */
static const int8_t FRONT_TEMPS[24] = { 58, 57, 56, 56, 55, 56, 58, 62,
					66, 70, 73, 75, 74, 66, 57, 51,
					48, 47, 45, 44, 42, 41, 40, 39 };
static const int8_t CLEAR_TEMPS[24] = { 38, 37, 36, 35, 35, 34, 34, 37,
					41, 45, 49, 52, 54, 56, 57, 56,
					54, 51, 48, 46, 44, 43, 42, 41 };
/* The storm behind the front, from 11 AM. */
static const uint8_t STORM_PRECIP[8] = { 15, 40, 70, 90, 85, 60, 35, 10 };
static const uint8_t STORM_THUNDER[8] = { 0, 20, 55, 90, 70, 40, 15, 0 };

static const uint8_t STORM_LABELS[8] = { 1, 1, 2, 2, 2, 3, 3, 7 };

void sample_forecast(Forecast *f)
{
	const time_t now = time(NULL);

	memset(f, 0, sizeof(*f));
	f->start = now - now % 3600;
	f->observed = now;
	f->received = now;
	strcpy(f->condition, "CLEAR");
	f->count = FORECAST_ROWS;

	forecast_decode_labels(f, "MOSTLY SUNNY|M SUNNY\n"
				  "CHANCE RAIN|CHC RAIN\n"
				  "THUNDERSTORMS|STORMS\n"
				  "RAIN SHOWERS|SHWRS\n"
				  "MOSTLY CLOUDY|M CLDY\n"
				  "CLEAR|CLEAR\n"
				  "PARTLY CLOUDY|P CLDY\n"
				  "OVERCAST|OVERCAST");

	const int first_hour = localtime(&f->start)->tm_hour;

	for (int i = 0; i < f->count; i++) {
		const int hour = (first_hour + i) % 24;
		const bool front_day = first_hour + i < 24;
		const int storm = hour - 11;
		const bool stormy = front_day && storm >= 0 && storm < 8;
		HourRow *row = &f->rows[i];

		row->temp = front_day ? FRONT_TEMPS[hour] : CLEAR_TEMPS[hour];
		row->dewpoint = stormy ? row->temp - 3 : row->temp / 2 + 8;
		row->wind = stormy ? 18 + storm * 2 : 4 + (hour * 5) % 9;
		row->gust = row->wind + 9;
		row->dir = (i / 2 + 5) % 8;
		row->precip = stormy ? STORM_PRECIP[storm] : 5;
		row->thunder = stormy ? STORM_THUNDER[storm] : 0;
		row->sky = stormy ? 95 : (i * 7) % 90;
		if (stormy) {
			row->label = STORM_LABELS[storm];
		} else if (row->sky <= 12) {
			row->label = 5;
		} else if (row->sky <= 37) {
			row->label = 0;
		} else if (row->sky <= 62) {
			row->label = 6;
		} else {
			row->label = 4;
		}
	}

	f->rows[2].wind = 0;
	f->rows[2].dir = FORECAST_DIR_CALM;
	f->rows[5].dewpoint = FORECAST_MISSING;
	f->rows[5].wind = FORECAST_MISSING_U8;
	f->rows[5].dir = FORECAST_MISSING_U8;
}
