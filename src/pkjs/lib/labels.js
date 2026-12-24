// NWS condition wording, shortened for the watch. All results are capitals
// without hyphens or slashes.
var FULL_MAX = 27;      // a chart row's long form
var BRIEF_MAX = 8;      // its short form: 8 characters fill the watch's column
var CONDITION_MAX = 31; // the current condition, on one line at the smallest size
var CONDITION_FITS = 28;

// Applied one at a time, only until the text is short enough.
var SHORTER = [
	[/\bSLIGHT CHANCE\b/g, 'SLT CHC'],
	[/\bTHUNDERSTORMS\b/g, 'TSTMS'],
	[/\bSHOWERS\b/g, 'SHWRS'],
	[/\bCHANCE\b/g, 'CHC'],
	[/\bSCATTERED\b/g, 'SCTD'],
	[/\bISOLATED\b/g, 'ISO'],
	[/\bFREEZING\b/g, 'FRZ'],
	[/\bDRIZZLE\b/g, 'DRZL'],
	[/\bLIKELY\b/g, 'LKLY'],
	[/\bWIDESPREAD\b/g, 'WDSPRD'],
	[/\bPATCHY\b/g, 'PTCHY'],
	[/\bAREAS OF /g, ''],
	[/\bMOSTLY\b/g, 'M'],
	[/\bPARTLY\b/g, 'P'],
	[/\bAND\b/g, '&']
];

// What is falling or in the air, worst first: [pattern, alone, after "CHC "].
var WEATHER = [
	[/TORNADO|FUNNEL|WATER ?SPOUT/, 'TORNADO', 'TORN'],
	[/HURRICANE/, 'HURCN', 'HURR'],
	[/TROPICAL/, 'TROPICAL', 'TROP'],
	[/THUNDER|T ?STORM/, 'STORMS', 'TSTM'],
	[/BLIZZARD/, 'BLIZZARD', 'SNOW'],
	[/FREEZING (RAIN|DRIZZLE|SPRAY)/, 'FRZ RAIN', 'ICE'],
	[/SLEET|ICE PELLETS|HAIL/, 'SLEET', 'ICE'],
	[/WINTRY MIX|(RAIN|DRIZZLE).*SNOW|SNOW.*(RAIN|DRIZZLE)/, 'MIX', 'MIX'],
	[/FLURRIES/, 'FLURRIES', 'SNOW'],
	[/SNOW/, 'SNOW', 'SNOW'],
	[/RAIN SHOWERS|SHOWERS/, 'SHWRS', 'RAIN'],
	[/DRIZZLE/, 'DRIZZLE', 'DRZL'],
	[/RAIN/, 'RAIN', 'RAIN'],
	[/FOG|MIST/, 'FOG', 'FOG'],
	[/SMOKE/, 'SMOKE', 'SMOK'],
	[/HAZE/, 'HAZE', 'HAZE'],
	[/DUST|SAND/, 'DUST', 'DUST'],
	[/FROST/, 'FROST', 'FRST']
];

// Sky words, then what is left when NWS says nothing about the sky.
var SKY = [
	[/MOSTLY SUNNY/, 'M SUNNY'],
	[/MOSTLY CLEAR/, 'M CLEAR'],
	[/MOSTLY CLOUDY/, 'M CLDY'],
	[/PARTLY SUNNY/, 'P SUNNY'],
	[/PARTLY CLOUDY/, 'P CLDY'],
	[/OVERCAST/, 'OVERCAST'],
	[/CLOUDY/, 'CLOUDY'],
	[/SUNNY/, 'SUNNY'],
	[/CLEAR/, 'CLEAR'],
	[/FAIR/, 'FAIR'],
	[/BREEZY/, 'BREEZY'],
	[/WIND|BLUSTERY/, 'WINDY'],
	[/\bHOT\b/, 'HOT'],
	[/\bCOLD\b/, 'COLD']
];

function clean(text) {
	return String(text || '')
		.toUpperCase()
		.replace(/\bT-STORMS?\b/g, 'THUNDERSTORMS')
		// "Sunny then Slight Chance Rain": keep what holds now.
		.split(/\bTHEN\b/)[0]
		.replace(/[^A-Z0-9&' ]+/g, ' ')
		.replace(/\s+/g, ' ')
		.trim();
}

// Cut at a word, unless the first word alone is too long.
function cut(text, max) {
	if (text.length <= max) return text;
	var head = text.slice(0, max + 1);
	var space = head.lastIndexOf(' ');
	return text.slice(0, space > 0 ? space : max).trim();
}

function shorten(text, fits, max) {
	for (var i = 0; i < SHORTER.length && text.length > fits; i++) {
		text = text.replace(SHORTER[i][0], SHORTER[i][1]).replace(/\s+/g, ' ').trim();
	}
	return cut(text, max);
}

function brief(text) {
	var chance = /\bCHANCE\b|\bCHC\b/.test(text);
	var i;
	for (i = 0; i < WEATHER.length; i++) {
		if (WEATHER[i][0].test(text)) {
			return chance ? 'CHC ' + WEATHER[i][2] : WEATHER[i][1];
		}
	}
	for (i = 0; i < SKY.length; i++) {
		if (SKY[i][0].test(text)) return SKY[i][1];
	}
	return cut(text, BRIEF_MAX);
}

// {full, brief} for a chart row, or null if there are no words.
function label(text) {
	var t = clean(text);
	if (!t) return null;
	return { full: shorten(t, FULL_MAX, FULL_MAX), brief: brief(t) };
}

function condition(text) {
	return shorten(clean(text), CONDITION_FITS, CONDITION_MAX);
}

module.exports = { label: label, condition: condition };
