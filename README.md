# pebble-dark-nws

DarkNWS is a weather app for Pebble watches that shows current conditions and 48 hours of hourly forecast from the US National Weather Service, in the style of Dark Sky.

The phone fetches the forecast for where you are, or for a city you choose, and the watch keeps the last one, so it shows as soon as you open the app.

[Get it from the Pebble Appstore](https://apps.repebble.com/2133c47951fa4700a09a527e).

## Screenshots

Each row is an hour. The further right a value sits, the higher it is, so the column of values draws the shape of the day. The bar on the left is cloud cover. On color watches it is blue for clear, then paler to gray, or grays only if you prefer. On black and white watches it is white for clear, then a darker dot pattern up to solid black.

On the Pebble Time 2:

| Temperature | Dew point | Wind |
|---|---|---|
| ![Temperature chart](docs/screenshots/emery_temperature.png) | ![Dew point chart](docs/screenshots/emery_dew-point.png) | ![Wind chart with direction arrows](docs/screenshots/emery_wind.png) |

| Precipitation | Thunder | Scrolled past midnight |
|---|---|---|
| ![Chance of precipitation chart](docs/screenshots/emery_precipitation.png) | ![Chance of thunder chart](docs/screenshots/emery_thunder.png) | ![Temperature chart overnight, with a dotted line at midnight](docs/screenshots/emery_overnight.png) |

On the smaller screens:

| Pebble Time (`basalt`) | Pebble 2 (`diorite`) | Pebble 2 Duo (`flint`) |
|---|---|---|
| ![Temperature chart on a Pebble Time](docs/screenshots/basalt_temperature.png) | ![Wind chart on a Pebble 2](docs/screenshots/diorite_wind.png) | ![Precipitation chart on a Pebble 2 Duo](docs/screenshots/flint_precipitation.png) |

Every chart for every watch is in [`docs/screenshots/`](docs/screenshots/). The screenshots come from the emulator, with the NWS forecast for San Francisco on 2026-12-24.

## Controls

| Button | Does |
|---|---|
| Select | Shows the next chart, keeping the same hours on screen |
| Hold Select | Fetches a new forecast now |
| Up, Down | Scrolls 3 hours; hold to keep scrolling |
| Back | Exits |

## Settings

Open the app's settings in the Pebble phone app to choose the location, °F and mph or °C and km/h, and, on color watches, the cloud bar colors. See [Settings](docs/user-guide.md#settings).

## Build and install

To only use the app, install it from the Appstore. To build it yourself, you need the [Pebble SDK](https://developer.repebble.com), one of the [supported watches](#goals-and-status) paired with the Pebble phone app, and the font file `IosevkaTermNerdFont-Bold.ttf`, which is not in this repository. Take it from `IosevkaTerm.zip` on the [Nerd Fonts downloads page](https://www.nerdfonts.com/font-downloads).

```sh
mkdir -p resources/fonts
cp <path to>/IosevkaTermNerdFont-Bold.ttf resources/fonts/
pebble login --cloudpebble     # once
env -u CFLAGS pebble build     # drops host CFLAGS, which the ARM compiler rejects
pebble install --cloudpebble   # sends it to your watch through your phone
```

## Goals and status

A small, readable take on Dark Sky's hourly view, using free NWS data. Weather covers the US and its territories only.

Status: experimental. A personal project with one maintainer. Supported watches:

| Watch | Platform |
|---|---|
| Pebble Time 2 | `emery` |
| Pebble Time, Pebble Time Steel | `basalt` |
| Pebble 2 | `diorite` |
| Pebble 2 Duo | `flint` |

The smaller screens have only been checked in the emulator. The original Pebble and Pebble Steel (`aplite`) and the round watches are not supported.

## Documentation

For wearers, in the [user guide](docs/user-guide.md):

- [Install the app](docs/user-guide.md#install-the-app)
- [Read the screen](docs/user-guide.md#read-the-screen)
- [Settings](docs/user-guide.md#settings)
- [Troubleshooting](docs/user-guide.md#troubleshooting)
- [Limitations](docs/user-guide.md#limitations)

For developers, in the [developer guide](docs/developer-guide.md):

- [Getting started](docs/developer-guide.md#getting-started)
- [Architecture](docs/developer-guide.md#architecture)
- [How to make changes](docs/developer-guide.md#how-to-make-changes)
- [Testing](docs/developer-guide.md#testing)

## Acknowledgements

- The settings page is built with [Clay](https://github.com/pebble-dev/clay).
- The design follows [Dark Sky](https://nightingaledvs.com/dark-sky-weather-data-viz/)'s hourly view.
- The temperature is set in [Iosevka](https://github.com/be5invis/Iosevka) by Renzhi Li (aka Belleve Invis), in the [Nerd Fonts](https://github.com/ryanoasis/nerd-fonts) IosevkaTerm build, used under the SIL Open Font License, Version 1.1.
- Weather comes from the [National Weather Service](https://www.weather.gov/documentation/services-web-api), and city lookup from the US Census Bureau's TIGERweb.
- This project was built with assistance from Claude.

## License

MIT. See [LICENSE](LICENSE).
