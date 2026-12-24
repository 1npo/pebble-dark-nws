#pragma once
#include <pebble.h>

/* Every icon is ICON_SIZE square and black, placed by its center. */
#define ICON_SIZE 11

/* dir is a HourRow dir. Calm or missing draws a small circle. */
void icon_wind(GContext *ctx, GPoint center, int dir);
void icon_droplet(GContext *ctx, GPoint center);
void icon_umbrella(GContext *ctx, GPoint center);
