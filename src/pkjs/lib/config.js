// The Clay settings page.
var states = Object.keys(require('./fips')).sort();

module.exports = [
	{ type: 'heading', defaultValue: 'Dark NWS' },
	{
		type: 'section',
		items: [
			{ type: 'heading', defaultValue: 'Location' },
			{ type: 'toggle', messageKey: 'UsePhone', label: 'Use phone location',
			  defaultValue: true },
			{ type: 'input', messageKey: 'City', label: 'City',
			  description: 'Used when phone location is off or unavailable.',
			  attributes: { placeholder: 'Denver' } },
			{ type: 'select', messageKey: 'State', label: 'State',
			  defaultValue: 'CO',
			  options: states.map(function (s) { return { label: s, value: s }; }) }
		]
	},
	{
		type: 'section',
		items: [
			{ type: 'heading', defaultValue: 'Display' },
			{ type: 'radiogroup', messageKey: 'Units', label: 'Units',
			  defaultValue: 'us',
			  options: [
				{ label: '°F and mph', value: 'us' },
				{ label: '°C and km/h', value: 'si' }
			  ] },
			{ type: 'radiogroup', messageKey: 'CloudColors', label: 'Cloud bar colors',
			  capabilities: ['COLOR'],
			  defaultValue: 'color',
			  options: [
				{ label: 'Color', value: 'color' },
				{ label: 'Gray', value: 'gray' }
			  ] }
		]
	},
	{ type: 'submit', defaultValue: 'Save' }
];
