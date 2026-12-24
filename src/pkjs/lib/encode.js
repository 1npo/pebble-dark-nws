// Pure functions: NWS data to the watch message.
var grid = require('./grid');
var labels = require('./labels');

var MISSING = -32768;
var MISSING_U8 = 255;
var DIR_CALM = 8;
var MAX_LABELS = 16;
var FLAG_METRIC = 1;
var FLAG_THUNDER_ESTIMATED = 2;

var STATUS = {
	OK: 0, NO_DATA: 1, NETWORK: 3, NOT_FOUND: 4, NO_LOCATION: 5, OUTSIDE: 6
};

function known(v) {
	return v !== null && v !== undefined && !isNaN(v);
}

// Lay the observation over a metric row, field by field. Returns true if any
// field was used.
function mergeObservation(row, obs) {
	var used = false;
	[['temp', 'temperature'], ['dewpoint', 'dewpoint'], ['wind', 'windSpeed'],
	 ['gust', 'windGust'], ['direction', 'windDirection']].forEach(function (f) {
		var v = obs[f[1]] && obs[f[1]].value;
		if (!known(v)) return;
		row[f[0]] = v;
		used = true;
	});
	return used;
}

function int16(v) {
	var n = known(v) ? Math.max(-32767, Math.min(32767, Math.round(v))) : MISSING;
	return [n & 0xff, (n >> 8) & 0xff];
}

function uint8(v) {
	return known(v) ? Math.max(0, Math.min(MISSING_U8 - 1, Math.round(v))) : MISSING_U8;
}

// row: metric values, as from grid.build(). label: index, or 255.
function encodeRow(row, metric, label) {
	var wind = known(row.wind) ? Math.round(grid.speed(row.wind, metric)) : null;
	var dir = MISSING_U8;
	if (wind === 0) dir = DIR_CALM;
	else if (known(row.direction)) dir = grid.sector(row.direction);

	return [].concat(
		int16(known(row.temp) ? grid.temperature(row.temp, metric) : null),
		int16(known(row.dewpoint) ? grid.temperature(row.dewpoint, metric) : null),
		[
			uint8(wind),
			uint8(known(row.gust) ? grid.speed(row.gust, metric) : null),
			dir,
			uint8(row.precip),
			uint8(row.thunder),
			uint8(row.sky),
			label
		]);
}

// The words of each hourly period, by row. Returns {index, table}.
function hourLabels(periods, startMs, count, current) {
	var texts = [];
	var index = [];
	var table = [];
	var seen = {};
	var i;

	(periods || []).forEach(function (p) {
		var at = Math.round((new Date(p.startTime).getTime() - startMs) / grid.HOUR_MS);
		if (at >= 0 && at < count) texts[at] = p.shortForecast;
	});
	// The first row is now, so it says what the station sees.
	if (current) texts[0] = current;
	for (i = 0; i < count; i++) {
		var l = labels.label(texts[i]);
		var key = l && l.full + '|' + l.brief;
		if (l && !seen.hasOwnProperty(key) && table.length < MAX_LABELS) {
			seen[key] = table.length;
			table.push(key);
		}
		index.push(l && seen.hasOwnProperty(key) ? seen[key] : MISSING_U8);
	}
	return { index: index, table: table };
}

// weather: {grid, periods, obs} from nws.getWeather(). Returns the message, or
// null if the grid has no temperature for any hour.
function encodeForecast(weather, metric, now) {
	var startMs = Math.floor(now / grid.HOUR_MS) * grid.HOUR_MS;
	var built = grid.build(weather.grid, startMs);
	var rows = built.rows;

	if (!rows.some(function (r) { return known(r.temp); })) return null;

	var obs = weather.obs;
	var observed = 0;
	if (obs && mergeObservation(rows[0], obs)) {
		observed = Math.floor(new Date(obs.timestamp).getTime() / 1000);
	}

	var current = obs && obs.textDescription;
	var words = hourLabels(weather.periods, startMs, rows.length, current);
	if (!current) {
		var first = (weather.periods || []).filter(function (p) {
			return new Date(p.startTime).getTime() <= now && now < new Date(p.endTime).getTime();
		})[0];
		current = first && first.shortForecast;
	}

	var bytes = [];
	rows.forEach(function (row, i) {
		bytes.push.apply(bytes, encodeRow(row, metric, words.index[i]));
	});

	return {
		Status: STATUS.OK,
		StartTime: startMs / 1000,
		ObsTime: observed || 0,
		Flags: (metric ? FLAG_METRIC : 0) |
			(built.thunderEstimated ? FLAG_THUNDER_ESTIMATED : 0),
		Condition: labels.condition(current),
		Hours: bytes,
		Labels: words.table.join('\n')
	};
}

module.exports = {
	STATUS: STATUS,
	encodeRow: encodeRow,
	encodeForecast: encodeForecast
};
