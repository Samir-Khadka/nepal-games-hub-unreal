# Nepal Games Hub — Street Football (Unreal Engine 5.8)

A native Unreal Engine 5.8 football game: an 11v11 simulation in the shape of
eFootball, built from scratch with original code, fictional Nepali teams and
original art direction. This is the **scaffold** of that game — the complete
C++ project structure, configuration, team/squad data and design — ready to
open in the Unreal Editor on a Windows PC.

> **Honest status: this is a scaffold, not a finished game.** Nothing here has
> been compiled, opened in the editor, or played. There is no Unreal Editor,
> no compiler toolchain and no GPU in the environment where this was written,
> so compilation, editor work and packaging can only happen on a PC with
> Unreal Engine 5.8 installed. See `SETUP.md` for the exact steps, and
> `GAME_DESIGN.md` for the full design. The remaining work is measured in
> months, not days — see "What is still missing" below.

## What this is

- **Engine:** Unreal Engine 5.8 (stable, released 17 June 2026). Do not open
  it in 5.9 (preview) or any other version without migrating.
- **Platform:** Windows first. Android packaging is a later step, not part of
  this scaffold.
- **Game:** 11v11 football simulation — full matches, formations, rated
  squads, shootouts, a league table, and Dream-Team-style squad building.
  Touch controls in the eFootball Mobile shape (virtual stick + Pass /
  Through / Shoot / Sprint / Switch buttons), plus keyboard and gamepad.
- **Teams:** four fictional Nepali street sides — Thamel Strikers, Patan
  Kings, Boudha Boys, Lakeside Rovers. No real clubs, players or brands
  anywhere, and no Konami/eFootball code, art or logos. Everything here is
  original.

## Project layout

```
StreetFootball.uproject      Engine association 5.8, one game module
Config/
  DefaultEngine.ini          Maps, game instance, Lumen + Nanite rendering
  DefaultGame.ini            Project identity, Windows packaging settings
  DefaultInput.ini           Keyboard + gamepad mappings
Source/StreetFootball/
  *.Target.cs / *.Build.cs    Game + editor targets, module dependencies
  StreetFootball.h/.cpp      Module entry point
  StreetFootballGameInstance.h/.cpp
  TeamData.h                 DataTable row structs (teams + players)
  StreetFootballGameMode.h/.cpp    Match flow: kickoff, halves, goals, shootout
  StreetFootballPlayerController.h/.cpp  Input, possession, switching
  FootballerCharacter.h/.cpp  Movement, stamina, pass/shoot/tackle
  BallActor.h/.cpp           Ball physics (UE physics, not hand-rolled)
  FootballAIController.h/.cpp     Teammates, opponents, goalkeeper
  BroadcastCameraActor.h/.cpp     Elevated broadcast camera
  FootballHUD.h/.cpp         Score bug, clock, stamina
Content/
  Maps/        StadiumMain level (created in the editor — see README inside)
  Characters/  Footballer meshes + animation (editor)
  Stadium/     Pitch, goals, stands, floodlights, Kathmandu backdrop (editor)
  UI/          Menus, squad screen, league table, HUD widgets (editor)
  Audio/       Crowd, whistle, kicks, goal cheer (editor)
  Data/        teams.csv + players.csv — importable DataTables
GAME_DESIGN.md   Full game design
SETUP.md         Exact setup steps for a Windows PC
```

## What is still missing (editor work on a PC)

This scaffold deliberately contains **no `.uasset` files**. Blueprints, maps,
materials, UMG widgets and imported meshes are binary editor assets and
cannot be authored outside the Unreal Editor. Nobody has fabricated them
here. The editor steps are listed per folder in the `Content/*/README.md`
files and in `SETUP.md`. In short: create the StadiumMain map, import or
assign a character mesh (the UE mannequin is the starting point), build the
pitch/stadium/materials, lay out the UMG menus and HUD, import the two CSVs
as DataTables, then compile and package for Windows.

## Licence

Unreal Engine is free to use until your product earns $1,000,000 in gross
revenue (Epic's standard terms — check the current EULA at
unrealengine.com/eula when you ship). All code, data and design in this
repository are original works for the Nepal Games Hub project.
