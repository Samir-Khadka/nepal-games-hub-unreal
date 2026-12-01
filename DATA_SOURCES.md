# Street Football (UE5.8) — Data Sources

Where the world-database data in `Content/Data/` came from, how
reliable it is, and what must be checked before any public release.
Read this before trusting a squad list, a rating, or a club name in
the game.

## What the data is

A 2025–26 best-effort seed, assembled from general knowledge — not
from an official feed, not from a licensed database, and not scraped
from any one source:

- **2,329 players** (`players.csv`): 72 fictional Nepali players, 1,728
  top-5-league squad players (96 clubs × 18), 529 extra internationals.
- **366 clubs** (`clubs.csv`), **20 leagues** (`leagues.csv`),
  **211 national teams** (`national_teams.csv`), **50 national squads**
  (`national_squads.csv`, 900 rows), **52 competitions**
  (`competitions.csv`), **62 legends** (`legends.csv`).
- **4 fictional Nepali teams** (`teams.csv`): original, invented sides.

## What is NOT official

- **Squads are a 2025–26 best-effort seed.** Transfers happen every
  window, loans end, players change clubs. The data must be checked
  against the current season before any public release — it will be
  wrong in places the moment a transfer window closes.
- **Ratings are estimates, not official ratings.** Pace, Shooting,
  Passing, Dribbling, Defending, Goalkeeping (1–99) are judgement
  calls made for gameplay, not EA/Konami-style official ratings and
  not derived from any performance database. Treat them as a starting
  point for balance tuning, not as facts about real players.
- **Club-name spellings are only normalised for the 100 squad clubs.**
  Extra internationals use fuller names (`Real Betis`, `VfB Stuttgart`,
  `VfL Wolfsburg`) while `clubs.csv` uses short names (`Betis`,
  `Stuttgart`, `Wolfsburg`), and many extra internationals play for
  clubs outside the 20 leagues in `clubs.csv` altogether.
- **The fictional Nepali squads do not follow the same GK/DF/MF/FW
  totals split as the real squads.** The real club and national squads
  all start in a 4-4-2 shape (6 DF, 6 MF, 4 FW, 2 GK per 18); the
  fictional teams start in their own formations (4-3-3, 4-4-2, 3-5-2,
  4-3-3), so their totals differ. Pre-existing and cosmetic — the
  starters match each team's formation, which is what matters.
- **Nepal has no national squad in the data.** NEP is among the 211
  national teams, but `national_squads.csv` covers the top 50 teams
  only.

## Known-stale rows — check these first

One stale move has already been fixed:

- **Abdel Abqar** (P0503) — moved Alavés → Getafe. Fixed: listed
  under Getafe (DF, Substitute).

The other five Alavés rows reported stale for 2025–26 are now **fixed**
(verified against the summer 2025 transfer lists, Dec 2026). Each
departed player was moved to the extras range (new PlayerIDs
P2630–P2634) under his 2025–26 club, and Alavés's 18-man squad was
refilled with players who actually joined Alavés that summer:

| Player | Old ID | 2025–26 club (new ID) | Replacement at Alavés |
|---|---|---|---|
| Manu Sánchez | P0505 | Levante, on loan (P2630) | Jon Pacheco (DF, Starter) |
| Kike García | P0510 | Espanyol (P2631) | Lucas Boyé (FW, Starter) |
| Santiago Mouriño | P0513 | Villarreal (P2632) | Yusi (DF, Substitute) |
| Jesús Owono | P0512 | Andorra, on loan (P2633) | Raúl Fernández (GK, Substitute) |
| Asier Villalibre | P0518 | Racing Santander, on loan (P2634) | Mariano Díaz (FW, Substitute) |

The harness now counts 2,334 players and 534 extra internationals.
Do not edit the CSV by hand without re-running
`python3 tests/verify_logic.py`: the harness checks that every squad
still has exactly 18 in-range players, 11 starters + 7 subs, and
unique shirts 1–18.

## Licensing note — read before publishing

Real club and player names are used here **as data**. Names alone are
facts, but publishing a game commercially with real clubs, players,
leagues and competitions would need the relevant licences — that is
why EA and Konami pay for them (club licences, league licences, and
player likeness rights through FIFPro and the clubs). This project has
none of those licences.

Consequences:

- **Do not ship this database commercially as-is.** Before any public
  or commercial release, either secure the licences or replace the
  real-name database with fictional teams (the four Nepali sides are
  the always-safe default, and the squad/club/national-team tables are
  all CSVs that can be swapped without touching C++).
- **No real kits, logos, crests, or branding are included** — and none
  should be added without a licence.
- **No real player likenesses** (faces, photos) are included.
- The fictional Nepali teams, the stadium, the art direction, and all
  C++ code are original works for the Nepal Games Hub project.

## How the data is verified

`tests/verify_logic.py` checks the data against the C++ structs and
against itself: CSV headers match `TeamData.h` field-for-field, IDs
are unique, names are unique after accent folding, ratings are 1–99,
every squad is 18 players by PlayerID range (see
`Content/Data/README.md` for the rule), every national-squad PlayerID
resolves, per-league club counts match `leagues.csv`, the 12 named
tournaments are present, and legends are sequential. It does **not**
check the data against the real world — that is the manual step this
file asks for.
