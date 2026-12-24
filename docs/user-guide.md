# User guide

How to install and read the pebble-dark-nws watch app. To change its code, see the [developer guide](developer-guide.md).

> [!IMPORTANT]
> **In development (2026-12-23):** every number on screen is made-up sample weather. Don't plan your day by it.

- [Install the app](#install-the-app)
- [Read the screen](#read-the-screen)
- [Use the buttons](#use-the-buttons)
- [Location and privacy](#location-and-privacy)
- [Troubleshooting](#troubleshooting)
- [Limitations](#limitations)

## Install the app

You need a Pebble Time 2 paired with the Pebble phone app, and a computer with the [Pebble SDK](https://developer.repebble.com) and `git`.

1. **Get the code.**

   ```sh
   git clone https://github.com/1npo/pebble-dark-nws.git
   cd pebble-dark-nws
   ```

2. **Add the font.** Download `IosevkaTerm.zip` from the [Nerd Fonts downloads page](https://www.nerdfonts.com/font-downloads) and copy `IosevkaTermNerdFont-Bold.ttf` from it to `resources/fonts/`, creating the folder. Without it, the build fails (see [Troubleshooting](#troubleshooting)).
3. **Sign in once.** Run `pebble login --cloudpebble`.
4. **Build and send it to your watch.**

   ```sh
   env -u CFLAGS pebble build     # ends with 'build' finished successfully
   pebble install --cloudpebble
   ```

5. **Open pebble-dark-nws** from the app menu on the watch.

To upgrade, run `git pull` and repeat step 4. To remove it, delete the app in the Pebble phone app.

## Read the screen

![The temperature chart](screenshots/emery_temperature.png)

### Current conditions

From the top:

| Shows | Notes |
|---|---|
| Temperature | With °F |
| Condition | Such as `MOSTLY SUNNY` |
| Droplet | Dew point |
| Arrow | Wind speed in mph. The arrow points to where the wind comes **from**: ↖ is a northwest wind. |
| Umbrella | Chance of precipitation this hour |

- `G` after the wind speed is the gust speed: `9G25` is a 9 mph wind gusting to 25. The gust is left out when the row would not fit.
- A small circle in place of the arrow means calm, or no direction reported.
- `--` means the value is unknown.
- A leading `~` means the data is more than 2 hours old.

The current conditions stay in place while you scroll.

### Hourly chart

The black strip names the chart and its unit, and its five dots show which one you're on. Each row below it is one hour, from `NOW` to 48 hours ahead. The thin bar on the right shows how far you have scrolled: at the top you are at `NOW`, at the bottom 48 hours out.

| Part of a row | Meaning |
|---|---|
| Color bar | Cloud cover: sky blue (clear), pale blue, white, light gray, dark gray (overcast) |
| Time | `NOW`, then `10A`, `11A`, `12P`. Two digits (`15`) if your watch uses 24-hour time. |
| Words | The condition, shown only when it changes. Shortened to fit: `M CLDY` is mostly cloudy, `CHC RAIN` is a chance of rain. |
| Value | Further right means higher |
| Dotted line | Midnight, between `11P` and `12A` |

How far right a value sits depends on the chart:

| Chart | Left and right edges |
|---|---|
| Temperature, dew point | The lowest and highest of the 49 hours, spanning at least 20 °F |
| Wind | 0 and the highest speed, at least 20 mph |
| Precipitation, thunder | 0% and 100% |

## Use the buttons

| Button | Does |
|---|---|
| Select | Next chart: temperature, dew point, wind, precipitation, thunder, then temperature again. The hours on screen stay the same, so you can compare them. |
| Up, Down | Scrolls 3 hours. Hold to keep scrolling. |
| Back | Exits |

## Location and privacy

Although the watch shows sample data, the phone side of the app already runs when you open it:

- It asks for your phone's location, and you may see a permission prompt.
- It sends that location, rounded to 4 decimal places, to `api.weather.gov` to fetch the forecast.

It sends nothing anywhere else. There is no settings page yet.

## Troubleshooting

| Message or symptom | Cause and fix |
|---|---|
| `unrecognized -march target: native` during the build | Your shell exports `CFLAGS` for your computer. Build with `env -u CFLAGS pebble build`. |
| `FileNotFoundError` naming `IosevkaTermNerdFont-Bold.ttf`, or `'NoneType' object has no attribute 'relpath'`, during the build | The font is missing from `resources/fonts/`. Add it, as in step 2 of [Install the app](#install-the-app). |
| `pebble install --cloudpebble` reports an authentication error | Run `pebble login --cloudpebble`, then install again. |
| The weather doesn't match outside | Expected: it is sample data. |

To see the app's logs, run `pebble install --cloudpebble --logs`.

## Limitations

- Live weather isn't shown yet.
- No settings: °F and mph only.
- Pebble Time 2 (`emery`) only.
- NWS covers the US and its territories only.
