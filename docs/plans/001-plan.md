# Plan: pebble-dark-nws, a Dark Sky style NWS weather app

Request: [000-initial-request.md](000-initial-request.md).

| Phase | Result | Model |
|---|---|---|
| 1: Screen, charts and buttons on sample data | The whole UI on the watch, fake numbers | Opus 5.6 (`opus`) |
| 2: Phone-side NWS data | Tested JavaScript that produces the watch message | Sonnet 5.6 (`sonnet`) |
| 3: Live data on the watch | Real weather, saved between launches | Sonnet 5.6 (`sonnet`) |
| 4: Settings, polish, docs | Location and units settings, user and developer docs | Sonnet 5.6 (`sonnet`) |
| 5 (optional): 144x168 watches | basalt, diorite, flint | Sonnet 5.6 (`sonnet`) |

## Shared context (every phase reads this)

### Starting point

This folder holds the `pebble new-project` template (one `.c` file) and is not
yet a git repo. `~/dev/projects/pebble-chronoscape` is the reference. Treat it as
read-only. Its `src/pkjs/lib/{http,nws,geocode,fips}.js` and Clay config are
worth copying. Its wind arrows and precipitation display are **only planned**
(phase 2 of its `docs/plans/001-plan.md`), not built, so they are built here.
Check whether that has changed before writing new icon code.

### Decisions

Made while planning. The user can overrule any of them.

| Topic | Decision |
|---|---|
| App type | Watchapp (`watchface: false`). |
| Platforms | `emery` only (200x228) until phase 5. Round watches are out of scope. |
| Location | Phone location by default. A city and state in settings overrides it (phase 4), found the way chronoscape does it. Phase 2 falls back to the setting if location fails. |
| Rows | 49: the current hour ("Now") and the next 48. |
| Current values | Row 0 merges the latest station observation over the forecast, field by field. |
| Wind arrow | Points where the wind comes **from** (NW is ↖), as chronoscape specifies. Dark Sky pointed the other way. Keep the flip to one constant. Calm is a small circle. |
| Precipitation | Chance (%), not amount. |
| Gusts | In the conditions section only (`12g25`), not in the wind chart. |
| Cloud bar | Cloud cover only, no rain or snow colors. In color by default (user, 2026-12-23): sky blue when clear, then paler to white and gray. |
| Condition words | In the conditions section, and on a chart row when they differ from the hour before (user, 2026-12-23). All condition text is capitals. |
| Chart order | Temp, dew point, wind, precipitation, thunder, then around again. |
| Icons | Drawn in C (`GPath` and primitives), about 11 px. No reliance on font glyphs. |

### Screen layout (emery)

Starting values; the current ones, changed in the phase 1 review, are in its
Results. All of them live in `src/c/layout.h`.

```
+----------------------------------+  y=0
| 72°            Mostly Sunny      |  conditions, 65 px (29%)
| ◊48°   ↖12g25   ☂20%             |
+----------------------------------+  y=65
| TEMPERATURE °F         ● o o o o |  chart title, 16 px
+----------------------------------+  y=81
| █  Now ─────────────────── (75°) |  7 rows of 21 px
| █   3P ──────────────── (74°)    |
| █   4P ───────────── (72°)       |
| ▓   5P ───────── (69°)           |
| ▓   6P ────── (66°)              |
| ▒   7P ─── (63°)                 |
| ▒   8P ── (62°)                  |
+----------------------------------+  y=228
```

| Element | Position | Notes |
|---|---|---|
| Temperature | top left, `GOTHIC_28_BOLD` | |
| Condition text | top right, `GOTHIC_18_BOLD`, up to 2 lines | Trailing ellipsis |
| Dew point, wind, precipitation | y=38, `GOTHIC_24_BOLD` | Droplet, arrow, umbrella. If too wide, drop the gust, then tighten gaps. |
| Cloud bar | x=3, w=8 | Segments touch, so it reads as one bar |
| Time | x=15, w=30, right aligned, `GOTHIC_18_BOLD` | `Now`, then `3P`; `15` in 24-hour mode |
| Leader line | x=49 to 3 px short of the pill | 1 px, light gray |
| Pill | rounded rect, left edge from x=52 to 196 minus its width | Width fixed per chart, about 36-42 px |

- A thin dotted line separates 11P from 12A, so the two days can be told apart.
- Cloud bar by cover: to 12% sky blue, to 37% pale blue, to 62% white, to 87%
  light gray, above that dark gray.
- Conditions stay put while the chart scrolls.
- With data over 2 hours old, the temperature has a leading `~`.

### Where the pill goes

`x = x_min + (value - lo) * (x_max - x_min) / (hi - lo)`, in integers. `lo` and
`hi` come from **all** rows of the current chart, not only the visible ones, so
the curve doesn't shift while scrolling.

| Chart | lo, hi |
|---|---|
| Temperature, dew point | Data min and max. If the range is under 20 °F (11 °C), widen it evenly to that, so a 2 degree wobble doesn't look like a storm. |
| Wind | 0 to the data max, at least 20 mph (32 km/h) |
| Precipitation, thunder | 0 to 100 |

A missing value draws `--` at `x_min`, and doesn't count toward the range.

### Buttons

| Button | Action |
|---|---|
| Select | Next chart. The scroll position is kept, so the same hours can be compared. |
| Up, Down | Scroll 3 rows, repeating while held. Stops at the ends. |
| Back | Exit (system default) |

### NWS data (checked against the live API on 2026-12-23)

| Need | Source |
|---|---|
| Grid URL, station list, hourly URL | `/points/{lat},{lon}` |
| Temp, dew point, wind, gust, direction, sky cover, PoP, thunder | `forecastGridData` |
| Current values and condition text | `/stations/{id}/observations/latest` |
| Condition words for each hour, and the fallback for the current text | `forecastHourly` `shortForecast` |

- Grid values are metric (°C, km/h) and come as intervals such as
  `2026-12-23T13:00:00+00:00/PT3H`. A value holds for every hour of its interval.
  Durations can include days (`P7DT13H`).
- The grid response was about 240 KB, the hourly one 160 KB. Fetch both, and
  match hourly periods to rows by `startTime`. If only hourly fails, send no
  labels.
- `probabilityOfThunder` was **empty** for the Honolulu, Anchorage and San Juan
  grids, and San Juan's `weather` list still had thunderstorms. For hours it
  doesn't cover, estimate from `weather` entries whose `weather` is
  `thunderstorms`, by `coverage`: `slight_chance` and `isolated` 20, `chance`
  and `scattered` 40, `likely` and `numerous` 70, `definite` and `widespread` 90,
  anything else 20. No thunder entry means 0. Flag the message when any hour was
  estimated, and title the chart `THUNDER % (EST)`.
- Observations are often partly empty. Station KBKF returned no text, icon, wind
  speed or direction, but did report a gust. Fall back per field.
- Use an observation only if it is under 90 minutes old; try up to 3 stations.
- NWS covers the US and its territories only. `/points` returns 404 elsewhere.
- User-Agent: `(1npo/pebble-dark-nws)`. For requests from the shell, use a
  generic one with no personal details.

### Watch message

| Key | Content |
|---|---|
| `Request` | Watch to phone: refresh |
| `Status` | 0 OK, 1 no data, 3 network, 4 city not found, 5 no location, 6 outside NWS area |
| `StartTime` | Epoch seconds of row 0's hour |
| `ObsTime` | Epoch seconds of the observation, 0 if none |
| `Flags` | bit 0 metric, bit 1 thunder estimated |
| `Condition` | String in capitals, at most 39 characters. Over 28, abbreviate as in `SLT CHC RAIN AND SNOW SHWRS`, or it is cut off. No hyphens, which cause bad line breaks. |
| `Hours` | Byte array, 49 rows of 11 bytes (539) |
| `Labels` | String, up to 16 lines of `FULL\|BRIEF` in capitals, separated by newlines |

One row, little-endian: `int16` temp, `int16` dew point, `uint8` wind, `uint8`
gust, `uint8` direction (0-7 for N to NW, 8 calm), `uint8` PoP, `uint8` thunder,
`uint8` sky cover,
`uint8` index into `Labels`. Missing is `-32768` for `int16` and `255` for `uint8`. The
phone converts to the chosen units. The watch opens a 2048 byte inbox.

`FULL` is at most 27 characters. `BRIEF` is used when the pill leaves little
room. It must be no wider than `CHC RAIN` (49 px in `GOTHIC_14`), such as
`M CLDY`, `STORMS`, `SHWRS`. If there are more than 16 different labels, rows
past the 16th get no label (255).

The watch finds the current row from `time() - StartTime`, so old data shows the
right hours and simply ends sooner. The conditions section reads that row. Hour
labels use the watch's time zone, even for a city in another one.

### Code structure

| File | Holds |
|---|---|
| `src/c/main.c` | Init, window, buttons |
| `src/c/layout.h` | Geometry and colors |
| `src/c/forecast.c/.h` | Data model, row decoding. No Pebble calls. |
| `src/c/scale.c/.h` | Value ranges and pill positions. No Pebble calls. |
| `src/c/conditions.c/.h` | Top section |
| `src/c/chart.c/.h` | Title, rows, scroll state |
| `src/c/icons.c/.h` | Arrows, droplet, umbrella |
| `src/c/comm.c/.h` | AppMessage and persistence (phase 3) |
| `src/pkjs/index.js`, `lib/` | Events; `http`, `location`, `geocode`, `nws`, `grid`, `labels`, `encode`, `settings`, `config` |

The chart is one custom `Layer` that draws only the visible rows, not a
`ScrollLayer`, which would claim Up and Down.

### Conventions

- Load skills `c-projects`, `git-workflow`, `claude-planning-docs` and
  `docs-project`.
- JavaScript is ES5 with tabs, as in chronoscape.
- Build with `env -u CFLAGS`. The user's shell exports flags that break the ARM
  compiler.
- This machine has no display, so the emulator needs `--vnc`.

### Checks

```sh
env -u CFLAGS pebble build
clang-format --dry-run --Werror src/c/*.c src/c/*.h
for t in test/*.test.js; do node "$t" || break; done
test/run-c-tests.sh        # host gcc, for forecast.c and scale.c
pebble install --emulator emery --vnc
pebble screenshot --emulator emery --vnc --no-open <scratch dir>/shot.png
pebble emu-button click select --emulator emery --vnc
```

Look at every screenshot. If the emulator won't run, say so, and don't report
visuals as verified.

### Starting and finishing a phase

**Start:** read this section, `git log`, and the earlier phases' Results. If the
previous phase's branch is unmerged, the user starting this phase means they
approved it: merge it as `git-workflow` describes, then branch from `main`.

**Finish:**

1. Run the checks, then fill in the phase's Results here: changes from the plan,
   final layout numbers, anything cut and which phase picks it up.
2. Commit on the phase branch. For a phase with a watch review, don't merge yet.
3. End the reply with what to look at on the watch, the reload command below, the
   next phase's start line in a code block with its model (`/model <name>`), and
   a note that fixes should be requested before starting the next phase.

```sh
cd ~/dev/projects/pebble-dark-nws && env -u CFLAGS pebble build && pebble install --cloudpebble
```

On an authentication error: `pebble login --cloudpebble`.

## Phase 1: Screen, charts and buttons on sample data

- Start line: `Start phase 1 as outlined in docs/plans/001-plan.md`
- Model: `/model opus`
- Branch: `feat/ui`

Read first: Shared context, this folder's template files, chronoscape's
`.gitignore` and `LICENSE`.

1. `git init` with `main`, copy `.clang-format` (skill `c-projects`), add
   `.gitignore` (`build/`, `node_modules/`, `.lock-waf*`), commit the template
   and `docs/plans/`. Don't create a GitHub remote unless the user asks. Then
   branch.
2. Set `targetPlatforms` to `["emery"]`. Rename `src/c/pebble-dark-nws.c` to
   `main.c`.
3. Write `forecast.c/.h` with the row format above, and `scale.c/.h`. Add host
   tests: decoding, missing values, each range rule, a flat series.
4. Add `sample.c`: 49 rows with a midday temperature drop, a passing storm (PoP
   and thunder from 0 up to 90), wind swinging through all 8 directions, a calm
   hour, a missing value, and every cloud level.
5. Draw the conditions section and the icons.
6. Draw the chart title and rows: cloud bar, time, line, pill. The wind pill
   holds the speed and arrow.
7. Wire the buttons.
8. Tune `layout.h` from screenshots of all 5 charts, scrolled to the top, middle
   and bottom.

**Deliverables and checks:** a `.pbw` that builds, C tests that pass, and
screenshots of each chart.

**Accept when**

- Build, format and C tests pass.
- Screenshots show nothing clipped or overlapping, including `-12°`, `100%`,
  24-hour mode, a two-line condition string and gusts of 40.
- The temperature drop is visible as a leftward curve.
- Select cycles all 5 charts and keeps the scroll position; Up and Down stop at
  the ends.

**Cut line:** the day separator line moves to phase 4.

**Watch review:** yes. Check text size, row density (7 rows), whether the grays
and leader lines are visible outdoors, and the scroll step.

### Results

Built 2026-12-23 on `feat/ui`, and changed after the first watch review.

- Watch review: the buttons were approved. The user asked for a much larger
  temperature, capitals in the wind and condition text, a thicker cloud bar in
  color, and condition words on a row when they change.
- Final layout: title 16 px, 7 rows of 19. The cloud bar is x=0, w=12. Leader lines run from
  x=51, and pills span x=103 to 198, with widths 38 (temperatures), 44 (wind) and
  45 (percent). `layout.h` has the rest.
- Second review: row labels always sit left of the pill, left justified in a column
  at x=51 beside the hour. To leave room for them, pills start at x=103, so they
  travel about 50-57 px instead of 98-105. "Now" became `NOW` to match the other text.
- Third and fourth reviews settled the top section, which replaces the one
  described above: 79 px (35%), everything centered and stacked. First the
  temperature with °F or °C, then the condition on one line, then dew point, wind
  and precipitation in a row (`GOTHIC_24_BOLD`). Chart rows shrank to 19 px so that
  7 still fit.
- The temperature is Roboto Bold at 52 px (digits 37 px tall), bundled in
  `resources/fonts/` under the Apache License 2.0 as `FONT_TEMP_52`, digits
  only. `conditions.c` draws the minus and degree signs, and a small raised F or C
  in `GOTHIC_24_BOLD`. The condition is
  `GOTHIC_18`, or `GOTHIC_14` when it is too wide.
- The title strip is white on black, with one dot per chart.
- 24-hour labels are two digits (`09`, `15`).
- The leading `~` for old data is already done, in `conditions.c`. It uses
  `Forecast.observed`, or `start` when that is 0.
- The wind arrow flips with `WIND_TURN` in `icons.c` (0 is from, 4 is toward).
- `chart.c` and `conditions.c` always treat row 0 as now. Phase 3 must drop past
  rows from the `Forecast` (or add an offset) and call `layer_mark_dirty`.
- `sample.c` is what `main.c` shows. Phase 3 removes it.
- Checked in the emulator: all 5 charts at the top, the temp chart after midnight
  and at the end, wind and precipitation partly scrolled, Up and Down stopping at
  the ends, 24-hour mode, `-12°`, `100%`, `25g40`, a two-line condition, stale
  data, and all 8 arrows plus calm.
- Not checked: the thunder and dew point charts at other scroll positions, which
  share the same drawing code.
- Nothing was cut; the day separator is in.
- After phase 2 the user asked for IosevkaTerm Nerd Font instead of Roboto. The
  temperature is now `FONT_TEMP_50`, from
  `resources/fonts/IosevkaTermNerdFont-Bold.ttf` (digits 38 px tall). The file is
  gitignored, so whoever builds the project supplies it. This replaces the Roboto
  note above.

- The user then asked for IosevkaTerm everywhere, and reverted that the same day:
  its strokes render unevenly below clock-digit sizes. Small text stays in the
  system Gothic fonts. Don't retry without hand-made bitmap fonts.

- Also asked for after phase 2: a 3 px scrollbar right of the rows, so the
  position relative to now is visible. Pills end at x=195. It follows
  `Forecast.count`, so dropping past rows in phase 3 needs no change to it.

## Phase 2: Phone-side NWS data

- Start line: `Start phase 2 as outlined in docs/plans/001-plan.md`
- Model: `/model sonnet`
- Branch: `feat/nws-data`

Read first: Shared context (NWS data and Watch message), chronoscape's
`src/pkjs/` and `test/`, `src/c/forecast.h`, and phase 1's Results.

1. Save small fixtures from real responses under `test/fixtures/`, trimmed to
   what the tests need, from a public location such as downtown Denver.
2. Port `http.js`, `nws.js`, `geocode.js` and `fips.js`. Change the User-Agent.
3. Write `grid.js`: parse ISO intervals, expand to 49 hours from the current
   hour, derive thunder, convert units, map degrees to 8 directions.
4. Write `location.js`: `navigator.geolocation` with a timeout, rounded to 4
   decimals, falling back to the city setting. Add the `location` capability.
5. Write `encode.js`: the message above, including the observation merge. Write
   `labels.js`: `shortForecast` to capitals, a full form of at most 27 characters
   and a brief one, keeping "chance" (`CHC`) in both. Also shorten the current
   `Condition`.
6. Write `index.js`: refresh on `ready` and on `Request`, one in flight at a
   time, one retry on send. Add the message keys to `package.json`.
7. Tests in Node: intervals spanning the start hour, `P1DT6H`, gaps, thunder
   present, absent and estimated, partial and stale observations, both unit
   systems, and that `Hours` decodes to the same values in C as in JavaScript
   (one shared fixture of bytes).

**Deliverables and checks:** the modules and their tests. A throwaway script runs
the pipeline against the live API for one location, and its first 6 rows match
the raw responses.

**Accept when**

- Node and C tests and the build pass.
- A location outside the US gives status 6, and no network gives status 3.

**Cut line:** the thunder estimate moves to phase 4 (send missing instead).

**Watch review:** none; nothing visible changes. Merge when done.

### Results

Built 2026-12-23 on `feat/nws-data`. Nothing was cut.

- Modules as planned. `grid.build()` returns metric rows; the unit and direction
  conversions live in `grid.js` but `encode.js` applies them, after merging the
  observation.
- The point cache holds URLs only (`pts:` keys). The station list is fetched on
  each refresh. The grid is required; a failed observation or hourly forecast is
  not an error.
- Row 0's label uses the observation's text when it has any, so `NOW` agrees with
  the top section.
- Brief words were checked in the emulator, since a character limit was not
  enough: `CHC SNW`, `CHC STM`, `CHC SMK`, `CHC HAZ`, `CHC DST`, `CHC TRP`,
  `CHC HUR`, `CHC TOR` and `OVRCST` replaced forms that were cut off. 49 px is all
  the room there is, so check any new word on screen.
- `settings.js` reads Clay's `UsePhone`, `City`, `State` and `Units` (`si` is
  metric). Phase 4's settings page must use those keys. Until then the app always
  uses the phone's location, in °F.
- Message keys are in `package.json`, and the `location` capability is added.
  `index.js` already sends; the watch ignores it until phase 3 opens the inbox.
- `test/fixtures/hours.bin` is the byte fixture shared by the Node and C tests.
  `test/fake-phone.js` runs `index.js` against canned responses.
- A live run for downtown Denver matched the raw NWS responses for the first 6
  rows. Not run on a phone or in the emulator's JavaScript with real data.

## Phase 3: Live data on the watch

- Start line: `Start phase 3 as outlined in docs/plans/001-plan.md`
- Model: `/model sonnet`
- Branch: `feat/live-data`

Read first: Shared context, `src/c/`, `src/pkjs/index.js`, and the Results of
phases 1 and 2.

1. Write `comm.c`: register callbacks before opening the inbox, and check every
   tuple's length before decoding.
2. Decode `Labels` with `forecast_decode_labels()`. Persist the last message under
   versioned keys. `Hours` and `Labels` can be over the 256 byte limit per key, so
   split them. Restore at launch, before the phone answers.
3. Pick the current row from `StartTime`, and drop past rows. Update on the hour
   while the app is open.
4. States: `Loading…` with no saved data; each status message when there is no
   data; with data, keep showing it and put a short note in the title strip
   (`UPDATING`, `NO NETWORK`). Data entirely in the past counts as no data.
5. Delete `sample.c`, or keep it behind a build flag that is off.
6. Update `README.md` and both guides (skill `docs-project`): remove the sample
   data notes, document the states, and retake `docs/screenshots/`.

**Deliverables and checks:** the app shows real weather. Compare the emulator's
first rows with the NWS responses for the same moment.

**Accept when**

- All checks pass.
- Relaunching shows saved data at once.
- Each state has been seen in a screenshot, using `pebble send-app-message`
  with the numbers in `build/js/message_keys.json` where needed.

**Cut line:** the hourly rollover moves to phase 4.

**Watch review:** yes. Check the values against another NWS source, that the
phone asks for location permission and it works, and the time from launch to
fresh data.

### Results

Built 2026-12-24 on `feat/live-data`, and approved when phase 4 started. These
notes were written then, from the code and the commits.

- `comm.c` receives, saves and restores the forecast. A change to the saved
  layout means raising `SAVE_VERSION`.
- The watch gives the phone a minute to answer, then shows `NO PHONE`.
- The hourly rollover is in; nothing was cut.
- `sample.c` is kept behind `SAMPLE_DATA` in `sample.h`, which is 0.
- `usesPermissions` was added to `package.json`. A new host the phone calls
  must be listed there.
- The screenshots are of San Francisco on 2026-12-24.
- Which states were checked in screenshots, and what the watch review covered,
  were not recorded.

## Phase 4: Settings, polish, docs

- Start line: `Start phase 4 as outlined in docs/plans/001-plan.md`
- Model: `/model sonnet`
- Branch: `feat/settings-docs`

Read first: Shared context, chronoscape's `lib/{config,settings}.js`, the Results
of phases 1-3. Load `docs-project`.

1. Add Clay (`configurable` capability): "Use phone location" (default on), city,
   state, units (°F and mph, or °C and km/h). A change clears caches and
   refreshes.
   Also add "Cloud bar colors": color (default) or gray. The gray version was
   white under 25% cover, light gray to 69%, dark gray above.
2. Skip the refresh on launch if the saved data is under 10 minutes old. Holding
   Select forces one.
3. Animate scrolling if it stays smooth on the watch.
4. Docs: update `README.md` and both guides for the settings.
5. Last, retake every image in `docs/screenshots/` so that they show the app as
   it ends this plan (user, 2026-12-23). Remove the sample data wording.

**Accept when**

- All checks pass.
- Both unit systems and both location modes work, and survive a restart.
- The docs match the app.

**Cut line:** animation is dropped first.

**Watch review:** yes. Merge once approved.

### Results

Built 2026-12-24 on `feat/settings-docs`. Nothing was cut.

- The watch, not the phone, decides whether to fetch at launch, because only it
  knows what it has saved. The phone sends `Ready` with a fingerprint of the
  location and units settings; the watch sends `Request` if its forecast is 10
  minutes old or has another fingerprint. New keys: `Ready`, `Config`,
  `CloudGray`.
- `SAVE_VERSION` is 2.
- The hour tick also ran on subscribing, so every launch fetched. `hour_tick()`
  now checks that the hour changed.
- Holding Select for 700 ms forces a fetch.
- Scrolling slides over 120 ms (`SCROLL_MS`).
- Clay (`@rebble/clay`) is the one dependency; `pebble build` installs it.
- Checked in the emulator: saving settings through `pebble emu-app-config`, both
  unit systems, both color settings, city mode, an unknown city, settings kept
  over a relaunch, the skipped fetch, holding Select, and scrolling to the end.
- Not checked: the look of the settings page (no browser on this machine),
  phone location on a real phone, and whether the animation is smooth.

## Phase 5 (optional): 144x168 watches

- Start line: `Start phase 5 as outlined in docs/plans/001-plan.md`
- Model: `/model sonnet`
- Branch: `feat/small-screens`

Read first: Shared context, `src/c/layout.h`, the Results of phases 1-4.

1. Add `basalt`, `diorite` and `flint` to `targetPlatforms`. `aplite` stays out
   unless the user asks; its memory is very tight.
2. Give `layout.h` a 144x168 set: conditions about 52 px, title 14, rows of
   about 17, smaller fonts.
3. On black and white screens, draw cloud cover with dither patterns.
4. Check memory use on each platform.
5. Last, retake every image in `docs/screenshots/` so that they show the final
   app, and add the new platforms (user, 2026-12-23).

**Accept when** all checks pass, each platform has screenshots of all 5 charts
with nothing clipped, and emery looks unchanged.

**Cut line:** drop any platform that doesn't fit, and record why.

**Watch review:** only on hardware the user owns. Merge once approved.

### Results

Built 2026-12-24 on `feat/small-screens`. No platform was dropped.

- `layout.h` has two sets. 144x168: conditions 52 px (temperature
  `FONT_TEMP_26`, condition `GOTHIC_14`, the rest `GOTHIC_18_BOLD`), title 14,
  6 rows of 17 px in `GOTHIC_14_BOLD`, cloud bar 6 px wide.
- Condition words are kept, which leaves the pills only x=89 to 140. They travel
  about 20 px, against about 55 on emery. Dropping the words on small screens
  would roughly triple that, and is the user's call.
- A value of 3 characters (`100%`, `-12°`) widens its pill by 4 px.
- When a status note leaves no room, the title drops its unit. `DEW PT` and
  `THUNDER % EST` are the short titles.
- A long condition ends in `…` (seen with `SLT CHC RAIN AND SNOW SHWRS`).
- Black and white: 5 cloud levels in quarter dithers, dotted leader lines, black
  pill borders. The "Cloud bar colors" setting is hidden with Clay's
  `capabilities`.
- Free heap: basalt 53446, diorite 53426, flint 53318 of 64 KB; emery 118853 of
  128 KB.
- Emery: all 5 charts matched a build from before this phase pixel for pixel,
  both showing sample data.
- Checked in the emulator on the new platforms: all 5 charts with live data, and
  past midnight. With sample data: worst-case values on basalt and diorite
  (also scrolled to the end), and metric titles on flint.
- Not checked: any of the three on a real watch, the full-screen status messages
  at 144x168, and the settings page.
