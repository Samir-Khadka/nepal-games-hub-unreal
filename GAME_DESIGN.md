# Street Football (UE5.8) — Game Design

The full design for the Nepal Games Hub football game, rebuilt as a native
Unreal Engine 5.8 game. This is the design the scaffold implements in C++
and data. It is an original game in the shape of eFootball — 11v11
simulation, Dream-Team-style squads, mobile-shaped touch controls — with a
world database of real clubs, leagues, national teams and players (see
"Teams and the world database" below and `DATA_SOURCES.md` for the
sourcing and licensing notes), plus the fictional Nepali teams as the
always-safe default. No Konami code, art, logos, kits or branding
anywhere.

## The game in one line

An 11v11 football simulation set in a floodlit Kathmandu stadium at dusk:
build your fictional Nepali street squad, play full matches against the AI
(or a friend's AI team), climb a weekly league, and win shootouts.

## Teams and the world database

The game ships with a world database in `Content/Data/` (imported as
DataTables; see `Content/Data/README.md` and `DATA_SOURCES.md`). The
numbers below are what `tests/verify_logic.py` checks — if they change,
the harness must change with them.

- **Fictional Nepali teams (the always-safe default):** four sides in
  `teams.csv` / `players.csv` (P0001–P0072), 18 players each — Thamel
  Strikers (4-3-3, high press), Patan Kings (4-4-2, balanced), Boudha
  Boys (3-5-2, counter-attack), Lakeside Rovers (4-3-3, possession).
  Their starter shapes follow their formations, unlike the real squads
  (all 4-4-2), so their position totals differ — cosmetic, pre-existing.
- **Real clubs:** 366 clubs in `clubs.csv` across 20 leagues in
  `leagues.csv` (top flights only). 96 of them have full 18-man squads
  in `players.csv` — the top 5 leagues (England, Spain, Italy 20 clubs
  each; Germany and France 18 each, so 96 full squads, not 100). The
  other 270 clubs are names only (no players).
- **Real players:** 2,329 in `players.csv` — the 72 fictional Nepali
  players, 1,728 top-5-league squad players (18 per club × 96 clubs),
  and 529 extra internationals. A club's squad is found by PlayerID
  range, not by counting TeamName rows: 73 of the extra internationals
  play for top-5 clubs without being in that club's 18-man squad (e.g.
  a 4th-choice goalkeeper), so Lyon has 22 rows in the file but only
  18 squad players. Ratings are Pace, Shooting, Passing, Dribbling,
  Defending, Goalkeeping, 1–99, and are estimates, not official ratings.
- **National teams:** 211 in `national_teams.csv` (every FIFA member),
  with 18-man squads for the top 50 in `national_squads.csv` (900 rows).
  Nepal is among the 211 teams but has no squad — the top 50 only.
- **Competitions:** 52 in `competitions.csv` — the 20 league seasons,
  20 domestic cups, and 12 named tournaments (World Cup, Euro, Copa
  América, AFCON, Asian Cup, Gold Cup, Champions League, Europa League,
  Conference League, Copa Libertadores, Copa Sudamericana, Club World
  Cup).
- **Legends:** 62 in `legends.csv` (Pelé to Messi) for Legends XI mode.

Each squad — fictional, real club, or national — has 18 players: 11
starters plus 7 substitutes (1 GK, 2 DF, 2 MF, 2 FW), shirts 1–11 for
starters and 12–18 for subs, each with a `SquadRole` of `Starter` or
`Substitute`. Substitutes rate slightly below the starters in their key
skill in the fictional squads, so bringing one on is a real trade-off;
that pattern does not hold for every real club (35 position groups
break it), so it is only checked for the fictional teams. Ratings
matter: a fast winger beats a slow full-back, a strong keeper saves
more, a good passer splits defences.

## Formation slots

Match setup places the 11 starters on a 105×68 m pitch (10500×6800 cm,
goals at X = ±5250) using these canonical slots for the team attacking
+X — mirror X for the team attacking −X. These are the slots
`tests/verify_logic.py` checks; use them when spawning the teams.

| Formation | GK | DF | MF | FW |
|---|---|---|---|---|
| 4-4-2 | (−5150, 0) | (−3800, ±2400), (−3800, ±800) | (−1200, ±2400), (−1200, ±800) | (1800, ±1200) |
| 4-3-3 | (−5150, 0) | (−3800, ±2400), (−3800, ±800) | (−1200, −1800), (−1200, 0), (−1200, 1800) | (2000, ±2200), (2200, 0) |
| 3-5-2 | (−5150, 0) | (−3800, −1800), (−3800, 0), (−3800, 1800) | (−1400, ±2600), (−1400, ±1300), (−1200, 0) | (1800, ±1200) |

## Match structure

- **Full match:** 11v11, 3- or 5-minute halves (selectable), kickoff, goals,
  halftime screen with stats, full time.
- **Restarts:** after a goal the conceding team takes the kickoff; the
  game mode also handles throw-ins, corners and goal kicks
  (`ERestartType`, `BeginRestart`) as a short pause that resumes the
  phase play was in.
- **Substitutions:** up to 5 per team per match, only at a stoppage (a
  restart pause or halftime) — `CanSubstitute` / `MakeSubstitution` in
  the game mode. The AI suggests a sub when an outfield player drops
  under 35 stamina: the most tired player off, the fittest same-position
  substitute on (`GetAISubSuggestion`).
- **Extra time + shootout:** a tied *knockout* match (`bKnockoutMatch`
  on the game instance) goes to two 2.5-minute extra-time halves, then a
  shootout — 5 kicks each, then sudden death, with early-win detection
  (`ShootoutKick`). A tied league match ends as a draw.
- **Stats + events feed:** possession (accrued in Tick from the team
  holding the ball), shots, shots on target, passes, pass accuracy, and
  a timestamped events feed (goals, restarts, subs, shootout kicks) —
  `FMatchStats` / `FMatchEvent` in the game mode, shown by the HUD.
- **Penalty shootout:** 5 kicks each + sudden death, aim + power, keeper
  dives.
- **VAR review:** a goal, a penalty decision, a red-card offence or a
  case of mistaken identity can be reviewed (`UStreetFootballVARReview`,
  owned by the game mode, `RequestVARReview`). A review takes 4 seconds
  and pauses the match clock; the decision follows only the evidence
  flags — offside or handball in the build-up disallows a goal, a foul
  awards a penalty, and a card shown to the wrong player is overturned.
  The HUD shows a "VAR REVIEW" banner while it runs and the decision
  goes into the match-events feed. There is no randomness: the same
  incident and evidence always give the same decision.
- **Goal-line technology:** before a goal is confirmed, the ball is
  checked against the goal line at X = ±5250 cm (`ABallActor::
  CheckGoalLine`, via `CheckGoalLineForGoal` in the game mode). A goal
  counts only when the whole ball is over the line — the ball centre
  has crossed the line by more than one ball radius (22 cm). A centre
  more than one radius short is no goal; anything within one radius of
  the line either way is "check required" and is logged in the
  events feed with a HUD line. Note the boundary: exactly one radius
  past the line is *not* a goal in the code (strict `>`), despite the
  header comment saying "at least the ball radius".
- **Weekly league:** results feed a league table; one new round per week
  per team in the hub's weekly rhythm.
- **Squad building (Dream-Team shape, original):** sign and develop
  fictional players, pick a formation and a style, level players up with
  match experience. No real players, no card packs copying another game's
  economy.

## Competitions

The competition engine (`UCompetitionManager`, owned by the game
instance) is pure logic — no engine dependencies beyond CoreMinimal —
so `tests/verify_logic.py` mirrors it exactly.

- **League season** (`StartLeagueSeason`): a round-robin where every
  pair of teams meets once (a second round with reversed home/away is a
  follow-up, not done here). 3 points for a win, 1 for a draw. The
  table is ordered by points, then goal difference, then goals scored,
  then team name (A–Z). The champion is the top row once games have
  been played.
- **Group + knockout tournaments** (`StartWorldCupStyleTournament`,
  `StartChampionsLeagueStyleTournament`): teams split into groups of
  exactly 4 ("Group A", "Group B", … — a count that does not divide
  into 4s makes no groups). The top 2 of each group advance, by the
  same ordering as the league table. Knockout rounds pair advancers in
  order (1v2, 3v4, …); a single-leg draw goes to a shootout, and a
  two-legged tie is decided on aggregate, then away goals (the away
  team's first-leg goals against the home team's second-leg goals,
  since the second leg swaps venue), then a shootout. The tournament
  completes when every tie in the final round is decided.
- **Legends XI mode** (`SelectLegendsTeam`): the home team becomes the
  Legends XI, built from the 62 legends in `legends.csv` via the editor.

**Fouls, offside and cards are NOT in this version.** The match is played
as continuous open play with restarts and no stoppages for fouls. That is
a deliberate scope decision, not an oversight — do not build fouls or
offside before the core match plays well. (VAR can still review an
offside or a handball in the build-up of a goal and can overturn a card
shown to the wrong player — those are review decisions driven by
evidence flags, not foul/offside simulation during play.)

## Controls

| Action | Keyboard | Gamepad | Touch (mobile shape) |
|---|---|---|---|
| Move | WASD / arrows | Left stick | Virtual stick (left thumb) |
| Pass | J | A / Cross | PASS button |
| Through ball | K | Y / Triangle | THRU button |
| Shoot (hold to charge) | L | B / Circle | SHOOT button |
| Sprint (hold) | Shift | Right shoulder | SPRINT button |
| Switch player / Tackle | Q | X / Square | SWITCH button |
| Pause | Esc | Start | Pause button |
| Wide camera view | V | View / Back button | — |

Passing aims toward a teammate in the stick direction. Through balls lead a
forward runner. Shooting has power (hold) and aim (stick direction): a tap
fires at ~600 power, a full 1.5 s hold at ~2400 (see
`AStreetFootballPlayerController::OnShootReleased`). Sprint
drains stamina; a tired player is slower and passes worse.

## AI

- **Teammates:** hold formation, make forward runs, offer passing options,
  track back when possession is lost.
- **Opponents:** press the ball carrier, mark runners, intercept passes,
  shoot when in range.
- **Defensive line:** defenders shift as a unit, holding a line goal-side
  of the ball (`HoldDefensiveLine`), never dropping deeper than 800 cm in
  front of their own goal line.
- **Marking:** a marker stands goal-side of their opponent — between the
  attacker and the goal, not just next to them (`MarkOpponent`).
- **Set pieces:** attackers take near-post / far-post / edge-of-box spots
  for corners and edge-of-box spots for free kicks; defenders cover the
  posts zonally and form a wall for free kicks (`TakeCornerPosition`,
  `TakeFreeKickPosition`).
- **Goalkeeper:** positions on the line between the ball and the goal
  centre, tracks the ball across the goal mouth and steps out to narrow
  the angle when the ball is close; dives only when the ball is actually
  travelling toward the goal fast enough (`ShouldDiveForSave` /
  `DiveForSave`, `PositionGoalkeeper`).
- Difficulty (Easy / Normal / Hard) scales reaction speed, pressing
  intensity and shooting accuracy — never the player's ratings.

## Presentation

- **Camera:** elevated broadcast side view that follows the ball, with
  four states — Open Play, Set Piece, Goal Celebration and Wide
  (`ECameraState`). In open play the camera zooms in when the ball is in
  the final third and pulls back a little when the ball is travelling
  fast; a goal pushes in for ~3 seconds (`StartGoalCelebration`) and then
  returns to the previous state. Wide view (V / View button) pulls back
  to show the whole pitch. This is the eFootball default-camera feel.
- **Stadium:** 105×68 m pitch with mow stripes, goals with nets, four
  stands with an animated crowd, four floodlight pylons, pagoda roofs and
  the Himalayas on the horizon, dusk sky. The Kathmandu identity is the
  setting, not a brand.
- **Players:** low-poly-to-mid-poly humanoids with kit colours, shirt
  numbers, varied skin tones and hair; run / kick / slide / dive
  animation. Goalkeepers in gold.
- **HUD:** score bug (teams + score + clock), stamina bar, controlled
  player indicator, goal celebration beat with confetti, plus the
  match-events feed (last 4 events), a stats screen (possession %,
  shots, shots on target, passes, pass accuracy), a subs-remaining
  readout with a pending-substitution line, a "GOAL!" banner with the
  scoring team, a shot-charge bar while a shot is held, a "VAR REVIEW"
  banner with the incident text while a review runs, and a goal-line
  check line after a near-line call. The C++ HUD
  draws these with `DrawHUD`; the visual UMG layout stays an editor step.
- **Audio:** crowd ambience that rises with attacks, whistle, kick thump,
  goal cheer. Original or licensed audio only.

## Progression and hub link

This UE game is the flagship football game of the Nepal Games Hub (the web
hub already has Bagh Chal, Street Football web, and Kathmandu Vice). The hub
identity — one player profile, coins, weekly leaderboards, daily
challenges — carries over in spirit: match wins, goals and shootout wins
earn hub progress. The exact account/coin sync between the native game and
the web hub is a later design decision; do not build it before the match
itself plays well.

## What is deliberately not in the game

- No real kits, logos or branding. Real club and player *names* are in
  the world database as data (see `DATA_SOURCES.md` for the licensing
  note — publishing the game commercially with real names would need
  the relevant licences, which is why EA and Konami pay for them).
- No fouls, no offside, no cards — see "Match structure" above.
  (VAR review decisions and goal-line checks exist, but they are
  evidence-driven reviews, not foul/offside simulation during play.)
- No gambling, no real-money purchases, no coins that can be cashed out.
- No open-world city, no story mode, no online multiplayer in the first
  version. Online play is a later decision, only if the player base
  justifies a server.

## Milestones (rough)

1. Stadium map + mannequin running, ball rolling, camera following.
2. Passing / shooting / tackling working; first full match vs AI.
3. Squads (18 players, subs), formations, ratings affecting play;
   restarts, extra time, shootout mode, stats + events feed, VAR review,
   goal-line checks, league seasons, group + knockout tournaments and
   Legends XI mode — the C++ for all of these is written; it still needs
   compiling and playtesting. The world database (96 full-squad clubs,
   211 national teams, 2,329 players, 62 legends) is in place as CSVs.
4. Menus, league table, audio, balance; Windows package plays clean.
5. Android packaging and mobile controls (touch interface, performance).

## Verification (no engine needed)

`tests/verify_logic.py` mirrors the pure game logic in Python (formation
slots, stamina, shootout order, shot-charge scaling, substitution rules,
the VAR decision matrix, goal-line maths, and the competition engine:
league tables, groups, knockout rounds, two-legged ties) and checks the
CSVs against the `TeamData.h` structs field-for-field — all 8 tables
(players, teams, national teams, national squads, clubs, leagues,
competitions, legends).
`tests/static_checks.py` checks the uproject, the INI files, the C++
structure (brace balance, `#pragma once`, own-header-first,
`GENERATED_BODY`, includes, banned patterns), that the INI input
names match the controller bindings in both directions, and the new
VAR / competition / goal-line declarations. Both run on
every push via `.github/workflows/scaffold-check.yml`. Neither proves the
project compiles — only the editor on a PC with UE 5.8 does that.
