# The trainer (single player)

Cheats for the single-player game, on their own page of the menu. Everything is off at every launch; nothing
is saved except your teleport spots.

**Tested on a Samsung Galaxy S25 Ultra: it works flawlessly**, with touch and with a controller.

## Opening it

| Platform | Open the trainer | Open the settings |
|---|---|---|
| Android, controller | **RB + R3** (press both; either order) | **LB + L3** |
| Android, touch | the menu button, then the **Trainer** tab | the menu button |
| Other platforms, controller | LB + Back | RB + Back |
| Keyboard | F1, then the **Trainer** tab | F1 |

D-pad (or the arrow keys) moves, **A** (or Enter) selects, **B** closes. Switches, buttons and the paint
swatches all take part in navigation. Doing the combo again, or **B**, closes the menu.

## What is in it

| Section | |
|---|---|
| **Player** | God mode · Infinite ammo · No ragdoll · Restore health · Restore armor · Give weapons and ammo · Max all skills |
| **Wanted level** | Never wanted · Clear, 1 to 5 |
| **Money** | + $10,000 / + $100,000 / + $1,000,000, added to the character being played |
| **Time and weather** | Freeze the clock · Dawn / Morning / Noon / Evening / Night / Midnight · Sunny, Clear, Clouds, Overcast, Rain, Thunder, Fog, Smog · Automatic weather |
| **Teleport** | To the map waypoint · five spots of your own ("Save spot N" stores where you stand, "Go" returns) · eleven places |
| **Vehicles** | Invincible vehicle · Bulletproof tires · Get into the nearest vehicle · Boost forward · Repair · Wash · Paint (ten colours) · Spawn (twelve models) |

Switches are re-applied twice a second while on (a respawn or a character switch gives the game a new ped) and
undone when switched off. Spots are stored in `trainer_spots.txt`, next to the logs.

## Notes on the commands

The commands run through the game's own script commands, called by name or by handler address. A name this
game does not have is harmless: the trainer logs `[trainer] this game has no script command '<name>'` once to
`gtav.log` and does nothing. Good to know:

- **Max all skills** sets eight skill stats (`SPn_STAMINA`, `STRENGTH`, `LUNG_CAPACITY`, `SHOOTING_ABILITY`,
  `WHEELIE_ABILITY`, `FLYING_ABILITY`, `STEALTH_ABILITY`, `DRIVING_ABILITY`) to 100. The message shows how many
  the game accepted ("Franklin: 7 of 8 skills at 100%").
- **Paint** uses the game's colour index numbers from memory: a wrong index paints a neighbouring shade.
- **Money** and **Max skills** edit the character's stats: back up your save first.
- **Boost** adds 12 m/s (about 43 km/h) to the current speed, to at most 80 m/s.

## How it works

Two sides that never touch each other's data:

- The **menu** (render thread, `gtav/src/native/trainer_menu.cpp`) flips toggles and posts one-shot requests
  with `trainer::Post(op, arg)`.
- The **script thread** runs `trainer::Tick` (`gtav/src/trainer_actions.cpp`) from the hook in
  `pc_controls.cpp`, about every 30 ms: it carries out the requests and re-applies the toggles, using
  `script_call.h` to call the game's script commands the way the game's own scripts do.

It adds **no** `REX_EXTERN` or `REX_HOOK` entries, so it does not change the interface to the game library: an
APK with a new trainer installs over the game without a rebuild (see `ANDROID_STATUS.md`, "When does the phone
build the game again?").

## Adding a cheat

1. A one-shot: add an `Op` in `trainer.h`, a function in `trainer_actions.cpp` and a `case` in `Run`. A switch:
   add a `Toggle` and its name in `trainer.cpp` (`kToggleNames`), and apply it in `ApplyToggles` (a per-vehicle
   one goes through `KeepOnVehicle`).
2. Lists (places, vehicles, colours, weather, times of day) are tables in `trainer.cpp`.
3. Put the control on the page in `trainer_menu.cpp` (`Toggle`, `Button`, `Grid`, `Pair`).
4. Look at it with `tools/menu_preview` before building the APK.
5. A command called by name needs only the name; one called by handler address needs the address of the
   handler (the debug code in `pc_controls.cpp` has examples). Never copy code from the game or from leaked
   source: see the upstream README's rules.
