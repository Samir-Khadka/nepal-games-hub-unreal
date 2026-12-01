# Content/Data

Importable data tables for StreetFootball. The CSVs in this folder are
plain text; they become Unreal DataTables inside the editor.

## How to import (in the Unreal Editor)

1. In the Content Browser, right-click `teams.csv` → **Import**.
2. In the import dialog, set the **Row Structure** to `FTeamInfoRow`
   (the `FTableRowBase` struct declared in `TeamData.h`).
3. Name the resulting asset `DT_Teams` — it will live at
   `/Game/Data/DT_Teams`.
4. Repeat for `players.csv`, choosing row struct `FTeamPlayerRow`,
   and name the asset `DT_Players` (`/Game/Data/DT_Players`).

## How the game uses them

`UStreetFootballGameInstance` and `AStreetFootballGameMode` read
`DT_Teams` and `DT_Players` at runtime: team ratings, formations and kit
colours come from `DT_Teams`; the 18-player squads (11 starters + 7
substitutes — positions, shirt numbers, per-skill ratings, `SquadRole`)
come from `DT_Players`. Edit the CSVs and re-import to change the data —
no C++ change is needed. The CSV header order must match the struct
field order in `TeamData.h` exactly (`SquadRole` last in
`FTeamPlayerRow`); `tests/verify_logic.py` checks this, and the import
will fail in the editor if the columns drift.
