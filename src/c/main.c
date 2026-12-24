#include <pebble.h>

#include "chart.h"
#include "comm.h"
#include "conditions.h"
#include "layout.h"
#include "sample.h"

#define REPEAT_MS 150
#define HOLD_MS 700

static Window *s_window;
static Layer *s_message_layer; /* covers the window when there is no data */
static Forecast s_forecast;
static time_t s_shown_start; /* the first hour on screen, 0 if none */
static time_t s_hour; /* the current hour, counted from the epoch */

/* What to say in the title strip, over old data. */
static const char *note(void)
{
	switch (comm_state()) {
	case COMM_WAITING:
		return "UPDATING";
	case COMM_NETWORK:
		return "NO NETWORK";
	case COMM_NOT_FOUND:
		return "BAD CITY";
	case COMM_NO_LOCATION:
		return "NO LOCATION";
	case COMM_OUTSIDE:
		return "NO NWS";
	case COMM_NO_PHONE:
		return "NO PHONE";
	case COMM_NO_DATA:
		return "NO DATA";
	default:
		return NULL;
	}
}

/* What to say when there is no data to show. */
static const char *message(void)
{
	switch (comm_state()) {
	case COMM_WAITING:
		return "Loading\xe2\x80\xa6";
	case COMM_NETWORK:
		return "No network";
	case COMM_NOT_FOUND:
		return "City not found";
	case COMM_NO_LOCATION:
		return "No location";
	case COMM_OUTSIDE:
		return "Outside the area NWS covers";
	case COMM_NO_PHONE:
		return "No reply from the phone";
	default:
		return "No weather data";
	}
}

static void message_update_proc(Layer *layer, GContext *ctx)
{
	const GRect bounds = layer_get_bounds(layer);
	const GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
	const GRect box = GRect(10, 0, bounds.size.w - 20, bounds.size.h);
	const GSize size = graphics_text_layout_get_content_size(
		message(), font, box, GTextOverflowModeWordWrap,
		GTextAlignmentCenter);

	graphics_context_set_fill_color(ctx, GColorWhite);
	graphics_fill_rect(ctx, bounds, 0, GCornerNone);
	graphics_context_set_text_color(ctx, GColorBlack);
	graphics_draw_text(ctx, message(), font,
			   GRect(box.origin.x, (bounds.size.h - size.h) / 2 - 4,
				 box.size.w, size.h + 4),
			   GTextOverflowModeWordWrap, GTextAlignmentCenter,
			   NULL);
}

/* Bring the screen up to date with the forecast, the state and the time. */
static void update(void)
{
	int rows_past = 0;

	forecast_drop_past(&s_forecast, time(NULL));
	if (s_forecast.count) {
		if (s_shown_start) {
			rows_past = (s_forecast.start - s_shown_start) / 3600;
		}
		s_shown_start = s_forecast.start;
	}
	if (!s_message_layer) {
		return;
	}
	layer_set_hidden(s_message_layer, s_forecast.count > 0);
	layer_mark_dirty(s_message_layer);
	conditions_update();
	chart_set_note(SAMPLE_DATA ? NULL : note());
	chart_set_gray(!SAMPLE_DATA && comm_cloud_gray());
	chart_update(rows_past);
}

static void select_click(ClickRecognizerRef recognizer, void *context)
{
	chart_next();
}

/* Fetch now, however recent the forecast is. */
static void select_hold(ClickRecognizerRef recognizer, void *context)
{
	if (!SAMPLE_DATA) {
		comm_refresh();
	}
}

static void up_click(ClickRecognizerRef recognizer, void *context)
{
	chart_scroll(-SCROLL_ROWS);
}

static void down_click(ClickRecognizerRef recognizer, void *context)
{
	chart_scroll(SCROLL_ROWS);
}

static void click_config(void *context)
{
	window_single_click_subscribe(BUTTON_ID_SELECT, select_click);
	window_long_click_subscribe(BUTTON_ID_SELECT, HOLD_MS, select_hold,
				    NULL);
	window_single_repeating_click_subscribe(BUTTON_ID_UP, REPEAT_MS,
						up_click);
	window_single_repeating_click_subscribe(BUTTON_ID_DOWN, REPEAT_MS,
						down_click);
}

static void window_load(Window *window)
{
	Layer *root = window_get_root_layer(window);

	conditions_load(root, &s_forecast);
	chart_load(root, &s_forecast);
	s_message_layer = layer_create(layer_get_bounds(root));
	layer_set_update_proc(s_message_layer, message_update_proc);
	layer_add_child(root, s_message_layer);
	update();
}

static void window_unload(Window *window)
{
	layer_destroy(s_message_layer);
	s_message_layer = NULL;
	chart_unload();
	conditions_unload();
}

/* Move on to the new hour, and fetch its forecast. */
static void hour_tick(struct tm *now, TimeUnits changed)
{
	const time_t hour = time(NULL) / 3600;

	/* It is also called on subscribing, when nothing has changed. */
	if (hour == s_hour) {
		return;
	}
	s_hour = hour;
	update();
	comm_refresh();
}

static void init(void)
{
	/* This restores the saved forecast, so the first frame shows it. */
	if (SAMPLE_DATA) {
		sample_forecast(&s_forecast);
	} else {
		comm_init(&s_forecast, update);
		s_hour = time(NULL) / 3600;
		tick_timer_service_subscribe(HOUR_UNIT, hour_tick);
	}

	s_window = window_create();
	window_set_background_color(s_window, GColorWhite);
	window_set_click_config_provider(s_window, click_config);
	window_set_window_handlers(s_window,
				   (WindowHandlers){ .load = window_load,
						     .unload = window_unload });
	window_stack_push(s_window, true);
}

static void deinit(void)
{
	tick_timer_service_unsubscribe();
	comm_deinit();
	window_destroy(s_window);
}

int main(void)
{
	init();
	app_event_loop();
	deinit();
}
