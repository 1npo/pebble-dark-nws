var assert = require('assert');
var fs = require('fs');
var path = require('path');
var encode = require('../src/pkjs/lib/encode');
var known = require('./fixtures/hours-rows');

var H = 3600 * 1000;
var now = Date.parse('2026-12-23T12:20:00Z');
var startMs = Date.parse('2026-12-23T12:00:00Z');

var bytes = [];
known.forEach(function (k) {
	bytes = bytes.concat(encode.encodeRow(k[0], k[1], k[2]));
});
assert.deepStrictEqual(bytes,
	Array.from(fs.readFileSync(path.join(__dirname, 'fixtures/hours.bin'))));

function iv(value) {
	return { values: [{ validTime: '2026-12-23T12:00:00+00:00/P2DT1H', value: value }] };
}
function period(hour, text) {
	return {
		startTime: new Date(startMs + hour * H).toISOString(),
		endTime: new Date(startMs + (hour + 1) * H).toISOString(),
		shortForecast: text
	};
}
function row(message, i) {
	var b = Buffer.from(message.Hours.slice(i * 11, (i + 1) * 11));
	return {
		temp: b.readInt16LE(0), dewpoint: b.readInt16LE(2), wind: b[4], gust: b[5],
		dir: b[6], precip: b[7], thunder: b[8], sky: b[9], label: b[10]
	};
}
function weather(obs, periods) {
	return {
		grid: {
			temperature: iv(10), dewpoint: iv(0), windSpeed: iv(16.09344),
			windGust: iv(32.18688), windDirection: iv(180), skyCover: iv(50),
			probabilityOfPrecipitation: iv(30), probabilityOfThunder: iv(0)
		},
		periods: periods || [period(0, 'Sunny'), period(1, 'Sunny'),
			period(2, 'Chance Rain'), period(3, 'Sunny')],
		obs: obs
	};
}
function v(value) { return { value: value }; }

// A full observation replaces row 0 only.
var m = encode.encodeForecast(weather({
	timestamp: '2026-12-23T11:53:00+00:00', textDescription: 'Light Rain',
	temperature: v(20), dewpoint: v(5), windSpeed: v(8.04672), windGust: v(48.28032),
	windDirection: v(270)
}), false, now);
assert.strictEqual(m.Status, 0);
assert.strictEqual(m.StartTime, startMs / 1000);
assert.strictEqual(m.ObsTime, Date.parse('2026-12-23T11:53:00Z') / 1000);
assert.strictEqual(m.Flags, 0);
assert.strictEqual(m.Condition, 'LIGHT RAIN');
assert.strictEqual(m.Hours.length, 49 * 11);
assert.deepStrictEqual(row(m, 0), { temp: 68, dewpoint: 41, wind: 5, gust: 30,
	dir: 6, precip: 30, thunder: 0, sky: 50, label: 0 });
assert.deepStrictEqual(row(m, 1), { temp: 50, dewpoint: 32, wind: 10, gust: 20,
	dir: 4, precip: 30, thunder: 0, sky: 50, label: 1 });
assert.strictEqual(row(m, 2).label, 2);
assert.strictEqual(row(m, 3).label, 1);
assert.strictEqual(row(m, 4).label, 255);
// Row 0 has the station's words, the others the forecast's.
assert.strictEqual(m.Labels, 'LIGHT RAIN|RAIN\nSUNNY|SUNNY\nCHANCE RAIN|CHC RAIN');

// A partial observation, as from KBKF: each missing field keeps the forecast.
m = encode.encodeForecast(weather({
	timestamp: '2026-12-23T11:53:00+00:00', textDescription: '',
	temperature: v(20), dewpoint: v(null), windSpeed: v(null), windGust: v(48.28032),
	windDirection: v(null)
}), false, now);
assert.strictEqual(row(m, 0).temp, 68);
assert.strictEqual(row(m, 0).dewpoint, 32);
assert.strictEqual(row(m, 0).wind, 10);
assert.strictEqual(row(m, 0).gust, 30);
assert.strictEqual(row(m, 0).dir, 4);
assert.strictEqual(m.Condition, 'SUNNY'); // from the hourly forecast

// No observation (none fresh enough), and no hourly forecast either.
m = encode.encodeForecast(weather(null, []), true, now);
assert.strictEqual(m.ObsTime, 0);
assert.strictEqual(m.Flags, 1);
assert.strictEqual(m.Condition, '');
assert.strictEqual(m.Labels, '');
assert.deepStrictEqual(row(m, 0), { temp: 10, dewpoint: 0, wind: 16, gust: 32,
	dir: 4, precip: 30, thunder: 0, sky: 50, label: 255 });

// Only 16 labels fit; later words get none.
var many = [];
for (var i = 0; i < 20; i++) many.push(period(i, 'Thing ' + i));
m = encode.encodeForecast(weather(null, many), false, now);
assert.strictEqual(m.Labels.split('\n').length, 16);
assert.strictEqual(row(m, 15).label, 15);
assert.strictEqual(row(m, 16).label, 255);

assert.strictEqual(encode.encodeForecast({ grid: {} }, false, now), null);
console.log('ok');
