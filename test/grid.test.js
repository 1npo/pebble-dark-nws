var assert = require('assert');
var grid = require('../src/pkjs/lib/grid');

var H = grid.HOUR_MS;
var start = Date.parse('2026-12-23T12:00:00Z');

assert.strictEqual(grid.parseDuration('PT1H'), H);
assert.strictEqual(grid.parseDuration('P1DT6H'), 30 * H);
assert.strictEqual(grid.parseDuration('P7DT13H'), 181 * H);
assert.strictEqual(grid.parseDuration('P2D'), 48 * H);
assert.strictEqual(grid.parseDuration('PT30M'), H / 2);
assert.strictEqual(grid.parseDuration('junk'), 0);

// An interval that began before the start hour, a gap, and one past the end.
assert.deepStrictEqual(grid.expand([
	{ validTime: '2026-12-23T10:00:00+00:00/PT3H', value: 1 },
	{ validTime: '2026-12-23T08:00:00-07:00/PT2H', value: 2 },
	{ validTime: '2026-12-23T17:00:00+00:00/P1DT6H', value: 3 }
], start, 7), [1, undefined, undefined, 2, 2, 3, 3]);
assert.deepStrictEqual(grid.expand([
	{ validTime: '2026-12-22T12:00:00+00:00/P1DT2H', value: 4 }
], start, 3), [4, 4, undefined]);
assert.deepStrictEqual(grid.expand(undefined, start, 2), [undefined, undefined]);

function iv(hour, hours, value) {
	return {
		validTime: new Date(start + hour * H).toISOString() + '/PT' + hours + 'H',
		value: value
	};
}
function storm(coverage) {
	return [{ coverage: coverage, weather: 'thunderstorms' }];
}

assert.strictEqual(grid.thunderFromWeather(storm('slight_chance')), 20);
assert.strictEqual(grid.thunderFromWeather(storm('scattered')), 40);
assert.strictEqual(grid.thunderFromWeather(storm('likely')), 70);
assert.strictEqual(grid.thunderFromWeather(storm('definite')), 90);
assert.strictEqual(grid.thunderFromWeather(storm(null)), 20);
assert.strictEqual(grid.thunderFromWeather([{ coverage: 'definite', weather: 'rain' }]), 0);
assert.strictEqual(grid.thunderFromWeather(storm('chance').concat(storm('likely'))), 70);

// Present: the grid's own number wins and nothing is flagged.
var built = grid.build({
	temperature: { values: [iv(0, 49, 1)] },
	probabilityOfThunder: { values: [iv(0, 49, 7)] },
	weather: { values: [iv(0, 49, storm('definite'))] }
}, start);
assert.strictEqual(built.rows.length, 49);
assert.strictEqual(built.rows[0].thunder, 7);
assert.strictEqual(built.thunderEstimated, false);
assert.strictEqual(built.rows[0].dewpoint, null);

// Partly present: the rest is estimated from `weather`.
built = grid.build({
	probabilityOfThunder: { values: [iv(0, 2, 5)] },
	weather: { values: [iv(0, 3, storm('chance')), iv(3, 1, [])] }
}, start);
assert.deepStrictEqual(built.rows.slice(0, 5).map(function (r) { return r.thunder; }),
	[5, 5, 40, 0, null]);
assert.strictEqual(built.thunderEstimated, true);

// Absent altogether: missing, and nothing to flag.
built = grid.build({}, start);
assert.strictEqual(built.rows[0].thunder, null);
assert.strictEqual(built.thunderEstimated, false);

assert.strictEqual(grid.temperature(-40, false), -40);
assert.strictEqual(grid.temperature(20, false), 68);
assert.strictEqual(grid.temperature(20, true), 20);
assert.strictEqual(Math.round(grid.speed(16.09344, false)), 10);
assert.strictEqual(grid.speed(16, true), 16);
assert.deepStrictEqual([0, 22, 23, 90, 315, 337, 338, 360].map(grid.sector),
	[0, 0, 1, 2, 7, 7, 0, 0]);
console.log('ok');
