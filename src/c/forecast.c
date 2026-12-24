#include "forecast.h"

static int16_t read_int16(const uint8_t *p)
{
	return (int16_t)(p[0] | (p[1] << 8));
}

static int widen(uint8_t value)
{
	return value == FORECAST_MISSING_U8 ? FORECAST_MISSING : value;
}

bool forecast_decode_rows(Forecast *f, const uint8_t *data, size_t len)
{
	if (len == 0 || len % FORECAST_ROW_BYTES != 0 ||
	    len > FORECAST_ROWS * FORECAST_ROW_BYTES) {
		return false;
	}

	f->count = len / FORECAST_ROW_BYTES;
	for (int i = 0; i < f->count; i++) {
		const uint8_t *p = data + i * FORECAST_ROW_BYTES;

		f->rows[i] = (HourRow){
			.temp = read_int16(p),
			.dewpoint = read_int16(p + 2),
			.wind = p[4],
			.gust = p[5],
			.dir = p[6],
			.precip = p[7],
			.thunder = p[8],
			.sky = p[9],
		};
	}
	return true;
}

int forecast_value(const HourRow *row, Metric metric)
{
	switch (metric) {
	case METRIC_TEMP:
		return row->temp;
	case METRIC_DEWPOINT:
		return row->dewpoint;
	case METRIC_WIND:
		return widen(row->wind);
	case METRIC_PRECIP:
		return widen(row->precip);
	case METRIC_THUNDER:
		return widen(row->thunder);
	default:
		return FORECAST_MISSING;
	}
}
