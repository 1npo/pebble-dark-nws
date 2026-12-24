// Stands in for PebbleKit JS: runs index.js against canned responses.
var path = require('path');

var SRC = path.join(__dirname, '../src/pkjs');

function define(name, value) {
	Object.defineProperty(global, name, { value: value, configurable: true, writable: true });
}

// options: now, respond(url) -> {status, body} or null for no network,
// position ({latitude, longitude} or null), settings (Clay's).
// Returns {sent, urls, fire(event, data)}. All of it runs synchronously.
function start(options) {
	var store = {};
	var handlers = {};
	var phone = { sent: [], urls: [] };

	if (options.settings) store['clay-settings'] = JSON.stringify(options.settings);
	Date.now = function () { return options.now; };
	define('localStorage', {
		getItem: function (k) { return store.hasOwnProperty(k) ? store[k] : null; },
		setItem: function (k, v) { store[k] = String(v); },
		removeItem: function (k) { delete store[k]; }
	});
	define('navigator', {
		geolocation: {
			getCurrentPosition: function (ok, fail) {
				if (options.position) ok({ coords: options.position }); else fail({});
			}
		}
	});
	define('XMLHttpRequest', function () {
		this.open = function (method, url) { this.url = url; };
		this.setRequestHeader = function () {};
		this.abort = function () {};
		this.send = function () {
			phone.urls.push(this.url);
			var r = options.respond(this.url);
			if (!r) return this.onerror();
			this.status = r.status;
			this.responseText = JSON.stringify(r.body);
			this.onload();
		};
	});
	define('Pebble', {
		addEventListener: function (name, fn) { handlers[name] = fn; },
		sendAppMessage: function (dict, ok) { phone.sent.push(dict); if (ok) ok(); }
	});

	Object.keys(require.cache).forEach(function (k) {
		if (k.indexOf(SRC) === 0) delete require.cache[k];
	});
	require(path.join(SRC, 'index.js'));
	phone.fire = function (name, data) { handlers[name](data || {}); };
	return phone;
}

module.exports = { start: start };
