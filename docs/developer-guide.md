# Developer guide

How to build, test and change pebble-dark-nws. To install and use it, see the [user guide](user-guide.md).

- [Overview](#overview)
- [Getting started](#getting-started)
- [Repository layout](#repository-layout)
- [Architecture](#architecture)
- [How to make changes](#how-to-make-changes)
- [Testing](#testing)
- [Code conventions](#code-conventions)
- [Build and release](#build-and-release)
- [Publish to the app store](#publish-to-the-app-store)
- [Debugging](#debugging)
- [Gotchas](#gotchas)
- [LLM prompts](#llm-prompts)

## Overview

A watch app for the Pebble platforms `emery` (200x228), and `basalt`, `diorite` and `flint` (144x168). `diorite` and `flint` are black and white. The watch side is C with the Pebble SDK; the phone side is ES5 JavaScript (PebbleKit JS) that fetches NWS data.

## Getting started

You need the [Pebble SDK](https://developer.repebble.com), Node.js with npm, `gcc`, `clang-format`, and the font described in the [user guide](user-guide.md#install-the-app). `pebble build` installs the one package, Clay, with npm.

```sh
git clone https://github.com/1npo/pebble-dark-nws.git
cd pebble-dark-nws
mkdir -p resources/fonts
cp <path to>/IosevkaTermNerdFont-Bold.ttf resources/fonts/
env -u CFLAGS pebble build                             # build/pebble-dark-nws.pbw
for t in test/*.test.js; do node "$t" || break; done   # each file prints "ok"
test/run-c-tests.sh                                    # prints "ok"
clang-format --dry-run --Werror src/c/*.[ch] test/*.c  # silent when clean
pebble install --emulator emery --vnc
pebble screenshot --emulator emery --vnc --no-open shot.png
```

Use `env -u CFLAGS` if your shell exports host compiler flags: the ARM compiler rejects options such as `-march=native`. `--vnc` is for machines without a display.

## Repository layout

```
src/c/           watch code
src/pkjs/        phone code: index.js, and one module per job in lib/
resources/fonts/ the font you supply (gitignored; create it in a fresh clone)
test/            Node tests, C tests, fake-phone.js and fixtures/
docs/            these guides, screenshots/, store/ (listing text and icons), and plans/ (the build plan; history once done)
package.json     app metadata, message keys and resource list
wscript          build rules
```

`build/` is generated.

## Architecture

```mermaid
flowchart LR
    main[main.c] --> conditions[conditions.c]
    main --> chart[chart.c]
    main <--> comm[comm.c]
    comm <-->|AppMessage| index[src/pkjs/index.js]
    comm <--> storage[(persistent storage)]
    index --> location[location.js] --> census[US Census TIGERweb]
    index --> nws[nws.js] --> api[api.weather.gov]
    index --> encode[encode.js]
    index <--> clay[Clay settings page]
```

The watch saves every good forecast and restores it at launch. The phone fetches only when the watch sends `Request`, or when a saved settings change needs it.

The watch decides, because only it knows what it has saved. At launch the phone sends `Ready` with a fingerprint of the settings that change the forecast. The watch sends `Request` if its saved forecast is over 10 minutes old or carries another fingerprint. It also sends it on each new hour and when Select is held.

### Watch side

| File | Holds |
|---|---|
| `main.c` | Window, buttons, hourly tick, status messages and notes |
| `comm.c` | AppMessage, persistence, the current state, the cloud color setting |
| `layout.h` | Geometry, fonts and chart colors: one set for `emery`, one for the 144x168 watches |
| `forecast.c` | The data model, row decoding, dropping past hours |
| `scale.c` | Value ranges and horizontal positions |
| `conditions.c` | Top section |
| `chart.c` | Title strip, rows, scroll position and animation |
| `icons.c` | Wind arrow, droplet, umbrella |
| `sample.c` | Made-up weather, used when `SAMPLE_DATA` in `sample.h` is 1 |

`forecast.c` and `scale.c` make no Pebble calls, so the host tests can build them. Keep new logic that needs testing there.

**Saved forecast.** A header, the row bytes and the label text, each array split into 256 byte values (Pebble's limit per key). The header is written last, so a partial save is never restored. Raise `SAVE_VERSION` in `comm.c` when the layout changes.

### Phone side

| File in `src/pkjs/lib/` | Holds |
|---|---|
| `config.js` | The Clay settings page |
| `settings.js` | Saved settings (`UsePhone`, `City`, `State`, `Units`, `CloudColors`) and their fingerprint |
| `location.js` | Phone location, or the city in settings |
| `geocode.js`, `fips.js` | City and state to coordinates |
| `http.js` | JSON requests with a timeout |
| `nws.js` | The point, grid, observation and hourly requests |
| `grid.js` | Grid intervals to 49 hourly rows, and unit conversion |
| `labels.js` | Condition words, shortened |
| `encode.js` | The watch message |

The grid request must succeed. A failed observation or hourly forecast only leaves out current readings or condition words.

### Watch message

| Key | Content |
|---|---|
| `Request` | Watch to phone: refresh |
| `Ready` | Phone to watch: the phone code has started |
| `Config` | The settings fingerprint, sent with `Ready` and with every forecast or status |
| `CloudGray` | 1 for gray cloud bars. Sent with every message, and alone when settings are saved |
| `Status` | 0 OK, 1 no data, 3 network, 4 city not found, 5 no location, 6 outside NWS area |
| `StartTime` | Epoch seconds of the first row's hour |
| `ObsTime` | Epoch seconds of the observation, 0 if none |
| `Flags` | Bit 0 metric, bit 1 thunder estimated |
| `Condition` | The current condition, in capitals, at most 39 characters |
| `Hours` | 49 rows of 11 bytes |
| `Labels` | Up to 16 lines of `FULL\|BRIEF`, separated by newlines |

The other names in `messageKeys` (`UsePhone` to `CloudColors`) are the settings page's fields. They are never sent.

One row, little-endian: `int16` temperature, `int16` dew point, then `uint8` wind, gust, direction (0-7 for N to NW, 8 calm), precipitation, thunder, sky cover and label index. Missing is `-32768` for `int16` and `255` for `uint8`. The phone converts to the chosen units.

### Permissions

`usesPermissions` in `package.json` lists what the phone code may use: location, and each host it calls. **Add a new host there**, or the phone refuses the request. The emulator only warns.

### NWS data

| Need | Endpoint |
|---|---|
| Grid, hourly and station URLs (cached for a day) | `/points/{lat},{lon}` |
| Temperature, dew point, wind, sky cover, precipitation, thunder | `forecastGridData` |
| Current readings and condition | `/stations/{id}/observations/latest`, up to 3 stations, under 90 minutes old |
| Condition words for each hour | `forecastHourly` |

### Design decisions

- **A change of location or units clears the cached places and fetches again.** If a fetch is already running, its result is dropped and the fetch repeats.
- **Two layouts**, chosen at compile time by `PBL_PLATFORM_EMERY`. The 144x168 one has 6 rows, smaller fonts and shorter titles.
- **No `aplite`**, which has very little memory.
- **The small screens keep the condition words**, so their pills travel much less than on `emery`: `PILL_X_MIN` must leave room for the widest short word.
- **The chart is one custom `Layer`**, not a `ScrollLayer`, which would claim Up and Down.
- **Positions are scaled over all 49 rows**, not only the visible ones, so the curve doesn't shift while scrolling.
- **The observation is merged field by field** over the forecast, because stations often leave values out.
- **IosevkaTerm is only used for the large temperature.** At 12 to 20 px its strokes render unevenly in the watch's 1-bit text (1 px in places, 2 px in others), so all other text uses Pebble's Gothic fonts.
- **Icons and the minus and degree signs are drawn in C**, so nothing depends on font glyphs. The temperature font holds digits only.

## How to make changes

### Move or resize something

1. Edit `src/c/layout.h`, in the set for the screen size you mean to change.
2. Set `SAMPLE_DATA` to 1 in `sample.h`, which shows fixed weather with every cloud level, a storm and missing values. Set it back to 0 afterwards.
3. Check screenshots of all 5 charts on every platform (`--emulator basalt`, and so on), in 24-hour mode (`pebble emu-time-format --format 24h`), and with long values (edit `sample.c` temporarily).

### Add or change a condition word

1. Edit the tables in `src/pkjs/lib/labels.js`.
2. Add a case to `test/labels.test.js`.
3. **Check it on screen.** A short form must be no wider than `CHC RAIN`. The character limit in `labels.js` doesn't guarantee that, and a wide word is cut off without any error. Put it in a label in `sample.c`, at a low value, set `SAMPLE_DATA` to 1 and take a screenshot.

### Add a setting

1. Add the field to `config.js`, and its `messageKey` to `package.json`.
2. Read it in `settings.js`. If it changes what is fetched, add it to `fingerprint()`.
3. Send it in `index.js` if the watch needs it.
4. Add a case to `test/index.test.js`, and a row to the [user guide](user-guide.md#settings).

### Change a value in a row

1. `encodeRow()` in `encode.js`, and `grid.js` if the value is new from the grid.
2. `HourRow`, `FORECAST_ROW_BYTES` and `forecast_decode_rows()` in `forecast.[ch]`.
3. `test/fixtures/hours-rows.js`, then regenerate `hours.bin`:

   ```sh
   node -e '
   var fs=require("fs"),e=require("./src/pkjs/lib/encode"),r=require("./test/fixtures/hours-rows"),b=[];
   r.forEach(function(k){b=b.concat(e.encodeRow(k[0],k[1],k[2]))});
   fs.writeFileSync("test/fixtures/hours.bin",Buffer.from(b));'
   ```

4. Update the checks in `test/test_forecast.c` and `test/encode.test.js`, and the table in [Watch message](#watch-message).

The row size is repeated in `test/encode.test.js` and `test/index.test.js`.

## Testing

Run everything with the commands in [Getting started](#getting-started), or one file with `node test/grid.test.js`.

| Test | Covers |
|---|---|
| `test_forecast.c` | Decoding, freshness, ranges and positions, including the phone's bytes in `hours.bin` |
| `grid.test.js`, `labels.test.js`, `encode.test.js` | One module each |
| `index.test.js` | `index.js` end to end: statuses, fallbacks, caching, settings |

- `test/fake-phone.js` stands in for PebbleKit JS: fake requests, location and storage.
- `test/fixtures/` holds trimmed NWS responses for downtown Denver.
- Drawing and buttons have no automated tests. Check them in the emulator, with `pebble emu-button click select --emulator emery --vnc`.

### Test with live data and states

```sh
pebble emu-set-location --emulator emery --vnc 39.7392 -104.9903   # downtown Denver; --clear to undo
pebble install --emulator emery --vnc
# 10001 is Status; the numbers are in build/js/message_keys.json
pebble send-app-message --emulator emery --vnc --int 10001=3       # NO NETWORK
```

- Without `emu-set-location`, the emulator finds your location from your IP address.
- **No forecast:** send a whole message with `StartTime` in the past, then a status.
- **Silent phone** (`Loading…`, `NO PHONE`): comment out the `ready` listener in `index.js`, and reinstall when the saved forecast is over 10 minutes old. `emu-bt-connection --connected no` doesn't stop the emulator's JavaScript.

### Test the settings

```sh
pebble emu-app-config --emulator emery --vnc   # opens the settings page in a browser
```

It needs a browser on this machine. Without one, set `BROWSER` to a script that requests the page's `return_to` address with the URL-encoded settings appended, such as `{"Units":{"value":"si"}}`.

### Update the screenshots

The images in `docs/screenshots/` are emulator captures in 12-hour mode, with live data for San Francisco (`emu-set-location ... 37.7749 -122.4194`). There are six per platform: the 5 charts and the temperature chart past midnight. Name each `<platform>_<chart>.png`. Check the time format before capturing: an emulator can come back in 24-hour mode after you switch platforms.

## Code conventions

C uses the Linux kernel style in `.clang-format`. JavaScript is ES5 with tabs; nothing enforces it.

## Build and release

The version is `version` in `package.json`. There is no CI: releases are published by hand.

## Publish to the app store

`pebble publish` builds the app and uploads it to the Pebble Appstore. The app is [listed there](https://apps.repebble.com/2133c47951fa4700a09a527e), and what goes in the listing is in [store/description.md](store/description.md). For a new version, follow [Later releases](#later-releases).

> [!IMPORTANT]
> Every `pebble publish` goes live at once. The tool marks uploads as published even without `--is-published`.

Before you publish:

- Build from a clean, pushed `main`, with the font in `resources/fonts/`.
- Install that build on your watch and check it.
- Sign in, unless `pebble login --status` already says you are: `pebble login`.

### First release

Run this from the project folder, in `zsh` or `bash`:

```sh
env -u CFLAGS pebble publish --non-interactive \
  --description "$(cat docs/store/description.txt)" \
  --category daily \
  --icon-small docs/store/icon-small-80.png \
  --icon-large docs/store/icon-large-144.png \
  --release-notes "First release." \
  --screenshots docs/screenshots/{emery,basalt,diorite,flint}_{temperature,dew-point,wind,precipitation,thunder,overnight}.png
```

- **Use the flags, not the prompts.** The description prompt takes one line, and the rest of a pasted description answers the prompts after it.
- **Check the output for `Screenshot validation failed`.** The tool then uploads without any screenshots, and the listing is live without them. Add them in the [dashboard](https://appstore-api.repebble.com/dashboard).

Then open the listing at the `App page` address that the command prints, check the text, icons and screenshots, and edit them in the dashboard if needed.

### Later releases

1. Raise `version` in `package.json` and merge it to `main`. The store needs a new version for each release.
2. Publish:

   ```sh
   env -u CFLAGS pebble publish --no-gif-all-platforms --release-notes "<what changed>"
   ```

   At the screenshot prompt, choose `3` (no new screenshots) unless the app looks different. To replace them all, run the command with `--replace-screenshots` and choose `2`.

Keep the `uuid` in `package.json`: the store uses it to match a release to its listing.

## Debugging

- `pebble install --emulator emery --vnc --logs` shows both sides' logs.
- The phone logs the status it sends, and the reason when a refresh fails.

## Gotchas

- **The tick handler also runs on subscribing**, so `hour_tick()` in `main.c` checks that the hour has changed. Without that, every launch fetches.
- **The emulator is shared.** Every project on the machine uses the same one per platform.
- **NWS grid values are intervals** such as `2026-12-23T13:00:00+00:00/PT3H`. A value holds for every hour of its interval, and durations can include days.
- **Thunder probability can be empty** for a whole grid. `grid.js` then estimates it from the forecast's thunderstorm wording, and the chart title says `EST`.
- **Observations are often partly empty**, sometimes with no condition text at all.
- **Hyphens break lines badly** on the watch, so `labels.js` removes them.
- **Stale rows are dropped in RAM, not in storage.** `forecast_drop_past()` moves the current hour to `rows[0]` and takes the condition from its label.

## LLM prompts

These are untested as written.

- "Read `docs/developer-guide.md` and `src/c/layout.h`. Move <element> as follows: <change>. Keep geometry in `layout.h`. Done when the build, `clang-format --dry-run --Werror` and `test/run-c-tests.sh` pass and emulator screenshots show nothing clipped."
- "The phone sends <symptom>. Read `src/pkjs/index.js` and the modules in `lib/`. Add a failing case to `test/`, fix it, and run every `test/*.test.js`."
