var http = require('./http');

var API = 'https://api.weather.gov';
var POINT_TTL_MS = 24 * 3600 * 1000;
var MAX_OBS_AGE_MS = 90 * 60 * 1000;
var MAX_STATIONS = 3;
var CACHE_PREFIX = 'pts:';

function pointKey(loc) {
	return CACHE_PREFIX + loc.lat + ',' + loc.lon;
}

function readCache(key) {
	try {
		var c = JSON.parse(localStorage.getItem(key));
		if (c && Date.now() - c.at < POINT_TTL_MS) return c;
	} catch (e) {}
	return null;
}

// cb(err, {grid, hourly, stations}). stations is a URL.
function getPoint(loc, cb) {
	var key = pointKey(loc);
	var cached = readCache(key);
	if (cached) return cb(null, cached);
	http.getJSON(API + '/points/' + loc.lat + ',' + loc.lon, function (err, json) {
		if (err) {
			// NWS has no points outside the US and its territories.
			if (err.status === 404) return cb({ kind: 'outside', message: 'outside NWS area' });
			return cb(err);
		}
		var p = json.properties || {};
		if (!p.forecastGridData) return cb({ kind: 'http', message: 'no grid url' });
		var entry = {
			at: Date.now(),
			grid: p.forecastGridData,
			hourly: p.forecastHourly,
			stations: p.observationStations
		};
		try {
			localStorage.setItem(key, JSON.stringify(entry));
		} catch (e) {}
		cb(null, entry);
	});
}

function tryStations(ids, i, cb) {
	if (i >= ids.length) return cb(null);
	http.getJSON(API + '/stations/' + ids[i] + '/observations/latest', function (err, json) {
		if (err) {
			// A hard network failure won't be fixed by another station.
			if (err.kind === 'network') return cb(null);
			return tryStations(ids, i + 1, cb);
		}
		var p = json.properties || {};
		var age = Date.now() - new Date(p.timestamp).getTime();
		var temp = p.temperature && p.temperature.value;
		if (temp === null || temp === undefined || !(age <= MAX_OBS_AGE_MS)) {
			return tryStations(ids, i + 1, cb);
		}
		cb(p);
	});
}

// cb(observation | null). Never fails: the forecast stands in for it.
function getObservation(url, cb) {
	if (!url) return cb(null);
	http.getJSON(url + '?limit=' + MAX_STATIONS, function (err, json) {
		if (err) return cb(null);
		var ids = (json.features || []).map(function (f) {
			return f.properties.stationIdentifier;
		});
		tryStations(ids.slice(0, MAX_STATIONS), 0, cb);
	});
}

// cb(periods). Never fails: without them there are just no condition words.
function getPeriods(url, cb) {
	if (!url) return cb([]);
	http.getJSON(url, function (err, json) {
		cb(!err && json.properties && json.properties.periods || []);
	});
}

// cb(err, {grid, periods, obs}). grid is the grid's properties.
function getWeather(loc, cb) {
	getPoint(loc, function (err, point) {
		if (err) return cb(err);
		http.getJSON(point.grid, function (err2, json) {
			if (err2) {
				// Cached URLs may have moved; the next refresh resolves them again.
				if (err2.status >= 400 && err2.status < 500) {
					try { localStorage.removeItem(pointKey(loc)); } catch (e) {}
				}
				return cb(err2);
			}
			var out = { grid: json.properties || {} };
			var waiting = 2;
			function arrived() {
				if (--waiting === 0) cb(null, out);
			}
			getObservation(point.stations, function (obs) {
				out.obs = obs;
				arrived();
			});
			getPeriods(point.hourly, function (periods) {
				out.periods = periods;
				arrived();
			});
		});
	});
}

function clearCache() {
	var keys = [];
	for (var i = 0; i < localStorage.length; i++) {
		var k = localStorage.key(i);
		if (k && k.indexOf(CACHE_PREFIX) === 0) keys.push(k);
	}
	keys.forEach(function (k) { localStorage.removeItem(k); });
}

module.exports = { getWeather: getWeather, clearCache: clearCache };
