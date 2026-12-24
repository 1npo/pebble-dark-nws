#include "forecast.h"

#include <stdio.h>
#include <string.h>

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
			.label = p[10],
		};
	}
	return true;
}

/* Copy up to a delimiter, and return the position of that delimiter. */
static const char *copy_field(char *out, size_t size, const char *in,
			      const char *delimiters)
{
	const size_t len = strcspn(in, delimiters);
	const size_t kept = len < size ? len : size - 1;

	memcpy(out, in, kept);
	out[kept] = '\0';
	return in + len;
}

void forecast_decode_labels(Forecast *f, const char *text)
{
	f->label_count = 0;
	while (*text && f->label_count < FORECAST_LABELS) {
		Label *label = &f->labels[f->label_count++];

		text = copy_field(label->full, sizeof(label->full), text,
				  "|\n");
		if (*text == '|') {
			text++;
		}
		text = copy_field(label->brief, sizeof(label->brief), text,
				  "\n");
		if (*text) {
			text++;
		}
	}
}

void forecast_drop_past(Forecast *f, time_t now)
{
	const long past = (long)(now - f->start) / 3600;

	if (f->count == 0 || past <= 0) {
		return;
	}
	if (past >= f->count) {
		f->count = 0;
		return;
	}

	f->count -= past;
	f->start += past * 3600;
	memmove(f->rows, f->rows + past, f->count * sizeof(f->rows[0]));

	const uint8_t label = f->rows[0].label;

	snprintf(f->condition, sizeof(f->condition), "%s",
		 label < f->label_count ? f->labels[label].full : "");
}

bool forecast_is_fresh(const Forecast *f, time_t now)
{
	const long age = (long)(now - f->received);

	/* A negative age means the clock was set back. */
	return f->count > 0 && age >= 0 && age < FORECAST_FRESH_SECS;
}

const Label *forecast_new_label(const Forecast *f, int index)
{
	const uint8_t label = f->rows[index].label;

	if (label >= f->label_count ||
	    (index > 0 && f->rows[index - 1].label == label)) {
		return NULL;
	}
	return &f->labels[label];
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
