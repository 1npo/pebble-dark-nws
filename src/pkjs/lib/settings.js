// Clay's saved settings. The settings page itself comes later.
function load() {
	var raw = {};
	try {
		raw = JSON.parse(localStorage.getItem('clay-settings')) || {};
	} catch (e) {}
	return {
		usePhone: raw.UsePhone !== false,
		city: String(raw.City || '').trim(),
		state: String(raw.State || ''),
		metric: raw.Units === 'si'
	};
}

module.exports = { load: load };
