#include "conditions.h"
#include "icons.h"
#include "layout.h"
#include "typeface.h"

#define STALE_SECS (2 * 60 * 60)

static Layer *s_layer;
static const Forecast *s_forecast;

static GSize text_size(const char *text, GFont font)
{
	return graphics_text_layout_get_content_size(
		text, font,
		GRect(0, 0, SCREEN_W - 2 * COND_MARGIN, 2 * TEMP_TEXT_H),
		GTextOverflowModeWordWrap, GTextAlignmentLeft);
}

static int text_width(const char *text, GFont font)
{
	return text_size(text, font).w;
}

static void draw_text(GContext *ctx, const char *text, GFont font, GRect box,
		      GTextAlignment alignment)
{
	graphics_draw_text(ctx, text, font, box,
			   GTextOverflowModeTrailingEllipsis, alignment, NULL);
}

static void format(char *buf, size_t size, const char *fmt, int value)
{
	if (value == FORECAST_MISSING) {
		snprintf(buf, size, "--");
	} else {
		snprintf(buf, size, fmt, value);
	}
}

/* One line, in the largest of three sizes that holds it. */
static void draw_condition(GContext *ctx)
{
	static const struct {
		Face face;
		int size;
		int y;
	} choices[] = {
		{ FACE_CONDITION, 18, COND_TEXT_Y },
		{ FACE_CONDITION_SMALL, 14, COND_TEXT_Y + 2 },
		{ FACE_LABEL, 12, COND_TEXT_Y + 4 },
	};
	const int width = SCREEN_W - 2 * COND_MARGIN;
	const int last = ARRAY_LENGTH(choices) - 1;
	int i = 0;

	while (i < last &&
	       text_size(s_forecast->condition, typeface(choices[i].face)).h >
		       choices[i].size * 3 / 2) {
		i++;
	}
	draw_text(ctx, s_forecast->condition, typeface(choices[i].face),
		  GRect(COND_MARGIN, choices[i].y, width, COND_TEXT_H),
		  GTextAlignmentCenter);
}

/* Centered: "~" if the data is old, the sign, the digits, the degree, C or F */
static void draw_temp(GContext *ctx, int temp)
{
	const GFont small_font = typeface(FACE_ITEM);
	const GFont temp_font = typeface(FACE_TEMP);
	const time_t updated = s_forecast->observed ? s_forecast->observed :
						      s_forecast->start;
	const bool stale = time(NULL) - updated > STALE_SECS;
	const bool missing = temp == FORECAST_MISSING;
	const char *unit = s_forecast->flags & FORECAST_FLAG_METRIC ? "C" : "F";
	const int middle = TEMP_TOP + TEMP_DIGIT_H / 2;
	const int minus_w = TEMP_MINUS_W + TEMP_SIGN_GAP;
	const int degree_w = 2 * (TEMP_DEGREE_RADIUS + TEMP_SIGN_GAP);
	const int tilde_w = text_width("~", small_font);
	const int minuses = missing ? 2 : temp < 0;
	char digits[8] = "";

	if (!missing) {
		snprintf(digits, sizeof(digits), "%d", abs(temp));
	}

	const int digits_w = missing ? 0 : text_width(digits, temp_font);
	const int unit_w = text_width(unit, small_font);
	const int width = (stale ? tilde_w + TEMP_SIGN_GAP : 0) +
			  minuses * minus_w + digits_w + degree_w + unit_w;
	int x = (SCREEN_W - width) / 2;

	if (stale) {
		draw_text(ctx, "~", small_font,
			  GRect(x, middle + ITEM_TEXT_Y, tilde_w + 2,
				ITEM_TEXT_H),
			  GTextAlignmentLeft);
		x += tilde_w + TEMP_SIGN_GAP;
	}

	graphics_context_set_fill_color(ctx, GColorBlack);
	for (int i = 0; i < minuses; i++) {
		graphics_fill_rect(ctx,
				   GRect(x, middle - TEMP_MINUS_H / 2,
					 TEMP_MINUS_W, TEMP_MINUS_H),
				   0, GCornerNone);
		x += minus_w;
	}

	draw_text(ctx, digits, temp_font,
		  GRect(x, TEMP_TEXT_Y, digits_w + 2, TEMP_TEXT_H),
		  GTextAlignmentLeft);
	x += digits_w;

	graphics_context_set_stroke_color(ctx, GColorBlack);
	graphics_context_set_stroke_width(ctx, 3);
	graphics_draw_circle(
		ctx, GPoint(x + degree_w / 2, TEMP_TOP + TEMP_DEGREE_RADIUS),
		TEMP_DEGREE_RADIUS - 1);
	graphics_context_set_stroke_width(ctx, 1);
	x += degree_w;

	draw_text(ctx, unit, small_font,
		  GRect(x, TEMP_UNIT_Y, unit_w + 2, ITEM_TEXT_H),
		  GTextAlignmentLeft);
}

/* Dew point, wind and precipitation, centered as a group. */
static void draw_items(GContext *ctx, const HourRow *row)
{
	const GFont font = typeface(FACE_ITEM);
	const int icon_w = ICON_SIZE + ITEM_ICON_GAP;
	const int wind = forecast_value(row, METRIC_WIND);
	char text[3][12];
	int width[3];
	int total, gap;

	format(text[0], sizeof(text[0]), "%d\xc2\xb0", row->dewpoint);
	format(text[1], sizeof(text[1]), "%d", wind);
	format(text[2], sizeof(text[2]), "%d%%",
	       forecast_value(row, METRIC_PRECIP));
	if (row->gust != FORECAST_MISSING_U8 && row->gust > row->wind) {
		snprintf(text[1], sizeof(text[1]), "%dG%d", row->wind,
			 row->gust);
	}

	for (int attempt = 0;; attempt++) {
		total = 3 * icon_w;
		for (int i = 0; i < 3; i++) {
			width[i] = text_width(text[i], font);
			total += width[i];
		}
		gap = (SCREEN_W - 2 * COND_MARGIN - total) / 2;
		if (gap >= ITEM_MIN_GAP || attempt > 0) {
			break;
		}
		format(text[1], sizeof(text[1]), "%d", wind);
	}
	if (gap > ITEM_MAX_GAP) {
		gap = ITEM_MAX_GAP;
	}

	int x = (SCREEN_W - total - 2 * gap) / 2;

	for (int i = 0; i < 3; i++) {
		const GPoint center = GPoint(x + ICON_SIZE / 2, ITEMS_CENTER_Y);

		if (i == 0) {
			icon_droplet(ctx, center);
		} else if (i == 1) {
			icon_wind(ctx, center, row->dir);
		} else {
			icon_umbrella(ctx, center);
		}
		draw_text(ctx, text[i], font,
			  GRect(x + icon_w, center.y + ITEM_TEXT_Y,
				width[i] + 2, ITEM_TEXT_H),
			  GTextAlignmentLeft);
		x += icon_w + width[i] + gap;
	}
}

static void update_proc(Layer *layer, GContext *ctx)
{
	if (s_forecast->count == 0) {
		return;
	}
	graphics_context_set_text_color(ctx, GColorBlack);

	draw_temp(ctx, s_forecast->rows[0].temp);
	draw_condition(ctx);
	draw_items(ctx, &s_forecast->rows[0]);
}

void conditions_load(Layer *parent, const Forecast *forecast)
{
	s_forecast = forecast;
	s_layer = layer_create(GRect(0, 0, SCREEN_W, COND_H));
	layer_set_update_proc(s_layer, update_proc);
	layer_add_child(parent, s_layer);
}

void conditions_unload(void)
{
	layer_destroy(s_layer);
}
