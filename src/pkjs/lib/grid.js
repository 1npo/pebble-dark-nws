// Pure functions: the NWS grid's intervals to hourly rows, and unit conversion.
// Rows stay metric (°C, km/h, degrees); encode.js converts them.
var HOUR_MS = 3600 * 1000;
var HOURS = 49;

var COVERAGE = {
	slight_chance: 20, isolated: 20, chance: 40, scattered: 40,
	likely: 70, numerous: 70, definite: 90, widespread: 90
};
var COVERAGE_OTHER = 20;

// "P1DT6H" -> milliseconds
function parseDuration(text) {
	var m = /^P(?:(\d+)D)?(?:T(?:(\d+)H)?(?:(\d+)M)?)?$/.exec(text || '');
	if (!m) return 0;
	return ((+m[1] || 0) * 24 + (+m[2] || 0)) * HOUR_MS + (+m[3] || 0) * 60000;
}

// values: [{validTime: "start/duration", value}]. Returns one entry for each of
// `count` hours from startMs; undefined where no interval covers the hour.
function expand(values, startMs, count) {
	var out = [];
	var i;
	for (i = 0; i < count; i++) out.push(undefined);
	(values || []).forEach(function (entry) {
		var parts = String(entry.validTime).split('/');
		var from = new Date(parts[0]).getTime();
		var to = from + parseDuration(parts[1]);
		var first = Math.max(0, Math.ceil((from - startMs) / HOUR_MS));
		for (var h = first; h < count && startMs + h * HOUR_MS < to; h++) {
			out[h] = entry.value;
		}
	});
	return out;
}

// The chance of thunder that a `weather` value's words suggest.
function thunderFromWeather(entries) {
	var best = 0;
	(entries || []).forEach(function (w) {
		if (w.weather !== 'thunderstorms') return;
		var chance = COVERAGE.hasOwnProperty(w.coverage) ? COVERAGE[w.coverage] : COVERAGE_OTHER;
		if (chance > best) best = chance;
	});
	return best;
}

function orNull(v) {
	return v === undefined ? null : v;
}

// props: the grid's properties. Returns {rows, thunderEstimated}.
function build(props, startMs) {
	function series(name) {
		return expand(props[name] && props[name].values, startMs, HOURS);
	}
	var temp = series('temperature');
	var dewpoint = series('dewpoint');
	var wind = series('windSpeed');
	var gust = series('windGust');
	var direction = series('windDirection');
	var sky = series('skyCover');
	var precip = series('probabilityOfPrecipitation');
	var thunder = series('probabilityOfThunder');
	var weather = series('weather');
	var rows = [];
	var estimated = false;

	for (var i = 0; i < HOURS; i++) {
		var t = orNull(thunder[i]);
		if (t === null && weather[i] !== undefined) {
			t = thunderFromWeather(weather[i]);
			estimated = true;
		}
		rows.push({
			temp: orNull(temp[i]),
			dewpoint: orNull(dewpoint[i]),
			wind: orNull(wind[i]),
			gust: orNull(gust[i]),
			direction: orNull(direction[i]),
			precip: orNull(precip[i]),
			thunder: t,
			sky: orNull(sky[i])
		});
	}
	return { rows: rows, thunderEstimated: estimated };
}

function temperature(celsius, metric) {
	return metric ? celsius : celsius * 9 / 5 + 32;
}

function speed(kmh, metric) {
	return metric ? kmh : kmh / 1.609344;
}

// Degrees to 0-7 for N to NW.
function sector(degrees) {
	return Math.round((degrees % 360 + 360) % 360 / 45) % 8;
}

module.exports = {
	HOURS: HOURS,
	HOUR_MS: HOUR_MS,
	parseDuration: parseDuration,
	expand: expand,
	thunderFromWeather: thunderFromWeather,
	build: build,
	temperature: temperature,
	speed: speed,
	sector: sector
};
