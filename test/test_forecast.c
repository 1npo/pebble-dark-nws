#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../src/c/forecast.h"
#include "../src/c/scale.h"

static void check_range(const Forecast *f, Metric metric, int lo, int hi)
{
	const Range r = scale_range(f, metric);

	if (r.lo != lo || r.hi != hi) {
		printf("metric %d: got %d..%d, want %d..%d\n", metric, r.lo,
		       r.hi, lo, hi);
		assert(0);
	}
}

static void test_decode(void)
{
	/* -12, 300, then the missing marker for every field */
	const uint8_t data[] = { 0xf4, 0xff, 0x2c, 0x01, 7,    25,   3,	   100,
				 40,   69,   2,	   0x00, 0x80, 0x00, 0x80, 255,
				 255,  255,  255,  255,	 255,  255 };
	uint8_t too_long[(FORECAST_ROWS + 1) * FORECAST_ROW_BYTES] = { 0 };
	Forecast f = { .count = 5 };

	assert(!forecast_decode_rows(&f, data, 0));
	assert(!forecast_decode_rows(&f, data, 21));
	assert(!forecast_decode_rows(&f, too_long, sizeof(too_long)));
	assert(f.count == 5);

	assert(forecast_decode_rows(&f, data, sizeof(data)));
	assert(f.count == 2);
	assert(f.rows[0].temp == -12 && f.rows[0].dewpoint == 300);
	assert(f.rows[0].wind == 7 && f.rows[0].gust == 25);
	assert(f.rows[0].dir == 3 && f.rows[0].sky == 69);
	assert(f.rows[0].label == 2 && f.rows[1].label == 255);
	assert(forecast_value(&f.rows[0], METRIC_PRECIP) == 100);
	assert(forecast_value(&f.rows[0], METRIC_THUNDER) == 40);
	for (Metric m = 0; m < METRIC_COUNT; m++) {
		assert(forecast_value(&f.rows[1], m) == FORECAST_MISSING);
	}
	assert(forecast_decode_rows(&f, too_long,
				    FORECAST_ROWS * FORECAST_ROW_BYTES));
	assert(f.count == FORECAST_ROWS);
}

static void test_range(void)
{
	Forecast f = { .count = 3,
		       .rows = { { .temp = 40, .dewpoint = 50, .wind = 5 },
				 { .temp = 80, .dewpoint = 50, .wind = 12 },
				 { .temp = FORECAST_MISSING,
				   .dewpoint = 50,
				   .wind = FORECAST_MISSING_U8 } } };

	check_range(&f, METRIC_TEMP, 40, 80);
	check_range(&f, METRIC_DEWPOINT, 40, 60); /* flat, so centered */
	check_range(&f, METRIC_WIND, 0, 20);
	check_range(&f, METRIC_PRECIP, 0, 100);
	check_range(&f, METRIC_THUNDER, 0, 100);

	f.rows[0].wind = 45;
	check_range(&f, METRIC_WIND, 0, 45);
	f.rows[1].temp = 47; /* 7 apart: widened to 20, 6 below */
	check_range(&f, METRIC_TEMP, 34, 54);

	f.flags = FORECAST_FLAG_METRIC;
	f.rows[0].wind = 5;
	check_range(&f, METRIC_WIND, 0, 32);
	check_range(&f, METRIC_DEWPOINT, 45, 56);

	for (int i = 0; i < f.count; i++) {
		f.rows[i].temp = FORECAST_MISSING;
	}
	assert(scale_range(&f, METRIC_TEMP).hi >
	       scale_range(&f, METRIC_TEMP).lo);
}

static void test_x(void)
{
	const Range r = { -10, 10 };

	assert(scale_x(r, -10, 50, 150) == 50);
	assert(scale_x(r, 0, 50, 150) == 100);
	assert(scale_x(r, 10, 50, 150) == 150);
	assert(scale_x(r, 99, 50, 150) == 150);
	assert(scale_x(r, -99, 50, 150) == 50);
	assert(scale_x(r, FORECAST_MISSING, 50, 150) == 50);
}

static void test_labels(void)
{
	static Forecast f = { .count = 5,
			      .rows = { { .label = 0 },
					{ .label = 0 },
					{ .label = 1 },
					{ .label = FORECAST_MISSING_U8 },
					{ .label = 0 } } };
	char many[FORECAST_LABELS * 4 + 9] = "";

	forecast_decode_labels(&f, "MOSTLY SUNNY|M SUNNY\nRAIN|RAIN");
	assert(f.label_count == 2);
	assert(!strcmp(f.labels[0].full, "MOSTLY SUNNY"));
	assert(!strcmp(f.labels[0].brief, "M SUNNY"));
	assert(!strcmp(f.labels[1].brief, "RAIN"));
	assert(forecast_new_label(&f, 0) == &f.labels[0]);
	assert(!forecast_new_label(&f, 1));
	assert(forecast_new_label(&f, 2) == &f.labels[1]);
	assert(!forecast_new_label(&f, 3));
	assert(forecast_new_label(&f, 4) == &f.labels[0]);

	forecast_decode_labels(&f, "A TEXT THAT IS FAR LONGER THAN THE FIELD|"
				   "SO IS THIS ONE HERE");
	assert(strlen(f.labels[0].full) == sizeof(f.labels[0].full) - 1);
	assert(strlen(f.labels[0].brief) == sizeof(f.labels[0].brief) - 1);
	forecast_decode_labels(&f, "FOG");
	assert(f.label_count == 1 && f.labels[0].brief[0] == '\0');

	for (int i = 0; i < FORECAST_LABELS + 2; i++) {
		strcat(many, "A|B\n");
	}
	forecast_decode_labels(&f, many);
	assert(f.label_count == FORECAST_LABELS);
	forecast_decode_labels(&f, "");
	assert(f.label_count == 0);
}

/* The phone's bytes for test/fixtures/hours-rows.js, as the watch reads them. */
static void test_phone_rows(void)
{
	uint8_t data[4 * FORECAST_ROW_BYTES];
	Forecast f = { .count = 0 };
	FILE *file = fopen("test/fixtures/hours.bin", "rb");

	assert(file);

	const size_t len = fread(data, 1, sizeof(data), file);

	fclose(file);
	assert(forecast_decode_rows(&f, data, len));
	assert(f.count == 3);

	/* -20, -25 C and 40 gusting 64 km/h from the NW, in imperial */
	assert(f.rows[0].temp == -4 && f.rows[0].dewpoint == -13);
	assert(f.rows[0].wind == 25 && f.rows[0].gust == 40);
	assert(f.rows[0].dir == 7 && f.rows[0].precip == 100);
	assert(f.rows[0].thunder == 40 && f.rows[0].sky == 69);
	assert(f.rows[0].label == 2);

	for (Metric m = 0; m < METRIC_COUNT; m++) {
		assert(forecast_value(&f.rows[1], m) == FORECAST_MISSING);
	}
	assert(f.rows[1].gust == FORECAST_MISSING_U8);
	assert(f.rows[1].dir == FORECAST_MISSING_U8);
	assert(f.rows[1].sky == FORECAST_MISSING_U8);

	/* metric and calm */
	assert(f.rows[2].temp == 40 && f.rows[2].dewpoint == 21);
	assert(f.rows[2].wind == 0 && f.rows[2].dir == FORECAST_DIR_CALM);
	assert(f.rows[2].gust == FORECAST_MISSING_U8);
}

static void test_drop_past(void)
{
	static Forecast f;

	f = (Forecast){ .start = 7200, .count = 3 };
	forecast_decode_labels(&f, "SUNNY|SUNNY\nCHANCE RAIN|CHC RAIN");
	strcpy(f.condition, "FOG");
	for (int i = 0; i < f.count; i++) {
		f.rows[i].temp = 50 + i;
		f.rows[i].label = i < 2 ? i : FORECAST_MISSING_U8;
	}

	/* Still the first hour, or a phone clock that runs ahead. */
	forecast_drop_past(&f, 7200 + 3599);
	forecast_drop_past(&f, 0);
	assert(f.count == 3 && f.start == 7200);
	assert(strcmp(f.condition, "FOG") == 0);

	forecast_drop_past(&f, 10800);
	assert(f.count == 2 && f.start == 10800 && f.rows[0].temp == 51);
	assert(strcmp(f.condition, "CHANCE RAIN") == 0);

	/* A row without a label has no condition. */
	forecast_drop_past(&f, 14400 + 5);
	assert(f.count == 1 && f.rows[0].temp == 52);
	assert(f.condition[0] == '\0');

	forecast_drop_past(&f, 18000);
	assert(f.count == 0);
}

static void test_fresh(void)
{
	Forecast f = { .received = 7200, .count = 3 };

	assert(forecast_is_fresh(&f, 7200));
	assert(forecast_is_fresh(&f, 7200 + 599));
	assert(!forecast_is_fresh(&f, 7200 + 600));
	assert(!forecast_is_fresh(&f, 7199));
	f.count = 0;
	assert(!forecast_is_fresh(&f, 7200));
}

int main(void)
{
	test_fresh();
	test_drop_past();
	test_phone_rows();
	test_labels();
	test_decode();
	test_range();
	test_x();
	puts("ok");
	return 0;
}
