#include "conditions.h"
#include "icons.h"
#include "layout.h"

#define STALE_SECS (2 * 60 * 60)

static Layer *s_layer;
static GFont s_temp_font;
static const Forecast *s_forecast;

static int text_width(const char *text, GFont font)
{
	return graphics_text_layout_get_content_size(
		       text, font, GRect(0, 0, SCREEN_W, TEMP_TEXT_H),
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
						     GTextAlignmentLeft)
		.h;
}

/* One line in the larger font, or two in the smaller one. */
static void draw_condition(GContext *ctx, int width)
{
	GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
	const GRect all = GRect(COND_MARGIN, 0, width, 100);
	int height = condition_height(font, all);

	if (height > COND_TEXT_H) {
		font = fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD);
		height = condition_height(font, all);
	}
	if (height > COND_TEXT_H) {
		height = COND_TEXT_H;
	}
	/* The fonts have more space above the letters than below. */
	const int y = COND_TEXT_Y + (COND_TEXT_H - height) / 2 - 3;

	draw_text(ctx, s_forecast->condition, font,
		  GRect(COND_MARGIN, y, width, height + 4), GTextAlignmentLeft);
}

static void draw_temp(GContext *ctx, int temp)
{
	const GFont sign_font = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
	const time_t updated = s_forecast->observed ? s_forecast->observed :
						      s_forecast->start;
	const int middle = TEMP_TOP + TEMP_DIGIT_H / 2;
	int x = COND_MARGIN;
	char digits[8];

	if (time(NULL) - updated > STALE_SECS) {
		const int width = text_width("~", sign_font);

		draw_text(ctx, "~", sign_font,
			  GRect(x, middle + ITEM_TEXT_Y, width + 2,
				ITEM_TEXT_H),
			  GTextAlignmentLeft);
		x += width + TEMP_SIGN_GAP;
	}

	graphics_context_set_fill_color(ctx, GColorBlack);
	if (temp == FORECAST_MISSING || temp < 0) {
		const GRect dash = GRect(x, middle - TEMP_MINUS_H / 2,
					 TEMP_MINUS_W, TEMP_MINUS_H);

		graphics_fill_rect(ctx, dash, 0, GCornerNone);
		x += TEMP_MINUS_W + TEMP_SIGN_GAP;
		if (temp == FORECAST_MISSING) {
			graphics_fill_rect(ctx,
					   GRect(x, dash.origin.y, TEMP_MINUS_W,
						 TEMP_MINUS_H),
					   0, GCornerNone);
			return;
		}
	}

	snprintf(digits, sizeof(digits), "%d", abs(temp));
	const int width = text_width(digits, s_temp_font);

	draw_text(ctx, digits, s_temp_font,
		  GRect(x, TEMP_TEXT_Y, width + 2, TEMP_TEXT_H),
		  GTextAlignmentLeft);
	x += width + TEMP_SIGN_GAP + TEMP_DEGREE_RADIUS;
	graphics_context_set_stroke_color(ctx, GColorBlack);
	graphics_context_set_stroke_width(ctx, 3);
	graphics_draw_circle(ctx, GPoint(x, TEMP_TOP + TEMP_DEGREE_RADIUS),
			     TEMP_DEGREE_RADIUS - 1);
	graphics_context_set_stroke_width(ctx, 1);
}

/*
 * Dew point, wind and precipitation, stacked against the right edge with their
 * icons in line. Returns the left edge.
 */
static int draw_items(GContext *ctx, const HourRow *row)
{
	const GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
	const int icon_w = ICON_SIZE + ITEM_ICON_GAP;
	const int wind = forecast_value(row, METRIC_WIND);
	char text[3][12];
	int widest = 0;

	format(text[0], sizeof(text[0]), "%d\xc2\xb0", row->dewpoint);
	format(text[1], sizeof(text[1]), "%d", wind);
	format(text[2], sizeof(text[2]), "%d%%",
	       forecast_value(row, METRIC_PRECIP));
	if (row->gust != FORECAST_MISSING_U8 && row->gust > row->wind) {
		snprintf(text[1], sizeof(text[1]), "%dG%d", row->wind,
			 row->gust);
		if (icon_w + text_width(text[1], font) > ITEMS_MAX_W) {
			format(text[1], sizeof(text[1]), "%d", wind);
		}
	}
	for (int i = 0; i < 3; i++) {
		const int width = text_width(text[i], font);

		if (width > widest) {
			widest = width;
		}
	}

	const int left = SCREEN_W - COND_MARGIN - widest - icon_w;

	for (int i = 0; i < 3; i++) {
		const GPoint center = GPoint(left + ICON_SIZE / 2,
					     ITEM_FIRST_Y + i * ITEM_STEP);

		if (i == 0) {
			icon_droplet(ctx, center);
		} else if (i == 1) {
			icon_wind(ctx, center, row->dir);
		} else {
			icon_umbrella(ctx, center);
		}
		draw_text(ctx, text[i], font,
			  GRect(left + icon_w, center.y + ITEM_TEXT_Y,
				widest + 2, ITEM_TEXT_H),
			  GTextAlignmentLeft);
	}
	return left;
}

static void update_proc(Layer *layer, GContext *ctx)
{
	if (s_forecast->count == 0) {
		return;
	}
	graphics_context_set_text_color(ctx, GColorBlack);

	const int items_x = draw_items(ctx, &s_forecast->rows[0]);

	draw_temp(ctx, s_forecast->rows[0].temp);
	draw_condition(ctx, items_x - COND_COLUMN_GAP - COND_MARGIN);
}

void conditions_load(Layer *parent, const Forecast *forecast)
{
	s_forecast = forecast;
	s_temp_font = fonts_load_custom_font(
		resource_get_handle(RESOURCE_ID_FONT_TEMP_56));
	s_layer = layer_create(GRect(0, 0, SCREEN_W, COND_H));
	layer_set_update_proc(s_layer, update_proc);
	layer_add_child(parent, s_layer);
}

void conditions_unload(void)
{
	layer_destroy(s_layer);
	fonts_unload_custom_font(s_temp_font);
}
