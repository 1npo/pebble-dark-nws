# User guide

How to install and read DarkNWS, the pebble-dark-nws watch app. To change its code, see the [developer guide](developer-guide.md).

- [Install the app](#install-the-app)
- [Read the screen](#read-the-screen)
- [Loading, updating and errors](#loading-updating-and-errors)
- [Use the buttons](#use-the-buttons)
- [Settings](#settings)
- [Location and privacy](#location-and-privacy)
- [Troubleshooting](#troubleshooting)
- [Limitations](#limitations)

## Install the app

Install it from the [Pebble Appstore listing](https://apps.repebble.com/2133c47951fa4700a09a527e) on a Pebble Time 2, Pebble Time, Pebble Time Steel, Pebble 2 or Pebble 2 Duo. Then open **DarkNWS** from the app menu on the watch, and allow location access if your phone asks.

To build it yourself instead, you need one of those watches paired with the Pebble phone app, and a computer with the [Pebble SDK](https://developer.repebble.com), `git` and [npm](https://nodejs.org).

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

5. **Open DarkNWS** from the app menu on the watch, and allow location access if your phone asks.

To upgrade, run `git pull` and repeat step 4. To remove it, delete the app in the Pebble phone app.

## Read the screen

![The temperature chart](screenshots/emery_temperature.png)

### Current conditions

From the top:

| Shows | Notes |
|---|---|
| Temperature | With °F or °C |
| Condition | Such as `MOSTLY SUNNY` |
| Droplet | Dew point |
| Arrow | Wind speed in mph or km/h. The arrow points to where the wind comes **from**: ↖ is a northwest wind. |
| Umbrella | Chance of precipitation this hour |

- `G` after the wind speed is the gust speed: `9G25` is a 9 mph wind gusting to 25. The gust is left out when the row would not fit.
- A small circle in place of the arrow means calm, or no direction reported.
- `--` means the value is unknown.
- A leading `~` means the data is more than 2 hours old.
- The current values come from a nearby weather station where it reports them, and from the forecast otherwise. So `NOW` can differ sharply from the next hour.

The current conditions stay in place while you scroll.

### Hourly chart

The black strip names the chart and its unit, and its five dots show which one you're on. On the smaller screens some names are shorter (`DEW PT`), and the unit is left off when a [status note](#loading-updating-and-errors) needs the room. Each row below it is one hour, from `NOW` to 48 hours ahead. The thin bar on the right shows how far you have scrolled: at the top you are at `NOW`, at the bottom 48 hours out.

| Part of a row | Meaning |
|---|---|
| Bar on the left | Cloud cover. Color watches: sky blue (clear), pale blue, white, light gray, dark gray (overcast), or white, light gray and dark gray with the [gray setting](#settings). Black and white watches: white (clear), three dot patterns, black (overcast). |
| Time | `NOW`, then `10A`, `11A`, `12P`. Two digits (`15`) if your watch uses 24-hour time. |
| Words | The condition, shown only when it changes. Shortened to fit: `M CLDY` is mostly cloudy, `CHC RAIN` is a chance of rain. |
| Value | Further right means higher |
| Dotted line | Midnight, between `11P` and `12A` |

How far right a value sits depends on the chart:

| Chart | Left and right edges |
|---|---|
| Temperature, dew point | The lowest and highest of the 49 hours, spanning at least 20 °F (11 °C) |
| Wind | 0 and the highest speed, at least 20 mph (32 km/h) |
| Precipitation, thunder | 0% and 100% |

## Loading, updating and errors

The app asks for a new forecast when you open it, on each new hour while it stays open, and when you [hold Select](#use-the-buttons). Opening it within 10 minutes of the last forecast shows that one without asking again. The watch keeps the last forecast, drops hours that have passed, and shows what is left while it waits.

With a forecast on screen, a note takes the place of the five dots:

| Note | Meaning |
|---|---|
| `UPDATING` | Waiting for the phone |
| `NO PHONE` | The watch isn't connected to the phone, or no answer came within a minute |
| `NO NETWORK` | The phone couldn't reach the weather service |
| `NO LOCATION` | The phone couldn't find where you are |
| `NO NWS` | You are outside the area NWS covers |
| `NO DATA` | The weather service sent nothing usable |
| `BAD CITY` | The city in the [settings](#settings) wasn't found |

With no forecast to show (a first launch, or a saved one that has run out), the whole screen says `Loading…`, `No reply from the phone`, `No network`, `No location`, `Outside the area NWS covers`, `No weather data` or `City not found`.

## Use the buttons

| Button | Does |
|---|---|
| Select | Next chart: temperature, dew point, wind, precipitation, thunder, then temperature again. The hours on screen stay the same, so you can compare them. |
| Hold Select | Fetches a new forecast now |
| Up, Down | Scrolls 3 hours. Hold to keep scrolling. |
| Back | Exits |

## Settings

In the Pebble phone app, open the settings of DarkNWS while the app is open on the watch. Change what you need and tap **Save**.

| Setting | Does | Default |
|---|---|---|
| Use phone location | Gets the forecast for where your phone is | On |
| City, State | The place to use when phone location is off or unavailable. Enter a city or town name, such as `Denver`. | No city |
| Units | °F and mph, or °C and km/h | °F and mph |
| Cloud bar colors | **Color**, or **Gray**: white under 25% cover, light gray to 69%, dark gray above. Color watches only. | Color |

A change of location or units fetches a new forecast right away. Until it arrives, or if it fails, the watch shows the old one.

## Location and privacy

With **Use phone location** on, each update asks your phone for its location and sends it, rounded to 4 decimal places (about 10 m), to `api.weather.gov`. If the app uses the city from [settings](#settings) instead, it sends the city and state to the US Census Bureau (`tigerweb.geo.census.gov`) to find its coordinates, and sends those to `api.weather.gov`. The watch stores the last forecast, not your location; the phone keeps your settings, the city's coordinates, and the forecast addresses for each point.

## Troubleshooting

| Message or symptom | Cause and fix |
|---|---|
| `unrecognized -march target: native` during the build | Your shell exports `CFLAGS` for your computer. Build with `env -u CFLAGS pebble build`. |
| `FileNotFoundError` naming `IosevkaTermNerdFont-Bold.ttf`, or `'NoneType' object has no attribute 'relpath'`, during the build | The font is missing from `resources/fonts/`. Add it, as in step 2 of [Install the app](#install-the-app). |
| `pebble install --cloudpebble` reports an authentication error | Run `pebble login --cloudpebble`, then install again. |
| `NO LOCATION` | Turn on location on your phone, and allow the Pebble app to use it. Or enter a city and state in [Settings](#settings). |
| `BAD CITY` or `City not found` | Check the spelling and the state. Use the name of a city or town, not a county or neighborhood. |
| `NO PHONE` or `No reply from the phone` | Check that the watch is connected in the Pebble phone app, then close and reopen the app. |
| `NO NETWORK` | Check the phone's internet connection, then close and reopen the app. |

To see the app's logs, run `pebble install --cloudpebble --logs`.

## Limitations

- Hours are labeled in the watch's time zone.
- No support for the original Pebble and Pebble Steel (`aplite`) or the round watches.
- A long condition is cut off with `…` on the smaller screens.
- NWS covers the US and its territories only.
