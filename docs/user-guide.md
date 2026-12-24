# User guide

How to install and read the pebble-dark-nws watch app. To change its code, see the [developer guide](developer-guide.md).

- [Install the app](#install-the-app)
- [Read the screen](#read-the-screen)
- [Loading, updating and errors](#loading-updating-and-errors)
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

5. **Open pebble-dark-nws** from the app menu on the watch, and allow location access if your phone asks.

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
- The current values come from a nearby weather station where it reports them, and from the forecast otherwise. So `NOW` can differ sharply from the next hour.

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

## Loading, updating and errors

The app asks for a new forecast when you open it, and on each new hour while it stays open. The watch keeps the last forecast, drops hours that have passed, and shows what is left while it waits.

With a forecast on screen, a note takes the place of the five dots:

| Note | Meaning |
|---|---|
| `UPDATING` | Waiting for the phone |
| `NO PHONE` | The watch isn't connected to the phone, or no answer came within a minute |
| `NO NETWORK` | The phone couldn't reach the weather service |
| `NO LOCATION` | The phone couldn't find where you are |
| `NO NWS` | You are outside the area NWS covers |
| `NO DATA` | The weather service sent nothing usable |
| `BAD CITY` | The city in the settings wasn't found. There is no settings page yet. |

With no forecast to show (a first launch, or a saved one that has run out), the whole screen says `Loading…`, `No reply from the phone`, `No network`, `No location`, `Outside the area NWS covers`, `No weather data` or `City not found`.

## Use the buttons

| Button | Does |
|---|---|
| Select | Next chart: temperature, dew point, wind, precipitation, thunder, then temperature again. The hours on screen stay the same, so you can compare them. |
| Up, Down | Scrolls 3 hours. Hold to keep scrolling. |
| Back | Exits |

## Location and privacy

Each time it updates, the app asks your phone for its location and sends it, rounded to 4 decimal places (about 10 m), to `api.weather.gov`. It sends nothing anywhere else. The watch stores the last forecast, not your location; the phone keeps the forecast addresses for that point for up to a day.

## Troubleshooting

| Message or symptom | Cause and fix |
|---|---|
| `unrecognized -march target: native` during the build | Your shell exports `CFLAGS` for your computer. Build with `env -u CFLAGS pebble build`. |
| `FileNotFoundError` naming `IosevkaTermNerdFont-Bold.ttf`, or `'NoneType' object has no attribute 'relpath'`, during the build | The font is missing from `resources/fonts/`. Add it, as in step 2 of [Install the app](#install-the-app). |
| `pebble install --cloudpebble` reports an authentication error | Run `pebble login --cloudpebble`, then install again. |
| `NO LOCATION` | Turn on location on your phone, and allow the Pebble app to use it. |
| `NO PHONE` or `No reply from the phone` | Check that the watch is connected in the Pebble phone app, then close and reopen the app. |
| `NO NETWORK` | Check the phone's internet connection, then close and reopen the app. |

To see the app's logs, run `pebble install --cloudpebble --logs`.

## Limitations

- No settings: °F, mph and the phone's location only.
- No way to refresh by hand: close and reopen the app.
- Hours are labeled in the watch's time zone.
- Pebble Time 2 (`emery`) only.
- NWS covers the US and its territories only.
