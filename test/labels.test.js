var assert = require('assert');
var labels = require('../src/pkjs/lib/labels');

function is(text, full, brief) {
	assert.deepStrictEqual(labels.label(text), { full: full, brief: brief });
}

is('Mostly Sunny', 'MOSTLY SUNNY', 'M SUNNY');
is('Partly Cloudy', 'PARTLY CLOUDY', 'P CLDY');
is('Chance Rain Showers', 'CHANCE RAIN SHOWERS', 'CHC RAIN');
is('Slight Chance Light Snow', 'SLIGHT CHANCE LIGHT SNOW', 'CHC SNOW');
is('Slight Chance Rain And Snow Showers', 'SLT CHC RAIN AND SNOW SHWRS', 'CHC MIX');
is('Chance Showers And Thunderstorms', 'CHANCE SHOWERS AND TSTMS', 'CHC TSTM');
is('T-storms Likely', 'THUNDERSTORMS LIKELY', 'STORMS');
is('Sunny then Slight Chance Rain Showers', 'SUNNY', 'SUNNY');
is('Fog/Mist', 'FOG MIST', 'FOG');
is('Overcast', 'OVERCAST', 'OVERCAST');
is('Mostly Cloudy and Breezy', 'MOSTLY CLOUDY AND BREEZY', 'M CLDY');
assert.strictEqual(labels.label(''), null);
assert.strictEqual(labels.label(undefined), null);

assert.strictEqual(labels.condition('Slight Chance Rain And Snow Showers'),
	'SLT CHC RAIN AND SNOW SHWRS');
assert.strictEqual(labels.condition('Mostly Sunny'), 'MOSTLY SUNNY');
assert.strictEqual(labels.condition(null), '');

// The limits hold for any wording.
['Slight Chance Freezing Drizzle And Scattered Snow Showers And Patchy Freezing Fog',
 'Isolated Showers And Thunderstorms Likely And Areas Of Smoke',
 'Supercalifragilisticexpialidocious Weather Conditions',
 'Widespread Frost', 'Blowing Dust', 'Ice Crystals', 'Very Unusual-Phenomenon'
].forEach(function (text) {
	var l = labels.label(text);
	var c = labels.condition(text);
	assert(l.full.length <= 27, l.full);
	assert(l.brief.length <= 8, l.brief);
	assert(c.length <= 31, c);
	assert(!/[-\/|\n]/.test(l.full + l.brief + c), text);
});
console.log('ok');
