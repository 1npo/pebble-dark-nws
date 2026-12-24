#include "conditions.h"
#include "icons.h"
#include "layout.h"

#define STALE_SECS (2 * 60 * 60)

static Layer *s_layer;
static const Forecast *s_forecast;

static int text_width(const char *text, GFont font)
{
	return graphics_text_layout_get_content_size(
		       text, font, GRect(0, 0, SCREEN_W, COND_TEMP_H),
		       GTextOverflowModeWordWrap, GTextAlignmentLeft)
		.w;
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

static int condition_height(GFont font, GRect box)
{
	return graphics_text_layout_get_content_size(s_forecast->condition,
						     font, box,
						     GTextOverflowModeWordWrap,
						     GTextAlignmentRight)
		.h;
}

/* Two lines in the larger font, or up to three in the smaller one. */
static void draw_condition(GContext *ctx, int x)
{
	GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
	GRect box = GRect(x, 0, SCREEN_W - COND_MARGIN - x, 100);
	int height = condition_height(font, box);

	if (height > COND_TEXT_H) {
		font = fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD);
		height = condition_height(font, box);
	}
	if (height > COND_TEXT_H) {
		height = COND_TEXT_H;
	}
	/* The fonts have more space above the letters than below. */
	box.origin.y = (COND_TEXT_H - height) / 2 - 1;
	box.size.h = height + 4;
	draw_text(ctx, s_forecast->condition, font, box, GTextAlignmentRight);
}

static void draw_summary(GContext *ctx, const HourRow *row)
{
	const GFont temp_font = fonts_get_system_font(FONT_KEY_BITHAM_42_BOLD);
	const time_t updated = s_forecast->observed ? s_forecast->observed :
						      s_forecast->start;
	const bool stale = time(NULL) - updated > STALE_SECS;
	char value[8], temp[10];

	format(value, sizeof(value), "%d\xc2\xb0", row->temp);
	snprintf(temp, sizeof(temp), "%s%s", stale ? "~" : "", value);

	const int temp_w = text_width(temp, temp_font);
	const int text_x = COND_MARGIN + temp_w + COND_TEXT_GAP;

	draw_text(ctx, temp, temp_font,
		  GRect(COND_MARGIN, COND_TEMP_Y, temp_w + 2, COND_TEMP_H),
		  GTextAlignmentLeft);

	draw_condition(ctx, text_x);
}

/* Dew point, wind and precipitation, spread across the width. */
static void draw_items(GContext *ctx, const HourRow *row)
{
	const GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
	const int icon_w = ICON_SIZE + COND_ICON_GAP;
	const int room = SCREEN_W - 2 * COND_MARGIN - 3 * icon_w;
	const int wind = forecast_value(row, METRIC_WIND);
	char text[3][12];
	int width[3];
	int gap;

	format(text[0], sizeof(text[0]), "%d\xc2\xb0", row->dewpoint);
	format(text[1], sizeof(text[1]), "%d", wind);
	format(text[2], sizeof(text[2]), "%d%%",
	       forecast_value(row, METRIC_PRECIP));
	if (row->gust != FORECAST_MISSING_U8 && row->gust > row->wind) {
		snprintf(text[1], sizeof(text[1]), "%dG%d", row->wind,
			 row->gust);
	}

	for (int attempt = 0;; attempt++) {
		gap = room;
		for (int i = 0; i < 3; i++) {
			width[i] = text_width(text[i], font);
			gap -= width[i];
		}
		gap /= 2;
		if (gap >= COND_MIN_GAP || attempt > 0) {
			break;
		}
		format(text[1], sizeof(text[1]), "%d", wind);
	}

	int x = COND_MARGIN;

	for (int i = 0; i < 3; i++) {
		const GPoint center =
			GPoint(x + ICON_SIZE / 2, COND_ITEMS_CENTER_Y);

		if (i == 0) {
			icon_droplet(ctx, center);
		} else if (i == 1) {
			icon_wind(ctx, center, row->dir);
		} else {
			icon_umbrella(ctx, center);
		}
		draw_text(ctx, text[i], font,
			  GRect(x + icon_w, COND_ITEMS_Y, width[i] + 2,
				COND_ITEMS_H),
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
	draw_summary(ctx, &s_forecast->rows[0]);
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
