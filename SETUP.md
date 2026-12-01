# Street Football (UE5.8) — Setup Guide

Everything in this file happens on **a Windows PC**. Nothing here can be
done from the machine that wrote this scaffold.

## 0. Sanity-check the scaffold (optional, no engine needed)

Before opening the project, you can run the two Python checks from any
machine with Python 3.10+ — no Unreal install required:

```bash
python3 tests/verify_logic.py    # game logic + CSVs vs TeamData.h
python3 tests/static_checks.py   # uproject, INI files, C++ structure, input bindings
```

Both must exit 0. They also run automatically on every push via
`.github/workflows/scaffold-check.yml`. They catch data, config and logic
mistakes — they do **not** prove the project compiles; only step 5 below
does that.

## 1. Check the PC meets the requirements

| | Minimum | Recommended |
|---|---|---|
| OS | Windows 10 64-bit (22H2) | Windows 11 64-bit |
| CPU | Quad-core 2.5 GHz+ | 8+ cores |
| RAM | 8 GB | 32 GB |
| GPU | DirectX 12 compatible | 8 GB+ VRAM, DirectX 12 |
| Disk | ~40 GB free for a minimal engine install | 100 GB+ with content and project |

Unreal Engine 5.8 is a large download (engine ~30–40 GB minimal, often
100 GB+ once content, templates and derived data accumulate). Use a fast
connection and an SSD if you have one.

## 2. Install the Epic Games Launcher and Unreal Engine 5.8

1. Download the Epic Games Launcher from
   https://www.unrealengine.com/en-US/download and install it. You need an
   Epic Games account (free).
2. In the Launcher, go to **Unreal Engine → Library → Engine Versions →
   Add** and install **Unreal Engine 5.8**. Do **not** install 5.9 (preview)
   for this project. Patches 5.8.1 / 5.8.2 are fine.
3. Wait for the install to finish completely before opening the project.

## 3. Install Visual Studio 2022 (for the C++ code)

1. Download Visual Studio 2022 Community (free) from Microsoft.
2. During install, select the **"Game development with C++"** workload.
   Make sure these components are included: MSVC v143 toolchain, Windows 10
   or 11 SDK, and **.NET Framework / .NET desktop development** (Unreal
   Build Tool needs .NET).
3. Restart the PC after installing.

## 4. Get this project onto the PC

Copy the whole `nepal-games-hub-unreal` folder to the PC (USB drive, Git
clone, or any transfer you like). Put it somewhere with a short path and no
spaces if possible, e.g. `C:\Projects\StreetFootball\`.

## 5. Generate project files and open it

1. Right-click `StreetFootball.uproject` → **Generate Visual Studio project
   files**. (If that menu item is missing, the Engine association is broken —
   open the Launcher, confirm 5.8 is installed, and try again.)
2. Double-click `StreetFootball.uproject`. The editor will ask to compile the
   `StreetFootball` module — say yes. The first compile takes several
   minutes.
3. If compilation fails, read the error in Visual Studio / the Output Log
   and fix the named file. Do not edit engine files.

## 6. Editor steps (only a human in the editor can do these)

Do them in this order. Each `Content/*/README.md` lists the exact assets
for its folder.

1. **Data first:** in the Content Browser, import `Content/Data/teams.csv`
   and `Content/Data/players.csv` as DataTables (row structs `FTeamInfoRow`
   and `FTeamPlayerRow`). They land at `/Game/Data/DT_Teams` and
   `/Game/Data/DT_Players`. See `Content/Data/README.md`. The players
   table has 18 rows per team (11 starters + 7 substitutes, `SquadRole`
   column last); the CSV header order must match `TeamData.h`
   field-for-field — `tests/verify_logic.py` checks this.
2. **Stadium map:** create the level `Maps/StadiumMain` — 105×68 m pitch
   with mow stripes and markings, goals with nets, four stands, floodlight
   pylons, pagoda roofs and a Himalaya backdrop (see `GAME_DESIGN.md` for
   the art direction). Set it as the Game Default Map (already configured
   in `DefaultEngine.ini`).
3. **Characters:** assign a skeletal mesh to `AFootballerCharacter`'s body
   mesh — start with the UE mannequin, then replace with a footballer
   model. Build kit materials per team (colours are in `teams.csv`) and
   wire the run/kick/slide/dive animations. This is the biggest art job.
4. **Camera:** place an `ABroadcastCameraActor` in the map and point the
   PlayerController at it (it already looks for one at BeginPlay). The
   camera has four states (Open Play, Set Piece, Goal Celebration, Wide)
   — set `SetPiece` state from the game mode when a restart begins, and
   the wide view is toggled with V / the gamepad View button.
5. **UI:** build the UMG widgets — main menu, squad screen, league table,
   pause menu, HUD (score bug, clock, stamina) — and wire them to the HUD
   class and GameMode. The C++ HUD already draws the score bug, clock,
   stamina bar, events feed, stats screen, subs readout, goal banner and
   shot-charge bar; the UMG layer is for menus, the squad screen (18
   players per team, subs selectable at stoppages) and the touch
   interface. The touch interface (virtual stick + Pass / Through /
   Shoot / Sprint / Switch buttons) is a UMG touch interface; see
   `GAME_DESIGN.md`. Wire the squad screen's substitution buttons to
   `AStreetFootballGameMode::MakeSubstitution` (allowed only at a
   stoppage or halftime — `CanSubstitute` tells the UI when) and the
   stats screen to `AFootballHUD::SetShowStats`.
6. **Audio:** add crowd ambience, whistle, kick and goal-cheer sounds
   (original or licensed only — never rip audio from another game).
7. **Play-test:** Play In Editor, then a full match start to finish.
   Expect to iterate on AI balance, camera framing and controls for a
   while — that tuning is normal.

## 7. Package for Windows

1. In the editor: **Platforms → Windows → Package Project → Windows
   (64-bit)**. First package takes a long time.
2. The output is a folder with `StreetFootball.exe` — share that folder to
   playtest on another Windows PC.
3. Android packaging is a **later step** (needs the Android SDK/NDK, a
   keystore, and mobile performance work). Do not attempt it until the
   Windows build plays well.

## Honest timeline

This scaffold is the first day of a months-long project. A realistic shape:

- Weeks 1–2: setup, data import, stadium map, mannequin running on the
  pitch.
- Weeks 3–6: characters, animations, passing/shooting, AI, camera, HUD.
- Weeks 7–10: menus, squad building, league, shootout, audio, balance.
- After that: playtesting, performance (target 60 FPS on a gaming PC,
  30 FPS on a decent laptop), then Android.

Do not promise a release date until the Windows build plays a full match
cleanly.
