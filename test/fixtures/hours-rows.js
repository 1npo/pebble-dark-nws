// The rows behind hours.bin, which test_forecast.c decodes. Metric, as from
// grid.build(); [metric units, label] go with each.
var none = {
	temp: null, dewpoint: null, wind: null, gust: null, direction: null,
	precip: null, thunder: null, sky: null
};
module.exports = [
	[{ temp: -20, dewpoint: -25, wind: 40, gust: 64, direction: 315,
	   precip: 100, thunder: 40, sky: 69 }, false, 2],
	[none, false, 255],
	[{ temp: 40, dewpoint: 21, wind: 0, gust: null, direction: 90,
	   precip: 0, thunder: 0, sky: 0 }, true, 0]
];
