var Clay = require('@rebble/clay');
var clayConfig = require('./lib/config');
var settings = require('./lib/settings');
var location = require('./lib/location');
var geocode = require('./lib/geocode');
var nws = require('./lib/nws');
var encode = require('./lib/encode');

var RETRY_MS = 2000;
var clay = new Clay(clayConfig, null, { autoHandleEvents: false });
var inFlight = false;
var again = false; // the settings changed while a refresh was in flight

function send(dict, retried) {
	Pebble.sendAppMessage(dict, null, function () {
		if (!retried) setTimeout(function () { send(dict, true); }, RETRY_MS);
	});
}

function failureStatus(err) {
	if (err.kind === 'network') return encode.STATUS.NETWORK;
	if (err.kind === 'outside') return encode.STATUS.OUTSIDE;
	return encode.STATUS.NO_DATA;
}

function refresh() {
	if (inFlight) return;
	inFlight = true;

	var s = settings.load();

	function done(dict) {
		inFlight = false;
		// What was fetched is for the old settings, so fetch again instead.
		if (again) {
			again = false;
			return refresh();
		}
		dict.CloudGray = settings.load().cloudGray ? 1 : 0;
		dict.Config = settings.fingerprint(s);
		console.log('sending status ' + dict.Status);
		send(dict);
	}
	function fail(err) {
		console.log('refresh failed: ' + err.message);
		done({ Status: failureStatus(err) });
	}

	location.locate(s, function (err, loc, reason) {
		if (err) return fail(err);
		if (!loc) {
			return done({
				Status: reason === 'not_found' ?
					encode.STATUS.NOT_FOUND : encode.STATUS.NO_LOCATION
			});
		}
		nws.getWeather(loc, function (err2, weather) {
			if (err2) return fail(err2);
			var dict;
			// A surprise in the data must not leave a refresh "in flight".
			try {
				dict = encode.encodeForecast(weather, s.metric, Date.now());
			} catch (e) {
				return fail({ kind: 'data', message: String(e) });
			}
			done(dict || { Status: encode.STATUS.NO_DATA });
		});
	});
}

// The watch asks for a forecast if what it has saved is old, or was fetched
// with other settings.
Pebble.addEventListener('ready', function () {
	var s = settings.load();
	send({ Ready: 1, Config: settings.fingerprint(s), CloudGray: s.cloudGray ? 1 : 0 });
});

Pebble.addEventListener('appmessage', function (e) {
	if (e.payload.Request !== undefined) refresh();
});

Pebble.addEventListener('showConfiguration', function () {
	Pebble.openURL(clay.generateUrl());
});

Pebble.addEventListener('webviewclosed', function (e) {
	if (!e || !e.response) return;
	var before = settings.fingerprint(settings.load());
	clay.getSettings(e.response, false);
	var after = settings.load();
	// On its own, so the colors change at once, without a fetch.
	send({ CloudGray: after.cloudGray ? 1 : 0 });
	if (settings.fingerprint(after) === before) return;
	geocode.clearCache();
	nws.clearCache();
	if (inFlight) {
		again = true;
	} else {
		refresh();
	}
});
