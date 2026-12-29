# HellForge Game Bridge

A code mod for [HellForge](https://github.com/SkyeShade/HellForge) (the offline Helldivers 2 launcher) that lets a
script or an AI agent drive and test a game session: press keys, click menus, start a mission, read the Helldiver's
state, run Lua or a C snippet in the game, take screenshots, measure frame times, and say how a session ended. It is a
development tool for people who make HellForge mods. It is not a gameplay mod.

It works only inside a HellForge session, where HellForge's mod loader loads it. It does nothing in the game HellForge
did not start, and it is not for the live online game.

## What is here

| Path | What |
|---|---|
| `src/` | The mod (`game_bridge.c` and its headers). One DLL, C11. |
| `tools/bridgectl.py` | The shell side: start and stop sessions, send commands, wait, read logs, install a build, run checks and soak runs. Python standard library only. |
| `obs/`, `tools/shoot.py` | Filming: a watcher that starts and stops takes in OBS when asked through a file, and a script that plays a list of shots (`obs/shots/*.json`) while it records. It refuses while you stream or record yourself. |
| `watcher/` | A small PowerShell loop that runs HellForge's own command line (`play`, `stop`, `status`) when asked through a file, so a session can be started from a sandbox that cannot start programs. |
| `checks/` | Check files: steps and what is expected (`bridge-self.check` shows every step). |
| `run/` | C snippets for the `run` command (`hello.c` is the pattern). |
| `TOOLS.md`, `MENUS.md` | How the commands and the tool are used, and how menus are driven. |

## How it talks

Files in `HellForge\userdata\environment\Local\HellForgeMods\bridge\`:

- `cmd.txt`: commands, a line each, `<number> <command> ...`. A number is done once.
- `out.txt`: answers, `<number>` tab `ok|error` tab text.
- `alive.txt`: the bridge's version, a clock, the game's state, the last command done.
- `shots\`: screenshots. `run\`: snippets. `lua\`: Lua files.

`tools/bridgectl.py` does the numbering and the waiting. Set `HD2HF` to the folder that holds `HellForge` (default
`~/mnt/HD2HF`).

## Commands, briefly

- **Input, with the game's window in the background:** `key`, `turn`, `aim`, `cursor`, `click`, `wheel`.
- **Looking:** `shot`, `burst`, `where`, `me`, `hp`, `ping`.
- **Sessions:** `mission` (start one without the war table), `menu`, `safe on|off`, `frames`.
- **Code in the game:** `lua`, `luafile`, `run`.
- **Tests' helpers:** `foe` (spawn an enemy), `boom` (an explosion), `hits`, `note`.

`TOOLS.md` and `MENUS.md` have the details and what was checked.

## Building

Any C11 compiler that targets 64-bit Windows; this is the line it is built with (zig's clang, from any system):

```
python3 -m ziglang cc -target x86_64-windows-gnu -std=c11 -O2 -shared \
    -I<HellForge source>/native/mod-sdk -o game_bridge.dll src/game_bridge.c
```

Put `game_bridge.dll` and `hellforge-mod.json` in `HellForge\mods\game-bridge\` with the game closed.

## What to know before using it

- It is pinned to one game build (25480438, HellForge 0.5; it needs mod SDK 17 or newer). Some commands use places in the game's code
  found for that build; on another build they refuse or need those places found again.
- While the bridge sends input it tells the game its window is active, and the person's own mouse and keys are kept
  from the game for that time.
- `run` and `lua` execute code in the game. Only run what you wrote.
- `safe`, `foe`, `boom` and `mission` change the session. It is a test tool: do not leave it installed for normal play
  with other people.
- It holds none of the game's code or files.

## Licence and thanks

GNU General Public License, version 3 (see `LICENSE`).

The Lua command, soak runs and the restore-and-verify guard are ideas from CowboyBingus's Bingus Development Harness
(0BSD); the code here is our own. `src/kitbase/` holds two headers from
[hellforge-mods](https://github.com/YuiAstin/hellforge-mods). Built on HellForge's mod SDK.
