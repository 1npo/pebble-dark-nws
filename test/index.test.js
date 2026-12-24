var assert = require('assert');
var fake = require('./fake-phone');

var points = require('./fixtures/points.json');
var stations = require('./fixtures/stations.json');
var gridJson = require('./fixtures/grid.json');
var hourly = require('./fixtures/hourly.json');
var observation = require('./fixtures/observation.json');

console.log = function () {};
var now = Date.parse(hourly.properties.periods[0].startTime) + 30 * 60000;
var here = { latitude: 39.7392, longitude: -104.9903 };

function ok(body) { return { status: 200, body: body }; }

// ages: minutes old, for each station in turn.
function nws(ages, override) {
	return function (url) {
		var o = override && override(url);
		if (o !== undefined) return o;
		if (url.indexOf('/points/') >= 0) return ok(points);
		if (url === points.properties.forecastGridData) return ok(gridJson);
		if (url === points.properties.forecastHourly) return ok(hourly);
		if (url.indexOf(points.properties.observationStations) === 0) return ok(stations);
		var ids = stations.features.map(function (f) { return f.properties.stationIdentifier; });
		for (var i = 0; i < ids.length; i++) {
			if (url.indexOf('/stations/' + ids[i] + '/') < 0) continue;
			var p = JSON.parse(JSON.stringify(observation.properties));
			p.timestamp = new Date(now - ages[i] * 60000).toISOString();
			return ok({ properties: p });
		}
		return { status: 404, body: {} };
	};
}

function run(options) {
	options.now = now;
	var phone = fake.start(options);
	phone.fire('ready');
	assert.strictEqual(phone.sent.length, 1);
	assert.strictEqual(phone.sent[0].Ready, 1);
	assert.strictEqual(phone.urls.length, 0, 'nothing is fetched until asked');
	phone.sent = [];
	request(phone);
	assert.strictEqual(phone.sent.length, 1);
	return phone;
}

function request(phone) {
	phone.fire('appmessage', { payload: { Request: 1 } });
}

var phone = run({ position: here, respond: nws([10, 10, 10]) });
var m = phone.sent[0];
assert.strictEqual(m.Status, 0);
assert.strictEqual(m.StartTime, Math.floor(now / 3600000) * 3600);
assert.strictEqual(m.ObsTime, Math.floor((now - 10 * 60000) / 1000));
assert.strictEqual(m.Hours.length, 539);
assert(m.Condition.length > 0);
assert(m.Labels.length > 0);
assert(phone.urls[0].indexOf('/points/39.7392,-104.9903') > 0);
// Every hour of the fixture has a temperature.
for (var i = 0; i < 49; i++) {
	assert.notStrictEqual(Buffer.from(m.Hours).readInt16LE(i * 11), -32768, 'row ' + i);
}
// The whole message fits the watch's 2048 byte inbox.
var size = m.Hours.length + m.Labels.length + m.Condition.length + 8 * 11;
assert(size < 2048, size);

// A second request uses the cached point.
var before = phone.urls.length;
request(phone);
assert.strictEqual(phone.sent.length, 2);
assert(!phone.urls.slice(before).some(function (u) { return u.indexOf('/points/') >= 0; }));

// The first station is stale, so the second is used; all stale means none.
m = run({ position: here, respond: nws([120, 80, 5]) }).sent[0];
assert.strictEqual(m.ObsTime, Math.floor((now - 80 * 60000) / 1000));
m = run({ position: here, respond: nws([91, 500, 100]) }).sent[0];
assert.strictEqual(m.Status, 0);
assert.strictEqual(m.ObsTime, 0);

// Observation and hourly failures don't fail the refresh.
m = run({ position: here, respond: nws([10, 10, 10], function (url) {
	if (url.indexOf('/stations') >= 0 || url.indexOf('hourly') >= 0) return null;
}) }).sent[0];
assert.strictEqual(m.Status, 0);
assert.strictEqual(m.ObsTime, 0);
assert.strictEqual(m.Labels, '');

function status(options) {
	return run(options).sent[0].Status;
}

// Outside the US, no network, a failing server.
assert.strictEqual(status({ position: { latitude: 51.5, longitude: -0.12 },
	respond: function () { return { status: 404, body: {} }; } }), 6);
assert.strictEqual(status({ position: here, respond: function () { return null; } }), 3);
assert.strictEqual(status({ position: here, respond: nws([10, 10, 10], function (url) {
	if (url === points.properties.forecastGridData) return { status: 500, body: {} };
}) }), 1);

// Location: none at all, an unknown city, and the city as a fallback.
assert.strictEqual(status({ respond: nws([10, 10, 10]) }), 5);
var city = { City: 'Denver', State: 'CO' };
assert.strictEqual(status({ settings: city,
	respond: function () { return ok({ features: [] }); } }), 4);
var geocoder = function (url) {
	if (url.indexOf('tigerweb') >= 0) {
		return ok({ features: [{ attributes: { INTPTLAT: '+39.7', INTPTLON: '-104.9' } }] });
	}
};
phone = run({ settings: city, respond: nws([10, 10, 10], geocoder) });
assert.strictEqual(phone.sent[0].Status, 0);
assert(phone.urls.some(function (u) { return u.indexOf('/points/39.7,-104.9') >= 0; }));
// With phone location off, the city wins even though there is a position.
phone = run({ position: here, respond: nws([10, 10, 10], geocoder),
	settings: { UsePhone: false, City: 'Denver', State: 'CO' } });
assert(phone.urls[0].indexOf('tigerweb') >= 0);

// Settings: the page opens, and saving it applies them.
function save(phone, values) {
	var response = {};
	Object.keys(values).forEach(function (k) { response[k] = { value: values[k] }; });
	phone.sent = [];
	phone.urls.length = 0;
	phone.fire('webviewclosed', { response: encodeURIComponent(JSON.stringify(response)) });
}

phone = run({ position: here, respond: nws([10, 10, 10]) });
var first = phone.sent[0];
assert.strictEqual(first.Flags & 1, 0);
assert.strictEqual(first.CloudGray, 0);
phone.fire('showConfiguration');
assert.strictEqual(phone.opened, 'data:settings');

// Colors alone need no fetch.
save(phone, { CloudColors: 'gray' });
assert.deepStrictEqual(phone.sent, [{ CloudGray: 1 }]);
assert.strictEqual(phone.urls.length, 0);

// New units fetch again, resolving the point afresh, under a new fingerprint.
save(phone, { CloudColors: 'gray', Units: 'si' });
assert.strictEqual(phone.sent.length, 2);
assert.strictEqual(phone.sent[1].Flags & 1, 1);
assert.strictEqual(phone.sent[1].CloudGray, 1);
assert.notStrictEqual(phone.sent[1].Config, first.Config);
assert(phone.urls.some(function (u) { return u.indexOf('/points/') >= 0; }));

// The settings survive a restart: Ready carries the same fingerprint.
var saved = { Units: 'si', UsePhone: false, City: 'Denver', State: 'CO' };
var fetched = run({ respond: nws([10, 10, 10], geocoder), settings: saved }).sent[0];
var restarted = fake.start({ now: now, settings: saved, respond: nws([10, 10, 10]) });
restarted.fire('ready');
assert.strictEqual(restarted.sent[0].Config, fetched.Config);

// Saving while a fetch is running drops its result and fetches once more.
var held = [];
phone = fake.start({ now: now, position: here, respond: nws([10, 10, 10]) });
var Real = global.XMLHttpRequest;
global.XMLHttpRequest = function () {
	var xhr = new Real();
	var send = xhr.send;
	xhr.send = function () {
		var self = this;
		held.push(function () { send.call(self); });
	};
	return xhr;
};
request(phone);
save(phone, { Units: 'si' });
while (held.length) held.shift()();
assert.strictEqual(phone.sent.length, 2); // the colors, then one forecast
assert.strictEqual(phone.sent[1].Flags & 1, 1);

process.stdout.write('ok\n');
