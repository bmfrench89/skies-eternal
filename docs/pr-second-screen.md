## What does this change?

An option, **Second screen**, for handhelds with two displays such as the AYN Thor: the bottom screen becomes the captain's logbook while the game plays on top. It's off by default, in the Android launcher and as `--companion`.

- **In the skies:** a chart with your ship, its heading and wake, the regions, and the places the game's own map would mark. What the game's map hasn't uncovered stays under cloud. Tap a place to get a course to it.
- **On foot:** the game's own map of the town or dungeon, large, beside the party.
- **In a battle:** each foe's name, face, HP, ailments and how it takes each Moon Stone, with the party below. Ship battles show both ships' HP.
- **Tabs** for the party, the items with their descriptions, and a journal.
- **Three buttons:** fast-forward, save (where save anywhere allows it), and random battles on or off.

| In the skies | On foot | In a battle |
| --- | --- | --- |
| ![The world chart with a course set](https://raw.githubusercontent.com/bmfrench89/skies-eternal/pr/second-screen/docs/images/companion-sky.jpg) | ![The town's map beside the party](https://raw.githubusercontent.com/bmfrench89/skies-eternal/pr/second-screen/docs/images/companion-map.jpg) | ![Each foe's HP and weaknesses](https://raw.githubusercontent.com/bmfrench89/skies-eternal/pr/second-screen/docs/images/companion-battle.jpg) |

It only reads the game until one of those buttons is pressed. Everything it shows of the game comes from the player's own disc at run time; the frames and icons are drawn in code. `docs/companion.md` has more screenshots, how to turn it on, and how it works.

Changes outside its own files:

- `vi.c` calls it once a frame.
- `save_anywhere.c`, `player_ship.c` and `fast_forward.cpp` let the buttons use the existing features.
- `world_map_screen.c` and `route_markers.c` let it read the place names and the map being drawn.
- `language.h` and `word_pictures.c` let it read the name tags, for the faces.
- `party_members.c` counts the ship battles set up, so it never reads the last one's leftovers.

## How did you test it?

On an AYN Thor with the US disc, built on v2.3.0, with the option on:

- **Every page**, on light and dark paper: flying, landing, the Temple of Pyrynn, three story battles, ship battles one after another, the results screens, the save menu. I compared the numbers, names and faces with the top screen.
- **The chart against the game's own map screen:** the ship, its heading and the places match. I also set two opposite patterns of explored squares, and the clouds follow the same squares.
- **The launcher's switch:** it's off to begin with. Turned on, the bottom screen shows the logbook's cover through the title and its intro, then the pages once a game is loaded.
- **The three buttons**, leaving the app and coming back, and sleep and wake.
- **Frame rate**, flying over the world map at `--fps 60`: 59.6 and 59.7 pictures a second with it on, 59.8 with it off.

The screenshots are from the same Thor. For them I filled in some of the chart, the crew and the discoveries on a copied save.

With the option off, I flew the same route and nothing shows on the bottom screen.

Not tested: other discs and languages, and other handhelds with two screens. With the new Chinese translation, names written in its own characters are left blank, because nothing tells which character each code is.

## Checklist

- [x] It does one thing (separate features and fixes are separate PRs)
- [x] Anything new is an option that's off by default (skip this for bug fixes)
- [x] There's nothing from the game disc in it, apart from what the screenshots in the docs show
- [x] I ran `tools/checks.sh` (if you couldn't, just say so)

## Credit

bmfrench89

🤖 Generated with [Claude Code](https://claude.com/claude-code)
