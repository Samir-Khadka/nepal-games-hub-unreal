# Content/Data

Importable data tables for StreetFootball. The CSVs in this folder are
plain text; they become Unreal DataTables inside the editor. The numbers
below are checked by `tests/verify_logic.py` — if you edit a CSV, run it.

## How to import (in the Unreal Editor)

1. In the Content Browser, right-click a CSV → **Import**.
2. In the import dialog, set the **Row Structure** to the struct in the
   table below (declared in `Source/StreetFootball/TeamData.h`).
3. Name the resulting asset as shown — it will live at
   `/Game/Data/<name>`.

| CSV | Row struct | DataTable asset | Rows |
|---|---|---|---|
| `teams.csv` | `FTeamInfoRow` | `DT_Teams` | 4 |
| `players.csv` | `FTeamPlayerRow` | `DT_Players` | 2,329 |
| `national_teams.csv` | `FNationalTeamRow` | `DT_NationalTeams` | 211 |
| `national_squads.csv` | `FNationalSquadRow` | `DT_NationalSquads` | 900 |
| `clubs.csv` | `FClubRow` | `DT_Clubs` | 366 |
| `leagues.csv` | `FLeagueRow` | `DT_Leagues` | 20 |
| `competitions.csv` | `FCompetitionRow` | `DT_Competitions` | 52 |
| `legends.csv` | `FLegendRow` | `DT_Legends` | 62 |

The CSV header order must match the struct field order in `TeamData.h`
exactly (`tests/verify_logic.py` checks this, and the import will fail
in the editor if the columns drift). In `players.csv`, `PlayerID` is
the first column and `Nation` the last; `SquadRole` is second-to-last.

## What each file holds

- **`teams.csv`** — the 4 fictional Nepali teams (Thamel Strikers,
  Patan Kings, Boudha Boys, Lakeside Rovers): display name, kit
  colours, Attack/Midfield/Defence ratings, formation, play style.
- **`players.csv`** — 2,329 players (see the ID ranges below): name,
  club, position, shirt number, six ratings (Pace, Shooting, Passing,
  Dribbling, Defending, Goalkeeping, 1–99), preferred foot, SquadRole
  (`Starter` / `Substitute`), nation code.
- **`national_teams.csv`** — 211 national teams (every FIFA member):
  team code, name, confederation (AFC, CAF, CONCACAF, CONMEBOL, OFC,
  UEFA).
- **`national_squads.csv`** — 18-man squads for the top 50 national
  teams (900 rows): team code, PlayerID, position, shirt, SquadRole.
  Every PlayerID resolves to exactly one `players.csv` row, and no
  player is in two national squads.
- **`clubs.csv`** — 366 clubs across the 20 leagues: club name,
  country, league, `HasSquad` (`Yes` / `No`). 96 clubs have squads;
  the other 270 are names only.
- **`leagues.csv`** — 20 top-flight leagues: name, country, tier (all
  1), `NumClubs`, and `PromotionRelegation` — a description such as
  "3 up / 3 down" or "No relegation" (not a Yes/No flag, despite what
  the `FLeagueRow` comment in `TeamData.h` says).
- **`competitions.csv`** — 52 competitions: the 20 league seasons, 20
  domestic cups, and 12 named tournaments (FIFA World Cup, UEFA Euro,
  Copa América, AFCON, Asian Cup, Gold Cup, UEFA Champions League,
  UEFA Europa League, UEFA Conference League, Copa Libertadores, Copa
  Sudamericana, FIFA Club World Cup). Format is `League`, `Knockout`,
  `Groups of 4 + Knockout`, `League phase + Knockout` or
  `Groups + Knockout`.
- **`legends.csv`** — 62 legends for Legends XI mode (LegendID
  `L001`–`L062`): name, nation, position, era years, main clubs, note.

## PlayerID ranges

| Range | Players | Contents |
|---|---|---|
| P0001–P0072 | 72 | Fictional Nepali players (18 per team × 4 teams) |
| P0101–P0460 | 360 | England Premier League squads (20 clubs × 18) |
| P0501–P0860 | 360 | Spain La Liga squads (20 clubs × 18) |
| P0901–P1260 | 360 | Italy Serie A squads (20 clubs × 18) |
| P1301–P1624 | 324 | Germany Bundesliga squads (18 clubs × 18) |
| P1701–P2024 | 324 | France Ligue 1 squads (18 clubs × 18) |
| P2101–P2629 | 529 | Extra internationals (national-team players outside the squads above) |

Every range is fully packed — row count equals range size, no gaps.
Bundesliga and Ligue 1 have 18 clubs, not 20, so there are 96
full-squad clubs, not 100.

## The squad-by-ID-range rule (important)

A club's 18-man squad is **the rows whose PlayerID falls in a squad
range** — not the rows with that club's TeamName. 73 of the 529 extra
internationals play for top-5-league clubs WITHOUT being in that club's
18-man squad (e.g. a 4th-choice goalkeeper), so counting TeamName rows
overcounts: Lyon has 22 rows in `players.csv` but only 18 squad
players; Manchester City has 21 rows, 18 of them squad players. The
extra range (P2101–P2629) is never a squad row.

Every squad — fictional club, real club, or national team — is 11
starters + 7 substitutes (bench: 1 GK, 2 DF, 2 MF, 2 FW), shirts 1–18
unique per squad (starters 1–11, subs 12–18, starter GK shirt 1, sub
GK shirt 12). Real club and national squads all start in a 4-4-2
shape; the fictional teams start in their own formations (4-3-3,
4-4-2, 3-5-2, 4-3-3), so their position totals differ from the real
squads — cosmetic, pre-existing.

Club-name spellings are only normalised for the 100 squad clubs:
extra internationals use fuller names (`Real Betis`, `VfB Stuttgart`,
`VfL Wolfsburg`) while `clubs.csv` uses short names (`Betis`,
`Stuttgart`, `Wolfsburg`), and many extra internationals play for
clubs outside the 20 leagues in `clubs.csv` altogether. Do not join
`players.csv` TeamName to `clubs.csv` ClubName for the extra rows.

## Known-stale rows (check before any public release)

See `DATA_SOURCES.md` for the full sourcing note. The Alavés rows
reported stale for 2025–26 are now fixed (Dec 2026, verified against
the summer 2025 transfer lists): Manu Sánchez → Levante (P2630),
Kike García → Espanyol (P2631), Santiago Mouriño → Villarreal
(P2632), Jesús Owono → Andorra on loan (P2633), Asier Villalibre →
Racing Santander on loan (P2634) — each moved to the extras range,
with Alavés's squad refilled by Jon Pacheco, Lucas Boyé, Yusi,
Raúl Fernández and Mariano Díaz. **Abdel Abqar** (P0503) was moved
Alavés → Getafe and is listed under Getafe (DF, Substitute). Nepal
(NEP) is in `national_teams.csv` but has no 18-man squad — the squads
cover the top 50 national teams only.

## How the game uses them

`UStreetFootballGameInstance` and `AStreetFootballGameMode` read these
tables at runtime: team ratings, formations and kit colours come from
`DT_Teams`; the 18-player squads (positions, shirt numbers, per-skill
ratings, `SquadRole`) come from `DT_Players`; national teams and
squads from `DT_NationalTeams` / `DT_NationalSquads`; clubs, leagues
and competitions from `DT_Clubs` / `DT_Leagues` / `DT_Competitions`
for the competition setup; legends from `DT_Legends` for Legends XI
mode. Edit the CSVs and re-import to change the data — no C++ change
is needed.
