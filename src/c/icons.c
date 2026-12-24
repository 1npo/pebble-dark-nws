#include "icons.h"

/* 0 points where the wind comes from, 4 points where it is going. */
#define WIND_TURN 0

#define REACH (ICON_SIZE / 2)

void icon_wind(GContext *ctx, GPoint center, int dir)
{
	static const int8_t dx[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
	static const int8_t dy[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };

	graphics_context_set_stroke_color(ctx, GColorBlack);
	if (dir < 0 || dir > 7) {
		graphics_context_set_stroke_width(ctx, 1);
		graphics_draw_circle(ctx, center, 3);
		return;
	}

	dir = (dir + WIND_TURN) % 8;

	const bool diagonal = dir % 2;
	const int reach = diagonal ? REACH - 1 : REACH;
	const int barb = diagonal ? 5 : 4;
	const GPoint tip =
		GPoint(center.x + dx[dir] * reach, center.y + dy[dir] * reach);
	const GPoint tail =
		GPoint(center.x - dx[dir] * reach, center.y - dy[dir] * reach);

	graphics_context_set_stroke_width(ctx, 2);
	graphics_draw_line(ctx, tail, tip);
	/* The barbs point back along the directions 135 degrees either side. */
	for (int turn = 3; turn <= 5; turn += 2) {
		const int b = (dir + turn) % 8;

		graphics_draw_line(ctx, tip,
				   GPoint(tip.x + dx[b] * barb,
					  tip.y + dy[b] * barb));
	}
	graphics_context_set_stroke_width(ctx, 1);
}

void icon_droplet(GContext *ctx, GPoint center)
{
	static const int8_t half_widths[] = { 0, 0, 1, 1, 2, 3 };

	graphics_context_set_fill_color(ctx, GColorBlack);
	graphics_context_set_stroke_color(ctx, GColorBlack);
	graphics_fill_circle(ctx, GPoint(center.x, center.y + 2), 4);
	for (int y = 0; y < (int)ARRAY_LENGTH(half_widths); y++) {
		const int half = half_widths[y];

		graphics_draw_line(ctx,
				   GPoint(center.x - half, center.y - 6 + y),
				   GPoint(center.x + half, center.y - 6 + y));
	}
}

void icon_umbrella(GContext *ctx, GPoint center)
{
	const GRect dome = GRect(center.x - 6, center.y - 6, 13, 13);

	graphics_context_set_fill_color(ctx, GColorBlack);
	graphics_context_set_stroke_color(ctx, GColorBlack);
	graphics_fill_radial(ctx, dome, GOvalScaleModeFitCircle, 7,
			     DEG_TO_TRIGANGLE(-90), DEG_TO_TRIGANGLE(90));
	graphics_draw_line(ctx, center, GPoint(center.x, center.y + 5));
	graphics_draw_line(ctx, GPoint(center.x - 3, center.y + 6),
			   GPoint(center.x - 1, center.y + 6));
	graphics_draw_pixel(ctx, GPoint(center.x - 3, center.y + 5));
}
