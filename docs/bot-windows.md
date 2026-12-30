# The bot on a Windows PC

The story bot ([bot.md](bot.md), "New Game+") plays the whole game on Windows too, where a fault such as the freeze at
Rixis (issue 6 of the public repository, 2026-12-29) shows and on a Mac doesn't. Its scripts run there since that day: tested with
Windows' Python 3.12 under Wine and a stand-in for the game, **not yet on a Windows PC**.

## What the PC needs

- Windows 10 (1903) or 11, 64-bit, a processor with AVX2 (2013 or later) and a graphics driver from its maker.
- Python 3.10 or later, from python.org or the Microsoft Store; nothing to install with it.
- 30 GB free to begin with; look at a session's folder after the first and reckon from that. Captures take the most (`--captures 20000` makes them few).
- The game: a Windows build with the bot's current code, unpacked anywhere, `C:\skies\SkiesEternal` below. Its
  `skies-eternal.exe` holds the bot; an older one stops at a route line it doesn't know
  (`pack --without tell` leaves out the newest kind). Don't try `--help` on it: it has none, and starts the game.
- The player's own US disc image, copied there by its owner. It is only read, and never sent through a chat, a repository or a cloud folder.
- The pack: `tools/bot/story.py pack <out>.zip <sessions> --end <soltis.gci>`, made on the Mac. It holds the scripts, the routes,
  a start save for each session and what lost tries taught. The saves are Endymion's: not in git, nor in anything public.
- A signed-in desktop that stays unlocked, with sleep and hibernation off while plugged in, and Windows Update
  paused. A program started over SSH or by a service has no desktop and can't open the game's window. The screen may turn off.
- For a Claude thread to run it: the Claude desktop app, signed in and open, with Remote Control allowed for the folder.

Nothing is installed, the player's own `%APPDATA%\Skies Eternal` is used for settings only if `RECOMPLAUNCHER_DATA` isn't set
(set it, as below), and everything a run writes is under the pack's folder and `%TEMP%\skies-eternal-runs`.

## Running

In PowerShell, in the unpacked pack (`C:\skies\bot`):

```powershell
$env:SKIES_DISC = "C:\skies\disc.rvz"
$env:RECOMPLAUNCHER_DATA = "C:\skies\data"        # settings and shader caches of the bot's own
$game = "C:\skies\SkiesEternal\skies-eternal.exe"
py -3 tools\bot\story.py run 22 --build $game --label try --frames 6000        # a first look: a few minutes
py -3 tools\bot\story.py chain opening 2 3 4 --end build\bot\story\starts\end.gci --build $game --label win1 --encounters --go-on
py -3 tools\bot\story.py report win1
```

`--go-on` is for this use: a session that fails is noted, and the next one begins from its own start save, so one
fault doesn't hide what comes after it. The first run of a build is slow while the shaders are made. `tools\run\run.py --list`
shows what runs and `--stop NAME` ends a run; the game ends with the script that started it, also when that is killed.

Look first at `run.log` (`[FATAL: skies::crash]`, a stall's stack: [windows.md](windows.md), "When it crashes"), then at
`route-log.txt` for the goal it stopped at. A stop the Mac didn't have, at the same goal and from the same save, is what the run is for.

## Before a long run

1. `story.py run` of one short session to its end, and its time. The time for all of it follows from that; the Mac's says nothing about this PC.
2. A session past Rixis, from its own start save.
3. Then the whole story as a chain, one game at a time until the PC has shown that it holds two.
