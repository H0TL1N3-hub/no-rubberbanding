# Contributing

Bug reports, translations and code are welcome, in English or Portuguese.

## Report a problem

[Open an issue](https://github.com/H0TL1N3-hub/no-rubberbanding/issues) with the bug form and attach `plugins\NoRubberbanding.log`.

If the problem is in a race, such as a rival that runs away, a race log helps a lot: set `race_log=1` in `NoRubberbanding.ini`, start the game, repeat the race and attach `NoRubberbanding-races.csv`.

## Fix a translation

The texts of the settings are in `src/languages.h` and the ones of the page (Yes, No, Back...) in `src/shared_menu.h`, one block per language. Keep the order of the texts, save the file as UTF-8 and keep them short: they have to fit on the page.

## Change the code

1. Run `build.bat`. Every test must pass.
2. Add a test in `test/test.cpp` when you change what the mod does.
3. Try it in a real race, and say in the pull request what you tested and on which game build.
4. Keep each pull request to one subject.

What depends on the game build belongs in `src/game_addresses.h`. Never remove the build check or the check of the first bytes of a function.

Do not send game files, or code whose licence does not allow it. What you contribute is released under the [MIT licence](LICENSE).
