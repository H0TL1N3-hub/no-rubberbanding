# Changelog

## 1.0.3 (2026-12-31)

- If one rival runs far away from the other rivals (more than 150 m for 10 seconds), it is slowed down until the end of the race. The farther ahead it is, the more it slows, and gently, so it stays a leader you can catch. It is compared only with the other rivals: where you are makes no difference. At most one car per race, never yours. `[race] lone_leader=0` turns it off. The race log has four new columns.
- Settings file rewritten: one option per line, with its explanation next to it.
- One MODS entry for several mods: other mods that use the same page (`src/shared_menu.h`) share it with this one, with a tab for each. See [docs/shared-menu.md](docs/shared-menu.md).
- The page always uses the language of the game, and English for one it does not have. The Language setting is gone, and `[page] language` in an old settings file is ignored.
- New look for the page, close to the menus of the game: its own fonts (Barlow Condensed and Figtree), smaller tabs, headings, a counter and an original background with a dusk sky and palm trees, drawn by the mod.
- Page Down opens and closes the page, in the pause menu or while playing, even when VISE has no room for the entry. `[page] open_key` changes the key or turns it off.
- The page shows the keys of the keyboard (Esc, X, Q, E) when you use the keyboard.
- `[page] start_row=0` in the settings file: no entry of its own in the Start menu.
- Other plugins can read and change the settings: `NoRubberbanding_Get` and `NoRubberbanding_Set`.

## 1.0.2

First public release.

- The log and the race log are written in the background. With a busy disk, such as while recording a video on it, the game could freeze for a moment.

## 1.0.1 (not published)

- The page is now in the 13 languages of the game: English, Portuguese (Brazil), Spanish (Spain and Latin America), French, Italian, German, Polish, Russian, Japanese, Korean and Chinese (simplified and traditional).
- Hindi, Arabic, Bengali and Urdu were removed, because the game does not have them. A settings file with one of them goes back to automatic.
- Automatic tells the two kinds of Spanish and of Chinese apart, and uses the language of Windows when the one of the game is not recognised.

## 1.0.0 (not published)

First version.

- Rivals' extra power, from 0 to 100% of the original game (default 0).
- Waiting for the player, from 0 to 100% of the original game (default 10).
- Speed limit for rivals at the top speed of their own cars (default on).
- Settings page in the pause menu, in 10 languages.
- Optional race log.
