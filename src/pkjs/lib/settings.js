// Clay's saved settings.
function load() {
	var raw = {};
	try {
		raw = JSON.parse(localStorage.getItem('clay-settings')) || {};
	} catch (e) {}
	return {
		usePhone: raw.UsePhone !== false,
		city: String(raw.City || '').trim(),
		state: String(raw.State || ''),
		metric: raw.Units === 'si',
		cloudGray: raw.CloudColors === 'gray'
	};
}

// A number that changes when a setting that changes the forecast does. The watch
// saves it with each forecast, to tell whether the saved one still applies.
function fingerprint(s) {
	var text = [s.usePhone, s.city.toUpperCase(), s.state, s.metric].join('|');
	var hash = 0;
	for (var i = 0; i < text.length; i++) {
		hash = (hash * 31 + text.charCodeAt(i)) | 0;
	}
	return hash;
}

module.exports = { load: load, fingerprint: fingerprint };
