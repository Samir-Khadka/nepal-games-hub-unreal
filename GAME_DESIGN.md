# Street Football (UE5.8) — Game Design

The full design for the Nepal Games Hub football game, rebuilt as a native
Unreal Engine 5.8 game. This is the design the scaffold implements in C++
and data. It is an original game in the shape of eFootball — 11v11
simulation, Dream-Team-style squads, mobile-shaped touch controls — with
fictional Nepali teams and original art only. No Konami code, art, logos,
players or clubs anywhere.

## The game in one line

An 11v11 football simulation set in a floodlit Kathmandu stadium at dusk:
build your fictional Nepali street squad, play full matches against the AI
(or a friend's AI team), climb a weekly league, and win shootouts.

## Teams (fictional — see Content/Data/teams.csv)

| Team | Identity | Formation | Style |
|---|---|---|---|
| Thamel Strikers | Fast attack, red kits | 4-3-3 | High press, quick wingers |
| Patan Kings | Balanced, royal blue | 4-4-2 | Solid all-round |
| Boudha Boys | Strong defence, gold | 3-5-2 | Counter-attack |
| Lakeside Rovers | Technical passing, teal | 4-3-3 | Possession |

Each team has 11 rated players (see Content/Data/players.csv): Pace,
Shooting, Passing, Dribbling, Defending, Goalkeeping, 1–99. Ratings matter:
a fast winger beats a slow full-back, a strong keeper saves more, a good
passer splits defences.

## Match structure

- **Full match:** 11v11, 3- or 5-minute halves (selectable), kickoff, goals,
  halftime screen with stats, full time. Throw-ins, goal kicks, corners.
  No offside and no fouls/cards in the first playable version (add them
  later if the core plays well — do not build them before the core works).
- **Penalty shootout:** 5 kicks each + sudden death, aim + power, keeper
  dives.
- **Weekly league:** results feed a league table; one new round per week
  per team in the hub's weekly rhythm.
- **Squad building (Dream-Team shape, original):** sign and develop
  fictional players, pick a formation and a style, level players up with
  match experience. No real players, no card packs copying another game's
  economy.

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

Passing aims toward a teammate in the stick direction. Through balls lead a
forward runner. Shooting has power (hold) and aim (stick direction). Sprint
drains stamina; a tired player is slower and passes worse.

## AI

- **Teammates:** hold formation, make forward runs, offer passing options,
  track back when possession is lost.
- **Opponents:** press the ball carrier, mark runners, intercept passes,
  shoot when in range.
- **Goalkeeper:** positions on the line, dives for saves, distributes after
  a catch.
- Difficulty (Easy / Normal / Hard) scales reaction speed, pressing
  intensity and shooting accuracy — never the player's ratings.

## Presentation

- **Camera:** elevated broadcast side view that follows the ball, with a
  wide toggle. This is the eFootball default-camera feel.
- **Stadium:** 105×68 m pitch with mow stripes, goals with nets, four
  stands with an animated crowd, four floodlight pylons, pagoda roofs and
  the Himalayas on the horizon, dusk sky. The Kathmandu identity is the
  setting, not a brand.
- **Players:** low-poly-to-mid-poly humanoids with kit colours, shirt
  numbers, varied skin tones and hair; run / kick / slide / dive
  animation. Goalkeepers in gold.
- **HUD:** score bug (teams + score + clock), stamina bar, controlled
  player indicator, goal celebration beat with confetti.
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

- No real clubs, players, leagues, kits or logos.
- No gambling, no real-money purchases, no coins that can be cashed out.
- No open-world city, no story mode, no online multiplayer in the first
  version. Online play is a later decision, only if the player base
  justifies a server.

## Milestones (rough)

1. Stadium map + mannequin running, ball rolling, camera following.
2. Passing / shooting / tackling working; first full match vs AI.
3. Squads, formations, ratings affecting play; shootout mode.
4. Menus, league table, audio, balance; Windows package plays clean.
5. Android packaging and mobile controls (touch interface, performance).
