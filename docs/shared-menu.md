# One MODS page for several mods

`src/shared_menu.h` puts a mod's settings on the **MODS** page of the Start menu. When several mods use this file, the player sees a single MODS entry with one tab per mod (LB / RB, or Q / E). A mod that is alone gets the whole page. Page Down also opens it, with or without the entry.

## Add it to a VISE plugin

1. Copy `src/shared_menu.h`, `src/shared_menu.rc`, `src/shared_menu_title.ttf` and `src/shared_menu_text.ttf`, unchanged, and `sdk/vise.h`. Include the `.h` in **one** `.cpp` and the `.rc` in the `.rc` of your plugin (`#include "shared_menu.rc"`). Link `user32.lib` and `gdi32.lib`. The player gets no extra file.
   - The fonts are under the SIL Open Font License: put `licenses/BarlowCondensed-OFL.txt` and `licenses/Figtree-OFL.txt` in your package, with the notice from `THIRD_PARTY.md`.
   - Without the `.rc` the page still works, with the fonts of Windows.
2. Describe your settings in an `hm_section_v1` that lives as long as the plugin. `test/menu_mod.cpp` is a complete example.
3. Call `start` from `vise_plugin_init`, `tick` from your script tick and `stop` from `vise_plugin_shutdown`.

```cpp
#include "shared_menu.h"

const hm_section_v1 kSection = {sizeof(hm_section_v1), 0, "my-mod", nullptr,
    [](void*, const char* lang) -> const wchar_t* { return L"MY MOD"; },            // the tab
    [](void*) -> int32_t { return 1; },                                             // how many settings
    [](void*, int32_t i, const char* lang, hm_item_v1* o) -> int32_t {              // describe one
        o->kind = HM_SLIDER; o->lo = 0; o->hi = 100; o->step = 5; o->def = 50;
        o->name = L"Speed (%)"; o->help = L"What it does."; o->group = L"RACE"; return 1; },
    [](void*, int32_t i) -> int32_t { return g_speed; },
    [](void*, int32_t i, int32_t v) { g_speed = v; save(v); },
    nullptr,                                                                        // state: HM_BUSY, HM_LOCKED, or null
    nullptr};                                                                       // value_text: needed by HM_LIST

shared_menu::Options o;          // in vise_plugin_init
o.host = host; o.section = &kSection; o.log = myLog;
shared_menu::start(o);
```

- `lang` is one of `en pt es es-419 fr it de pl ru ja ko zh zh-tw`. Return the text in that language.
- The language is always the one of the game, and English when the page does not have it. There is nothing to choose or save. `shared_menu::language()` gives it at any time, for texts you draw elsewhere; it follows the game while `tick` is called.
- `state` says when a setting has no effect. `HM_BUSY`: another mod controls it, and the page says so. `HM_LOCKED`: it cannot be changed for now; the page dims it, ignores the buttons on it, and your `help` should say why. Refuse the change in your `set` too: a page drawn by an older mod does not know `HM_LOCKED`.
- A mod with no settings to show at the moment has no tab.
- The functions of the section run while the page is drawn. Keep them quick, never call natives or `shared_menu` from them, and protect values shared with other threads (`std::atomic`).
- After an error that switches your mod off, call `stop()`: another mod takes the entry over.
- `Options::row = false` keeps your mod from having the entry, but the others still show its settings. The key works all the same.
- `Options::key` is the key that opens the page, by name: `PageDown` (the default), `PageUp`, `Home`, `End`, `Insert`, `Delete`, `Pause`, `ScrollLock`, `F1` to `F12`, or `0` for none. Read it from your settings file. A name it does not know goes to the log and becomes `PageDown`. There are no letters, because they would open the page while the player types.

## How it works

- The mods meet in a small register in the memory of the game's process. It belongs to no mod.
- One mod has the entry and draws the page: the one with the highest `SHARED_MENU_RENDERER`, then the first `id` in alphabetical order. It keeps the entry until it leaves, and then another one takes over.
- A mod is kept loaded while the page calls it, and `stop()` waits for a call in progress. An error in one mod's functions does not close the page.

## The key

- The key of any of the mods opens the page, and only one mod answers: the host. When the host is too old to know the key (renderer 2 or earlier), the best of the others answers, only outside the pause menu, so that there are never two pages.
- Over the running game, the controller, the keyboard and the mouse buttons are kept from the game until the page is closed and the buttons are up. This needs VISE's `xinput1_4.dll` and `ViceHook.dll`; without them the key only works in the pause menu, with the entry there.
- The game is not paused. `SET_GAME_PAUSED` also stops the script ticks that would have to undo it.
- It does not open on a loading screen, with the screen faded out, over the phone or over VISE's menu. It closes by itself when one of those (except the phone) comes up, when another window comes to the front, when the game stops for more than 1.5 s, or when the page cannot be drawn.
- In the pause menu it does not open over VISE Plugins or the page of another mod, as long as this mod has an entry.
- `hm_slot_v1::key` and `hm_registry_v1::open` use what was padding up to renderer 2. It was always 0, so old and new mods still understand each other.

## The look

- Everything is measured on a 3440 x 1440 screen and scaled by the height. The list stays on the left and the description on the right, so 16:9 and ultrawide show the same thing.
- Barlow Condensed for titles, tabs, headings and buttons, and Figtree for the rest. A text with a letter they do not have, such as Russian or Japanese, uses a font of Windows, at a size that looks the same.
- Titles, tabs and headings are shown in capitals. A slider called `Speed (%)` or `Height (cm)` shows its default with that unit.
- The sky and the palm trees are drawn by the code when the page opens. There is no picture from the game, and none may be added.
- The page uses 8 of the 16 images VISE has for all plugins, only while it is open.

## Rules for changing the file

- Never change or reorder the `hm_` structures. New fields go at the end, and readers check `size`.
- Raise `SHARED_MENU_RENDERER` when the page itself changes.
- Something that cannot be compatible needs a new name for the register (`HotlineMods.SharedMenu.2`). Old and new mods then have separate entries.

## Known limits

- NO RUBBERBANDING up to 1.0.2 does not know this file and keeps its own MODS entry. Next to it, the other mod's entry takes the name of that mod.
- Up to 16 mods, and 64 settings in each.
- Nothing tells when another mod is reading text from the keyboard.
- When a save is loaded from the pause menu, the first moment of the loading looks like the pause menu, and the key may still open the page.
