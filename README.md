# NO RUBBERBANDING

**Races in GTA VI are rigged. This mod makes them fair.**

When you lead, the game gives the cars behind you extra engine power and grip until they catch up. When you fall behind, the leaders slow down and wait. NO RUBBERBANDING turns that off, or down to the level you like, from its own page in the pause menu.

**[Download the latest release](https://github.com/H0TL1N3-hub/no-rubberbanding/releases)** · [Watch the video](https://www.youtube.com/watch?v=2G0L637q3Aw) · [Page on gta6-mods.fr](https://gta6-mods.fr/pt/no-rubberbanding/) · [Leia em português](README.pt-BR.md) · [Changelog](CHANGELOG.md)

By **Hotline**. A plugin for [VISE](https://github.com/letilav0/VISE). Open source, MIT licence.

## What it does

- **No extra power for rivals.** No more cars gaining speed from nowhere.
- **The leaders really race.** They barely slow down to wait for you.
- **A speed limit for each rival,** at the top speed of its own car.
- **No runaway rival.** One that gets more than 150 m ahead of the other rivals is held back, so you can catch it.

Your car is never changed, nothing happens outside races, and no game file is touched.

## Requirements

- GTA VI for PC, build **1.0.2.1**
- **VISE 0.9.8** (tested version)
- Offline single player only

## Install

1. Install [VISE](https://github.com/letilav0/VISE) and start the game once, to be sure it works.
2. Download `NoRubberbanding-1.0.3.zip` from [Releases](https://github.com/H0TL1N3-hub/no-rubberbanding/releases) and extract it.
3. Copy `NoRubberbanding.asi` and `NoRubberbanding.ini` to the `plugins` folder, next to the program you use to run the game.
4. Start the game and open **Start > MODS**.

## Settings

Everything you need is in **Start > MODS**. Changes are saved at once and count from the moment you leave the pause menu.

**Page Down** opens the same page at any time, in the pause menu or while you play, even when MODS is not in the Start menu. Press it again, or Esc, to close. While you play, the game keeps running behind the page, so stop the car first.

| Setting | Default | What it changes |
|---|---|---|
| **Speed limit for rivals** | On | Holds each rival at the estimated top speed of its own car, never under 144 km/h (89 mph) |
| **Rivals' extra power (%)** | 0 | Engine power and grip the game gives rivals on top of what their cars have. 0 = none, 100 = original game |
| **Wait for you (%)** | 10 | How much rivals far ahead slow down for you. 0 = nobody waits, 100 = original game |

| | Choose | Change | Restore default | Back |
|---|---|---|---|---|
| **Controller** | Up / Down | Left / Right | X | B |
| **Keyboard** | Up / Down | Left / Right | X | Esc or Page Down |

With more than one mod on the page, LB / RB or Q / E change the tab.

<details>
<summary><b>Advanced: the settings file</b></summary>

`NoRubberbanding.ini` holds the same settings and a few more. It is read when the game starts.

| Key | Default | Meaning |
|---|---|---|
| `[race] speed_cap` | `1` | Speed limit: 1 = on, 0 = off |
| `[race] extra_power` | `0` | Rivals' extra power, 0 to 100 |
| `[race] wait_for_you` | `10` | Wait for you, 0 to 100 |
| `[race] lone_leader` | `1` | If one rival runs far away from the other rivals, it is slowed down until the end of the race, so it can be caught: 1 = on, 0 = off |
| `[race] min_cap` | `40` | The speed limit is never below this, in metres per second (10 to 150) |
| `[race] cap_margin` | `100` | Speed limit in % of the car's own top speed (50 to 200) |
| `[page] start_row` | `1` | Shows the mod in the Start menu: 1 = on, 0 = off |
| `[page] open_key` | `PageDown` | Key that opens the page. 0 = none. Or PageUp, Home, End, Insert, Delete, Pause, ScrollLock, F1 to F12 |
| `[page] menu_label` | empty | Name in the Start menu. Empty = MODS |
| `[log] race_log` | `0` | 1 = write the position of every car once per second to `NoRubberbanding-races.csv` |

</details>

## Known limits

- **One rival can still pull ahead for a while.** In some races one rival is much faster through the corners, with no rubberbanding boost, and I don't know why yet. The [example video](https://www.youtube.com/watch?v=2G0L637q3Aw), recorded before version 1.0.3, shows one of these races. Now, when a rival gets more than 150 m ahead of the other rivals for 10 seconds, the mod slows it down until the end of the race, so you can catch it. Two rivals that run away together are not slowed down. For those, my official advice is still to shove them off the track early, hahaha.
- **Fast cars may show no difference in the speed limit.** They rarely reach their estimated top speed. The limit matters most in races with slower cars.
- **A leader you cannot catch will not wait for you.** If that is too hard, raise *Wait for you*.

## Compatibility

| | |
|---|---|
| **Game build** | Made for 1.0.2.1. On any other build the plugin leaves races alone |
| **Mod loader** | Tested with VISE 0.9.8. Other loaders are not supported |
| **Races** | Confirmed in circuit races with 16 cars. Street races have not been tested yet; reports are welcome |
| **Fair Races** | You do not need both. If both are installed, this mod leaves the speed limit to Fair Races |
| **Other race mods** | If another mod changes the same race function, the first one loaded keeps it, and the page tells you when a setting has no effect |

## Languages

The page always uses the language of the game. It speaks all 13 of them: English, Português (Brasil), Español (España), Español (Latinoamérica), Français, Italiano, Deutsch, Polski, Русский, 日本語, 한국어, 简体中文 and 繁體中文. Any other is shown in English. Corrections from native speakers are very welcome.

Russian, Japanese, Korean and Chinese use the fonts of Windows. They may look different, or be missing, if those fonts are not installed.

<details>
<summary><b>See the page in all 13 languages</b></summary>

![The settings page in the 13 languages of the game](docs/languages.png)

</details>

## Uninstall

Delete `NoRubberbanding.asi` and `NoRubberbanding.ini` from the `plugins` folder, along with `NoRubberbanding.log` and `NoRubberbanding-races.csv` if they are there. Nothing is left in the game or in your save.

## Help

If **MODS** does not show up in the Start menu, press **Page Down**. If that does not open the page either, open `plugins\NoRubberbanding.log`: it says what happened. Still stuck? [Open an issue](https://github.com/H0TL1N3-hub/no-rubberbanding/issues) and attach that file.

---

# For developers

## How it works

**Rubberbanding.** Every frame of a race the game compares each AI car with you, using a table with one row per car: extra engine power for the ones behind, less power and a lower speed limit for the ones ahead, and fixed bonuses for some drivers. The plugin scales those numbers just before the game's own function runs and puts them back right after, so nothing in the table stays changed.

**Speed limit.** The plugin notes which cars the race script sets up, asks the game for the estimated top speed of each one and sets it as the maximum. It also holds the power and top speed changes that race scripts make to those cars. When the race ends, the cars are released.

**Safety.** Before touching a function, the plugin checks the game build and the first 32 bytes of that function. If anything is different, it leaves that function alone.

## Build

You need Windows and Visual Studio 2022, or its free Build Tools, with the C++ tools.

```bat
build.bat
```

This makes `NoRubberbanding.asi` and runs the tests. `build.bat mod` makes only the plugin.

## Tests

The tests load the real plugin with a fake VISE and a fake game, so the game is not needed. They cover the race logic, the settings file, living with other mods, the languages and the settings page. They cannot replace a real race: please also try your change in the game.

## Structure

| Path | Content |
|---|---|
| `src/race.h` | The race: rubberbanding, speed limit and script boosts |
| `src/shared_menu.h` | The page in the pause menu, shared with other mods ([how to use it](docs/shared-menu.md)) |
| `src/shared_menu.rc`, `src/shared_menu_*.ttf` | The fonts of that page, made by `tools/make_fonts.py` |
| `src/page.h` | The settings this mod shows on that page |
| `src/languages.h` | The texts of this mod, one block per language |
| `src/game_addresses.h` | Everything that depends on the game build |
| `src/core.h` | Log, settings file and native calls |
| `src/plugin.cpp`, `src/plugin.rc` | Start-up and version information |
| `sdk/vise.h` | The plugin header of VISE 0.9.8, unchanged |
| `test/` | Tests |

To support another game build, start with `src/game_addresses.h`. See [CONTRIBUTING.md](CONTRIBUTING.md) before you send a change.

## Licence

[MIT](LICENSE). Edit it, translate it, port it or build your own mod on it, free or paid. The licence asks you to keep the copyright notice. Please also credit **Hotline** on your mod's page, and Glenn McClelland (Fair Races) if you use the speed limit part.

## Credits

- **Hotline**: author of NO RUBBERBANDING.
- **Glenn McClelland**: author of **Fair Races**. The idea and the behaviour of the speed limit, and of holding the script boosts, come from Fair Races. The code here was written from its public documentation.
- **letilav0** and contributors: [VISE](https://github.com/letilav0/VISE) and its SDK.

Third-party notices are in [THIRD_PARTY.md](THIRD_PARTY.md).

This is a fan-made mod, not affiliated with or endorsed by Rockstar Games or Take-Two Interactive. No game file is distributed here.
