# Game Bridge: the menus, with the game in the background

No table of button places is kept: a screen is read from a screenshot and clicked where the button is, so a patch that
moves a button breaks nothing. Places are parts of the game's picture, 0 to 1 across and down, the same at any size.

1. `menu <n>` opens a ship screen (5 armory, 22 weapon customization without a weapon; see `Menu` in the source).
2. `shot <name> [width]` saves the game's own picture (shots\<n>-<name>.jpg), whatever window is in front.
3. `cursor <x> <y>` moves the menus' pointer (the button under it lights up); `click <x> <y>` presses the left button there.
4. `key <name> [ms]` for the keys a screen shows (Q/E tabs, Z/C groups, R, TAB, ESC back); `wheel <notches>` scrolls a list.

Checked 2026-12-26 with another program in front: armory > PRIMARY (click 0.32 0.46) > the weapon list > CUSTOMIZE
(click 0.705 0.873, with a weapon chosen) > the attachments screen; tabs with E and Q; ESC back. In a mission: move,
turn, aim (RMB), fire (LMB), and `aim <entity>` to point at an enemy.

`unfocus` gives the front back to the desktop; `focus` takes it (only to compare with a person's own input).

## A mission from the war table

`mission start` skips the ship's launch: the map is made in the main world. From the war table the ship stays loaded, as the main world, while the
map is made. A mod that adds to the map has to be tried this way too. Checked 2026-12-30, 1920 x 1080:

1. `mission planet <n>`, then on the ship `key w 2600`, `key e 150`: the war table, on the last difficulty used (Q and E change it).
2. The globe and the drop map turn under a fixed ring: `turn <x> <y>` moves them, `click` anywhere picks what the ring is on. First the operation,
   then the mission, whose name shows beside it; `mission list` tells the chosen place.
3. Walk to a hellpod (about 4.8, 19.6 on the ship), `key e 150`, wait 7 s. `turn` the drop point off "invalid", `click`.
4. The loadout: `click 0.05 0.81`, then a stratagem for each of the four slots (0.075, 0.12, 0.164 and 0.208 across, 0.5 down).
   With empty slots READY UP did nothing. `click 0.14 0.877` readies up; about 30 s to the ground.
