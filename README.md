# pebble-dark-nws

A weather app for the Pebble Time 2 that shows current conditions and 48 hours of hourly forecast from the US National Weather Service, in the style of Dark Sky.

> [!NOTE]
> **In development (2026-12-23):** the app shows made-up sample weather. The phone already fetches real NWS data, but the watch doesn't display it yet.

## Screenshots

Each row is an hour. The further right a value sits, the higher it is, so the column of values draws the shape of the day. The bar on the left is cloud cover: blue for clear, then paler to gray.

| Temperature | Dew point | Wind |
|---|---|---|
| ![Temperature chart](docs/screenshots/emery_temperature.png) | ![Dew point chart](docs/screenshots/emery_dew-point.png) | ![Wind chart with direction arrows](docs/screenshots/emery_wind.png) |

| Precipitation | Thunder | Scrolled past midnight |
|---|---|---|
| ![Chance of precipitation chart](docs/screenshots/emery_precipitation.png) | ![Chance of thunder chart](docs/screenshots/emery_thunder.png) | ![Temperature chart overnight, with a dotted line at midnight](docs/screenshots/emery_overnight.png) |

The screenshots come from the emulator with sample values.

## Controls

| Button | Does |
|---|---|
| Select | Shows the next chart, keeping the same hours on screen |
| Up, Down | Scrolls 3 hours; hold to keep scrolling |
| Back | Exits |

## Build and install

You need the [Pebble SDK](https://developer.repebble.com), a Pebble Time 2 paired with the Pebble phone app, and the font files `IosevkaTermNerdFont-Regular.ttf` and `IosevkaTermNerdFont-Bold.ttf`, which are not in this repository. Take them from `IosevkaTerm.zip` on the [Nerd Fonts downloads page](https://www.nerdfonts.com/font-downloads).

```sh
mkdir -p resources/fonts
cp <path to>/IosevkaTermNerdFont-{Regular,Bold}.ttf resources/fonts/
pebble login --cloudpebble     # once
env -u CFLAGS pebble build     # drops host CFLAGS, which the ARM compiler rejects
pebble install --cloudpebble   # sends it to your watch through your phone
```

## Goals and status

A small, readable take on Dark Sky's hourly view, using free NWS data. Weather covers the US and its territories only.

Status: experimental. A personal project with one maintainer, for the Pebble Time 2 (`emery`) only.

## Documentation

For wearers, in the [user guide](docs/user-guide.md):

- [Install the app](docs/user-guide.md#install-the-app)
- [Read the screen](docs/user-guide.md#read-the-screen)
- [Troubleshooting](docs/user-guide.md#troubleshooting)
- [Limitations](docs/user-guide.md#limitations)

For developers, in the [developer guide](docs/developer-guide.md):

- [Getting started](docs/developer-guide.md#getting-started)
- [Architecture](docs/developer-guide.md#architecture)
- [How to make changes](docs/developer-guide.md#how-to-make-changes)
- [Testing](docs/developer-guide.md#testing)

## Acknowledgements

- The design follows [Dark Sky](https://nightingaledvs.com/dark-sky-weather-data-viz/)'s hourly view.
- All text is set in [Iosevka](https://github.com/be5invis/Iosevka) by Renzhi Li (aka Belleve Invis), in the [Nerd Fonts](https://github.com/ryanoasis/nerd-fonts) IosevkaTerm build, used under the SIL Open Font License, Version 1.1.
- Weather comes from the [National Weather Service](https://www.weather.gov/documentation/services-web-api), and city lookup from the US Census Bureau's TIGERweb.
- This project was built with assistance from Claude.

## License

MIT. See [LICENSE](LICENSE).
