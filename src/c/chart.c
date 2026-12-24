#include "chart.h"
#include "icons.h"
#include "layout.h"
#include "scale.h"

static Layer *s_layer;
static const Forecast *s_forecast;
static Metric s_metric;
static int s_top; /* the first visible row */
static const char *s_note;
static bool s_gray;
static Animation *s_anim;
static int s_offset; /* pixels the rows are still short of s_top */
static int s_offset_from;

static const char *title(void)
{
	const bool metric = s_forecast->flags & FORECAST_FLAG_METRIC;

	switch (s_metric) {
	case METRIC_TEMP:
		return metric ? "TEMP \xc2\xb0"
				"C" :
				"TEMP \xc2\xb0"
				"F";
	case METRIC_DEWPOINT:
		return metric ? "DEW POINT \xc2\xb0"
				"C" :
				"DEW POINT \xc2\xb0"
				"F";
	case METRIC_WIND:
		return metric ? "WIND KM/H" : "WIND MPH";
	case METRIC_PRECIP:
		return "PRECIP %";
	default:
		return s_forecast->flags & FORECAST_FLAG_THUNDER_ESTIMATED ?
			       "THUNDER % (EST)" :
			       "THUNDER %";
	}
}

static void draw_title(GContext *ctx)
{
	const int first_dot =
		SCREEN_W - DOT_RIGHT - (METRIC_COUNT - 1) * DOT_STEP;
	const GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD);
	const int title_w = (s_note ? SCREEN_W : first_dot) - TITLE_X;

	graphics_context_set_fill_color(ctx, COLOR_TITLE_BG);
	graphics_fill_rect(ctx, GRect(0, 0, SCREEN_W, TITLE_H), 0, GCornerNone);
	graphics_context_set_text_color(ctx, COLOR_TITLE_FG);
	graphics_draw_text(ctx, title(), font,
			   GRect(TITLE_X, TITLE_TEXT_Y, title_w, TITLE_H),
			   GTextOverflowModeTrailingEllipsis,
			   GTextAlignmentLeft, NULL);
	if (s_note) {
		graphics_draw_text(ctx, s_note, font,
				   GRect(0, TITLE_TEXT_Y, SCREEN_W - TITLE_X,
					 TITLE_H),
				   GTextOverflowModeTrailingEllipsis,
				   GTextAlignmentRight, NULL);
		return;
	}

	graphics_context_set_fill_color(ctx, COLOR_TITLE_FG);
	graphics_context_set_stroke_color(ctx, COLOR_TITLE_FG);
	for (int i = 0; i < METRIC_COUNT; i++) {
		const GPoint center =
			GPoint(first_dot + i * DOT_STEP, TITLE_H / 2);

		if (i == (int)s_metric) {
			graphics_fill_circle(ctx, center, DOT_RADIUS + 1);
		} else {
			graphics_draw_circle(ctx, center, DOT_RADIUS);
		}
	}
}

static GColor cloud_color(uint8_t sky)
{
	if (sky <= 12) {
		return GColorPictonBlue;
	}
	if (sky <= 37) {
		return GColorCeleste;
	}
	if (sky <= 62) {
		return GColorWhite;
	}
	return sky <= 87 ? GColorLightGray : GColorDarkGray;
}

static GColor cloud_gray(uint8_t sky)
{
	if (sky < 25) {
		return GColorWhite;
	}
	return sky <= 69 ? GColorLightGray : GColorDarkGray;
}

static void draw_cloud(GContext *ctx, uint8_t sky, int y)
{
	if (sky == FORECAST_MISSING_U8) {
		return;
	}

	const GColor color = s_gray ? cloud_gray(sky) : cloud_color(sky);

	graphics_context_set_fill_color(ctx, color);
	graphics_fill_rect(ctx, GRect(CLOUD_X, y, CLOUD_W, ROW_H), 0,
			   GCornerNone);
	/* The sides only, so that the segments join up. */
	graphics_context_set_stroke_color(ctx, GColorDarkGray);
	graphics_draw_line(ctx, GPoint(CLOUD_X, y),
			   GPoint(CLOUD_X, y + ROW_H - 1));
	graphics_draw_line(ctx, GPoint(CLOUD_X + CLOUD_W - 1, y),
			   GPoint(CLOUD_X + CLOUD_W - 1, y + ROW_H - 1));
}

static void format_hour(char *buf, size_t size, const struct tm *when)
{
	if (clock_is_24h_style()) {
		snprintf(buf, size, "%02d", when->tm_hour);
	} else {
		snprintf(buf, size, "%d%c",
			 when->tm_hour % 12 ? when->tm_hour % 12 : 12,
			 when->tm_hour < 12 ? 'A' : 'P');
	}
}

static void draw_day_break(GContext *ctx, int y)
{
	graphics_context_set_stroke_color(ctx, GColorDarkGray);
	for (int x = CLOUD_X + CLOUD_W + 2; x < SCROLLBAR_X - 1; x += 3) {
		graphics_draw_pixel(ctx, GPoint(x, y));
	}
}

static int pill_width(void)
{
	switch (s_metric) {
	case METRIC_WIND:
		return 44;
	case METRIC_PRECIP:
	case METRIC_THUNDER:
		return 45;
	default:
		return 38;
	}
}

static void draw_pill(GContext *ctx, GFont font, const HourRow *row, GRect pill)
{
	const int value = forecast_value(row, s_metric);
	const char *fmt = "%d%%";
	GRect text = GRect(pill.origin.x, pill.origin.y - 3, pill.size.w,
			   ROW_TEXT_H);
	char buf[8];

	if (s_metric == METRIC_TEMP || s_metric == METRIC_DEWPOINT) {
		fmt = "%d\xc2\xb0";
	} else if (s_metric == METRIC_WIND) {
		fmt = "%d";
	}
	if (value == FORECAST_MISSING) {
		snprintf(buf, sizeof(buf), "--");
	} else {
		snprintf(buf, sizeof(buf), fmt, value);
	}

	graphics_context_set_stroke_color(ctx, COLOR_PILL_BORDER);
	graphics_draw_round_rect(ctx, pill, PILL_RADIUS);

	if (s_metric == METRIC_WIND && value != FORECAST_MISSING) {
		const int width = graphics_text_layout_get_content_size(
					  buf, font, text,
					  GTextOverflowModeWordWrap,
					  GTextAlignmentLeft)
					  .w;
		const int x =
			pill.origin.x +
			(pill.size.w - width - PILL_ARROW_GAP - ICON_SIZE) / 2;

		text.origin.x = x;
		text.size.w = width + 2;
		icon_wind(ctx,
			  GPoint(x + width + PILL_ARROW_GAP + ICON_SIZE / 2,
				 pill.origin.y + pill.size.h / 2),
			  row->dir);
		graphics_draw_text(ctx, buf, font, text,
				   GTextOverflowModeWordWrap,
				   GTextAlignmentLeft, NULL);
		return;
	}
	graphics_draw_text(ctx, buf, font, text, GTextOverflowModeWordWrap,
			   GTextAlignmentCenter, NULL);
}

static int label_width(const char *text, GFont font)
{
	return graphics_text_layout_get_content_size(
		       text, font, GRect(0, 0, SCREEN_W, LABEL_H),
		       GTextOverflowModeWordWrap, GTextAlignmentLeft)
		.w;
}

/*
 * Draw the condition words between the hour and the pill, and return where the
 * line starts. PILL_X_MIN leaves room for any brief label, without a line.
 */
static int draw_label(GContext *ctx, const Label *label, int pill_left, int y)
{
	const GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_14);
	const int room = pill_left - LABEL_GAP - LINE_X;

	if (!label) {
		return LINE_X;
	}

	const char *text = label->full;
	int width = label_width(text, font);

	if (width > room && label->brief[0]) {
		text = label->brief;
		width = label_width(text, font);
	}
	if (width > room) {
		width = room;
	}
	graphics_draw_text(ctx, text, font,
			   GRect(LINE_X, y + LABEL_Y, width, LABEL_H),
			   GTextOverflowModeTrailingEllipsis,
			   GTextAlignmentLeft, NULL);
	return LINE_X + width + LABEL_GAP;
}

static void draw_row(GContext *ctx, GFont font, Range range, int index, int y)
{
	const HourRow *row = &s_forecast->rows[index];
	const time_t when = s_forecast->start + index * 3600;
	const struct tm *local = localtime(&when);
	const int width = pill_width();
	const int x = scale_x(range, forecast_value(row, s_metric), PILL_X_MIN,
			      PILL_X_MAX - width);
	const int middle = y + ROW_H / 2;
	char label[8] = "NOW";

	if (index > 0) {
		format_hour(label, sizeof(label), local);
	}
	if (index > 0 && local->tm_hour == 0) {
		draw_day_break(ctx, y);
	}

	draw_cloud(ctx, row->sky, y);
	graphics_draw_text(ctx, label, font,
			   GRect(TIME_X, y + ROW_TEXT_Y, TIME_W, ROW_TEXT_H),
			   GTextOverflowModeWordWrap, GTextAlignmentRight,
			   NULL);

	const int line_x =
		draw_label(ctx, forecast_new_label(s_forecast, index), x, y);

	if (x - LINE_GAP > line_x) {
		graphics_context_set_stroke_color(ctx, COLOR_LINE);
		graphics_draw_line(ctx, GPoint(line_x, middle),
				   GPoint(x - LINE_GAP, middle));
	}
	draw_pill(ctx, font, row, GRect(x, y + 1, width, PILL_H));
}

/* How far down the forecast the visible rows are. */
static void draw_scrollbar(GContext *ctx)
{
	const int track = ROWS_VISIBLE * ROW_H;
	const int count = s_forecast->count;

	if (count <= ROWS_VISIBLE) {
		return;
	}

	const int height = track * ROWS_VISIBLE / count;
	const int scrolled = s_top * ROW_H + s_offset;
	const int y = TITLE_H + scrolled * (track - height) /
					((count - ROWS_VISIBLE) * ROW_H);

	graphics_context_set_stroke_color(ctx, COLOR_LINE);
	graphics_draw_line(ctx, GPoint(SCROLLBAR_X + 1, TITLE_H),
			   GPoint(SCROLLBAR_X + 1, TITLE_H + track - 1));
	graphics_context_set_fill_color(ctx, GColorBlack);
	graphics_fill_rect(ctx, GRect(SCROLLBAR_X, y, SCROLLBAR_W, height), 0,
			   GCornerNone);
}

static void update_proc(Layer *layer, GContext *ctx)
{
	const GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
	const Range range = scale_range(s_forecast, s_metric);

	/* In mid-scroll, parts of a row show at the top and bottom. */
	const int scrolled = s_top * ROW_H + s_offset;
	const int end = scrolled + ROWS_VISIBLE * ROW_H;

	graphics_context_set_text_color(ctx, GColorBlack);
	for (int i = scrolled / ROW_H; i * ROW_H < end && i < s_forecast->count;
	     i++) {
		draw_row(ctx, font, range, i, TITLE_H + i * ROW_H - scrolled);
	}
	draw_scrollbar(ctx);
	/* Last, to cover a row that is scrolling out. */
	draw_title(ctx);
}

static void stop_scroll(void)
{
	if (s_anim) {
		animation_unschedule(s_anim);
		s_anim = NULL;
	}
	s_offset = 0;
}

static void scroll_step(Animation *anim, const AnimationProgress progress)
{
	s_offset = s_offset_from * (ANIMATION_NORMALIZED_MAX - (int)progress) /
		   ANIMATION_NORMALIZED_MAX;
	layer_mark_dirty(s_layer);
}

static const AnimationImplementation SCROLL_ANIMATION = {
	.update = scroll_step,
};

static void scroll_stopped(Animation *anim, bool finished, void *context)
{
	if (finished) {
		s_anim = NULL;
		s_offset = 0;
		layer_mark_dirty(s_layer);
	}
}

/* Slide the rows into place from offset pixels away. */
static void start_scroll(int offset)
{
	stop_scroll();
	s_anim = animation_create();
	if (!s_anim) {
		return;
	}
	s_offset = s_offset_from = offset;
	animation_set_duration(s_anim, SCROLL_MS);
	animation_set_curve(s_anim, AnimationCurveEaseOut);
	animation_set_implementation(s_anim, &SCROLL_ANIMATION);
	animation_set_handlers(
		s_anim, (AnimationHandlers){ .stopped = scroll_stopped }, NULL);
	animation_schedule(s_anim);
}

void chart_next(void)
{
	s_metric = (s_metric + 1) % METRIC_COUNT;
	layer_mark_dirty(s_layer);
}

/* The nearest first row that keeps the list full. */
static int clamp_top(int top)
{
	const int last = s_forecast->count - ROWS_VISIBLE;

	if (top > last) {
		top = last;
	}
	return top < 0 ? 0 : top;
}

void chart_scroll(int rows)
{
	const int top = clamp_top(s_top + rows);

	if (top != s_top) {
		/* From wherever an unfinished scroll has got to. */
		const int offset = (s_top - top) * ROW_H + s_offset;

		s_top = top;
		start_scroll(offset);
		layer_mark_dirty(s_layer);
	}
}

void chart_set_note(const char *note)
{
	s_note = note;
	layer_mark_dirty(s_layer);
}

void chart_set_gray(bool gray)
{
	s_gray = gray;
	layer_mark_dirty(s_layer);
}

void chart_update(int rows_past)
{
	stop_scroll();
	/* At the top, stay on now. */
	if (s_top > 0) {
		s_top -= rows_past;
	}
	s_top = clamp_top(s_top);
	layer_mark_dirty(s_layer);
}

void chart_load(Layer *parent, const Forecast *forecast)
{
	s_forecast = forecast;
	s_layer = layer_create(
		GRect(0, CHART_Y, SCREEN_W, TITLE_H + ROWS_VISIBLE * ROW_H));
	layer_set_update_proc(s_layer, update_proc);
	layer_add_child(parent, s_layer);
}

void chart_unload(void)
{
	stop_scroll();
	layer_destroy(s_layer);
}
