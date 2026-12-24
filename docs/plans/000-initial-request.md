# Initial request

The user's request of 2026-12-23.

I want to build a Pebble app targeting primarily square watch faces, and
specifically the Time2. Write the plan for implementing this app in docs/plans/.

## Description

This is a weather app that uses the NWS API for weather data (see
`$HOME/dev/projects/pebble-chronoscape` to see how my Pebble watchface uses the
NWS API, for example) and follows some design patterns made popular by the now
dead Dark Sky weather app (see
https://nightingaledvs.com/dark-sky-weather-data-viz/ for reference).

Opening the app will display a screen with the current conditions on the top,
taking up a smaller portion of the screen (maybe somewhere between 1/3 and 1/4),
and an hourly condition chart that I describe in detail below. One button should
cycle through the available charts, and two should scroll the chart up and down.

## Conditions

The conditions section should show the current weather, dew point, wind (speed,
direction, etc), and precipitation (like in pebble-chronoscape, but larger).
There should also be the condition description string (eg, "Mostly Sunny",
"Chance Snow", etc).

## Wind directions

Like in `pebble-chronoscape`, all wind directions should use arrows to indicate
the direction (instead of N, NW, etc).

## Charts

* There should be 5 hourly charts that can be toggled, and each chart shows one
  metric: temp, dew point, wind, precipitation, thunder.
* Each chart should start with the current hour/current conditions and look at
  the following 48 hours in 1 hour increments.
* Each chart should have the following vertical elements, from left to right:
  * A bar showing cloud cover
  * A list of hours (10A, 11A, 12P, ...)
  * A line covering the span from the time to the metric
  * A metric (temp, percent, etc).
  * The distance between the time and the temperature should be relative.
    Smaller numbers should be closer left, larger numbers should be further
    right. See the Dark Sky Eulogy page for examples. The idea is that the
    position of the metrics for each hour should draw a curve that gives an
    indication of how the weather will change throughout the day. For example, a
    temp chart with a steep leftward curve around noon tells me that the weather
    will drop around the middle of the day.
