var geocode = require('./geocode');

var TIMEOUT_MS = 10000;
// An old fix is fine: the forecast grid is 2.5 km across.
var MAX_AGE_MS = 10 * 60 * 1000;

function round4(n) {
	return Math.round(n * 10000) / 10000;
}

function fromPhone(cb) {
	var done = false;
	function finish(loc) {
		if (done) return;
		done = true;
		clearTimeout(timer);
		cb(loc);
	}
	// Some phones never call back, whatever the timeout option says.
	var timer = setTimeout(function () { finish(null); }, TIMEOUT_MS + 2000);
	if (typeof navigator === 'undefined' || !navigator.geolocation) return finish(null);
	navigator.geolocation.getCurrentPosition(function (pos) {
		finish({
			lat: round4(pos.coords.latitude),
			lon: round4(pos.coords.longitude)
		});
	}, function () {
		finish(null);
	}, { timeout: TIMEOUT_MS, maximumAge: MAX_AGE_MS });
}

// cb(err, loc, reason). With no loc and no err, reason is 'not_found' (the city
// in settings) or 'no_location'.
function locate(settings, cb) {
	function fromCity() {
		if (!settings.city || !settings.state) return cb(null, null, 'no_location');
		geocode.geocode(settings.city, settings.state, function (err, loc) {
			if (err) return cb(err);
			cb(null, loc, loc ? undefined : 'not_found');
		});
	}
	// With phone location off, the city is the only source.
	if (!settings.usePhone) return fromCity();
	fromPhone(function (loc) {
		if (loc) return cb(null, loc);
		fromCity();
	});
}

module.exports = { locate: locate };
