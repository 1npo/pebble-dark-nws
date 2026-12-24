#include <pebble.h>

#include "chart.h"
#include "conditions.h"
#include "layout.h"
#include "sample.h"
#include "typeface.h"

#define REPEAT_MS 150

static Window *s_window;
static Forecast s_forecast;

static void select_click(ClickRecognizerRef recognizer, void *context)
{
	chart_next();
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
	window_single_repeating_click_subscribe(BUTTON_ID_UP, REPEAT_MS,
						up_click);
	window_single_repeating_click_subscribe(BUTTON_ID_DOWN, REPEAT_MS,
						down_click);
}

static void window_load(Window *window)
{
	Layer *root = window_get_root_layer(window);

	typeface_load();
	conditions_load(root, &s_forecast);
	chart_load(root, &s_forecast);
}

static void window_unload(Window *window)
{
	chart_unload();
	conditions_unload();
	typeface_unload();
}

static void init(void)
{
	sample_forecast(&s_forecast);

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
	window_destroy(s_window);
}

int main(void)
{
	init();
	app_event_loop();
	deinit();
}
