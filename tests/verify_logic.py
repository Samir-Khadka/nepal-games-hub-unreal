#!/usr/bin/env python3
"""Standalone verification harness for the StreetFootball UE 5.8 project.

Runs with no engine: it mirrors the pure game logic in the C++ sources
and validates the data files against the DataTable structs. Every
constant below is copied from the C++ file cited in its comment — if a
constant changes in C++, change it here too and say so in the commit.

Checks:
  1. CSV headers match the TeamData.h structs field-for-field, in order.
  2. Player data: 72 players, 18 per team, 11 starters + 7 subs,
     bench 1 GK / 2 DF / 2 MF / 2 FW, ratings 1-99, GK shirt 1,
     unique shirts per team.
  3. Formation slots for 4-4-2 / 4-3-3 / 3-5-2 on a 105x68 m pitch.
  4. Stamina math (drain 8/s sprinting, regen 4/s resting).
  5. Shootout order: 5 kicks each + sudden death, early-win detection.
  6. Shot-charge scaling (power = 600 + 1800 * (charge / 1.5)).
  7. Substitution rules (max 5, only at a stoppage or halftime).

Usage: python3 tests/verify_logic.py   (exit code 0 = all checks pass)
"""

import csv
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PLAYERS_CSV = ROOT / "Content" / "Data" / "players.csv"
TEAMS_CSV = ROOT / "Content" / "Data" / "teams.csv"
TEAM_DATA_H = ROOT / "Source" / "StreetFootball" / "TeamData.h"

# ---------------------------------------------------------------------------
# Constants mirrored from the C++ sources (cited per value).
# ---------------------------------------------------------------------------
PITCH_LENGTH_CM = 10500          # 105 m pitch (GAME_DESIGN.md; goal X +-5250)
PITCH_WIDTH_CM = 6800            # 68 m pitch (GAME_DESIGN.md)
GOAL_X_CM = 5250                 # FootballAIController.cpp PositionGoalkeeper
HALF_LENGTH_SECONDS = 180.0      # StreetFootballGameMode.h (default 3 minutes)
EXTRA_TIME_HALF_LENGTH_SECONDS = 150.0  # StreetFootballGameMode.h (2.5 minutes)
RESTART_PAUSE_SECONDS = 3.0      # StreetFootballGameMode.h
MAX_SUBSTITUTIONS = 5            # StreetFootballGameMode.h
STAMINA_DRAIN_PER_S = 8.0        # FootballerCharacter.cpp Tick (sprinting)
STAMINA_REGEN_PER_S = 4.0        # FootballerCharacter.cpp Tick (resting)
STAMINA_MAX = 100.0              # FootballerCharacter.h (Stamina starts at 100)
SUB_STAMINA_THRESHOLD = 35.0     # StreetFootballGameMode.cpp GetAISubSuggestion
SHOT_CHARGE_MAX_TIME = 1.5       # StreetFootballPlayerController.cpp
SHOT_CHARGE_MIN_POWER = 600.0    # StreetFootballPlayerController.cpp (tap)
SHOT_CHARGE_MAX_POWER = 2400.0   # StreetFootballPlayerController.cpp (full hold)
SHOOT_BALL_MIN_POWER = 200.0     # FootballerCharacter.cpp ShootBall clamp
SHOOT_BALL_MAX_POWER = 2500.0    # FootballerCharacter.cpp ShootBall clamp
BALL_KICK_MAX_POWER = 3000.0     # BallActor.cpp Kick clamp
PASS_POWER = 700.0               # FootballerCharacter.cpp PassBall
THROUGH_BALL_POWER = 1100.0      # FootballerCharacter.cpp ThroughBall
DIVE_MIN_SPEED = 600.0           # FootballAIController.cpp ShouldDiveForSave
DIVE_MAX_RANGE = 3000.0          # FootballAIController.cpp ShouldDiveForSave

# Formation slots for the team attacking +X, in cm, on the 105x68 m pitch.
# These are the canonical slots match setup uses (see GAME_DESIGN.md);
# the harness checks they are sane, not that the editor has them yet.
FORMATIONS = {
    "4-4-2": [
        ("GK", -5150, 0),
        ("DF", -3800, -2400), ("DF", -3800, -800),
        ("DF", -3800, 800), ("DF", -3800, 2400),
        ("MF", -1200, -2400), ("MF", -1200, -800),
        ("MF", -1200, 800), ("MF", -1200, 2400),
        ("FW", 1800, -1200), ("FW", 1800, 1200),
    ],
    "4-3-3": [
        ("GK", -5150, 0),
        ("DF", -3800, -2400), ("DF", -3800, -800),
        ("DF", -3800, 800), ("DF", -3800, 2400),
        ("MF", -1200, -1800), ("MF", -1200, 0), ("MF", -1200, 1800),
        ("FW", 2000, -2200), ("FW", 2200, 0), ("FW", 2000, 2200),
    ],
    "3-5-2": [
        ("GK", -5150, 0),
        ("DF", -3800, -1800), ("DF", -3800, 0), ("DF", -3800, 1800),
        ("MF", -1400, -2600), ("MF", -1400, -1300), ("MF", -1200, 0),
        ("MF", -1400, 1300), ("MF", -1400, 2600),
        ("FW", 1800, -1200), ("FW", 1800, 1200),
    ],
}

FAILURES = []


def check(name, condition, detail=""):
    """Record one check; print PASS/FAIL immediately."""
    status = "PASS" if condition else "FAIL"
    line = f"[{status}] {name}"
    if detail:
        line += f" — {detail}"
    print(line)
    if not condition:
        FAILURES.append(name)
    return condition


# ---------------------------------------------------------------------------
# Helpers that mirror the C++ logic exactly.
# ---------------------------------------------------------------------------
def clamp(value, low, high):
    return max(low, min(high, value))


def stamina_after(start, seconds, sprinting):
    """Mirror AFootballerCharacter::Tick: drain 8/s sprinting, regen 4/s."""
    if sprinting:
        stamina = max(0.0, start - STAMINA_DRAIN_PER_S * seconds)
    else:
        stamina = min(STAMINA_MAX, start + STAMINA_REGEN_PER_S * seconds)
    return stamina


def shot_power(charge_seconds):
    """Mirror AStreetFootballPlayerController::OnShootReleased +
    AFootballerCharacter::ShootBall: charge clamps at 1.5 s, power
    600 + 1800 * (charge / 1.5), then ShootBall clamps to 200..2500."""
    charge = clamp(charge_seconds, 0.0, SHOT_CHARGE_MAX_TIME)
    power = SHOT_CHARGE_MIN_POWER + (SHOT_CHARGE_MAX_POWER - SHOT_CHARGE_MIN_POWER) * (charge / SHOT_CHARGE_MAX_TIME)
    return clamp(power, SHOOT_BALL_MIN_POWER, SHOOT_BALL_MAX_POWER)


def shootout_winner(kicks_home, goals_home, kicks_away, goals_away):
    """Mirror AStreetFootballGameMode::CheckShootoutWinner:
    -1 = undecided, 0 = home wins, 1 = away wins."""
    if kicks_home <= 5 and kicks_away <= 5:
        home_remaining = 5 - kicks_home
        away_remaining = 5 - kicks_away
        if goals_home > goals_away + away_remaining:
            return 0
        if goals_away > goals_home + home_remaining:
            return 1
        if kicks_home == 5 and kicks_away == 5:
            if goals_home > goals_away:
                return 0
            if goals_away > goals_home:
                return 1
        return -1
    # Sudden death: after each pair of kicks, a lead decides it.
    if kicks_home == kicks_away:
        if goals_home > goals_away:
            return 0
        if goals_away > goals_home:
            return 1
    return -1


def can_substitute(phase, subs_used):
    """Mirror AStreetFootballGameMode::CanSubstitute: only at a stoppage
    (Restart phase or HalfTime) and with subs still available."""
    at_stoppage = phase in ("Restart", "HalfTime")
    return at_stoppage and subs_used < MAX_SUBSTITUTIONS


def ai_sub_suggestion(on_pitch, bench):
    """Mirror AStreetFootballGameMode::GetAISubSuggestion: the lowest-
    stamina outfield player under 35 stamina, and the fittest
    same-position substitute. Returns (out_shirt, in_shirt) or
    (None, None) when there is no tired player or no matching sub."""
    tired = [p for p in on_pitch if p["role"] != "GK" and p["stamina"] < SUB_STAMINA_THRESHOLD]
    if not tired:
        return None, None
    out_player = min(tired, key=lambda p: p["stamina"])
    same_role = [p for p in bench if p["role"] == out_player["role"]]
    if not same_role:
        return None, None
    in_player = max(same_role, key=lambda p: p["stamina"])
    return out_player["shirt"], in_player["shirt"]


def parse_struct_fields(header_text, struct_name):
    """Parse the UPROPERTY field declarations of one struct in TeamData.h,
    in declaration order. Returns the field names."""
    match = re.search(
        r"struct\s+(?:STREETFOOTBALL_API\s+)?" + re.escape(struct_name) + r"\b.*?\{(.*?)\n\};",
        header_text, re.DOTALL)
    assert match, f"struct {struct_name} not found in TeamData.h"
    body = match.group(1)
    fields = []
    for line in body.splitlines():
        m = re.match(r"\s*(FString|FName|FText|FColor|int32)\s+(\w+)\s*;", line)
        if m:
            fields.append(m.group(2))
    return fields


# ---------------------------------------------------------------------------
# 1. CSV headers match the TeamData.h structs field-for-field, in order.
# ---------------------------------------------------------------------------
def test_csv_struct_match():
    header_text = TEAM_DATA_H.read_text()

    player_fields = parse_struct_fields(header_text, "FTeamPlayerRow")
    with open(PLAYERS_CSV, newline="") as f:
        players_header = next(csv.reader(f))
    check("players.csv header matches FTeamPlayerRow field-for-field",
          players_header == player_fields,
          f"csv={players_header} struct={player_fields}")

    team_fields = parse_struct_fields(header_text, "FTeamInfoRow")
    with open(TEAMS_CSV, newline="") as f:
        teams_header = next(csv.reader(f))
    check("teams.csv header matches FTeamInfoRow field-for-field",
          teams_header == team_fields,
          f"csv={teams_header} struct={team_fields}")

    check("SquadRole is the last FTeamPlayerRow field (existing order kept)",
          player_fields[-1] == "SquadRole", f"last={player_fields[-1]}")


# ---------------------------------------------------------------------------
# 2. Player data validation.
# ---------------------------------------------------------------------------
def test_player_data():
    with open(PLAYERS_CSV, newline="") as f:
        rows = list(csv.DictReader(f))

    check("72 players total", len(rows) == 72, f"got {len(rows)}")

    names = [r["PlayerName"] for r in rows]
    check("player names are unique", len(names) == len(set(names)))

    rating_cols = ["Pace", "Shooting", "Passing", "Dribbling", "Defending", "Goalkeeping"]
    bad_ratings = [(r["PlayerName"], c, r[c]) for r in rows for c in rating_cols
                   if not (1 <= int(r[c]) <= 99)]
    check("all ratings are 1-99", not bad_ratings,
          f"bad={bad_ratings[:3]}" if bad_ratings else "44+28 rows x 6 ratings")

    teams = sorted({r["TeamName"] for r in rows})
    check("4 teams in players.csv", len(teams) == 4, f"{teams}")
    for team in teams:
        team_rows = [r for r in rows if r["TeamName"] == team]
        check(f"{team}: exactly 18 players", len(team_rows) == 18, f"got {len(team_rows)}")
        starters = [r for r in team_rows if r["SquadRole"] == "Starter"]
        subs = [r for r in team_rows if r["SquadRole"] == "Substitute"]
        check(f"{team}: 11 starters + 7 substitutes",
              len(starters) == 11 and len(subs) == 7,
              f"{len(starters)} starters, {len(subs)} subs")
        check(f"{team}: bench is 1 GK / 2 DF / 2 MF / 2 FW",
              Counter(r["Position"] for r in subs) == {"GK": 1, "DF": 2, "MF": 2, "FW": 2},
              f"{Counter(r['Position'] for r in subs)}")
        shirts = [int(r["ShirtNumber"]) for r in team_rows]
        check(f"{team}: shirts are unique, 1-18",
              sorted(shirts) == list(range(1, 19)), f"{sorted(shirts)}")
        check(f"{team}: starter GK wears shirt 1",
              [int(r["ShirtNumber"]) for r in starters if r["Position"] == "GK"] == [1])
        check(f"{team}: substitute GK wears shirt 12",
              [int(r["ShirtNumber"]) for r in subs if r["Position"] == "GK"] == [12])
        check(f"{team}: starters wear 1-11, subs wear 12-18",
              sorted(int(r["ShirtNumber"]) for r in starters) == list(range(1, 12))
              and sorted(int(r["ShirtNumber"]) for r in subs) == list(range(12, 19)))
        bad_roles = [r["SquadRole"] for r in team_rows if r["SquadRole"] not in ("Starter", "Substitute")]
        check(f"{team}: SquadRole is Starter or Substitute", not bad_roles)

    # Sub ratings sit slightly below the starters in their key skill.
    for team in teams:
        for pos, key_skill in (("GK", "Goalkeeping"), ("DF", "Defending"),
                               ("MF", "Passing"), ("FW", "Shooting")):
            starter_best = max(int(r[key_skill]) for r in rows
                               if r["TeamName"] == team and r["Position"] == pos
                               and r["SquadRole"] == "Starter")
            sub_best = max(int(r[key_skill]) for r in rows
                           if r["TeamName"] == team and r["Position"] == pos
                           and r["SquadRole"] == "Substitute")
            check(f"{team} {pos}: best sub {key_skill} ({sub_best}) below best starter ({starter_best})",
                  sub_best < starter_best)


# ---------------------------------------------------------------------------
# 3. Formation slots on a 105x68 m pitch.
# ---------------------------------------------------------------------------
def test_formations():
    with open(TEAMS_CSV, newline="") as f:
        team_rows = list(csv.DictReader(f))
    csv_formations = {r["TeamName"]: r["Formation"] for r in team_rows}
    check("teams.csv formations are all covered by the slot tables",
          set(csv_formations.values()) <= set(FORMATIONS),
          f"{sorted(set(csv_formations.values()))}")

    for name, slots in FORMATIONS.items():
        check(f"{name}: 11 slots", len(slots) == 11, f"got {len(slots)}")
        counts = Counter(role for role, _, _ in slots)
        need = {"4-4-2": {"GK": 1, "DF": 4, "MF": 4, "FW": 2},
                "4-3-3": {"GK": 1, "DF": 4, "MF": 3, "FW": 3},
                "3-5-2": {"GK": 1, "DF": 3, "MF": 5, "FW": 2}}[name]
        check(f"{name}: role counts match the formation ({need})",
              dict(counts) == need, f"{dict(counts)}")
        gk = [(x, y) for role, x, y in slots if role == "GK"]
        check(f"{name}: GK at the goal line (|x + 5250| <= 200)",
              len(gk) == 1 and abs(gk[0][0] + GOAL_X_CM) <= 200, f"GK at {gk}")
        inside = all(abs(x) <= PITCH_LENGTH_CM / 2 and abs(y) <= PITCH_WIDTH_CM / 2
                     for _, x, y in slots)
        check(f"{name}: every slot inside the 105x68 m pitch", inside)
        # Roles run GK -> DF -> MF -> FW from our goal toward theirs.
        max_x = {role: max(x for r, x, _ in slots if r == role)
                 for role in ("GK", "DF", "MF", "FW")}
        check(f"{name}: roles ordered GK < DF < MF < FW by X",
              max_x["GK"] < max_x["DF"] < max_x["MF"] < max_x["FW"], f"{max_x}")
        # No two slots on top of each other (min 500 cm apart).
        min_dist = min(
            ((x1 - x2) ** 2 + (y1 - y2) ** 2) ** 0.5
            for i, (_, x1, y1) in enumerate(slots)
            for (_, x2, y2) in slots[i + 1:])
        check(f"{name}: closest slots {min_dist:.0f} cm apart (>= 500)",
              min_dist >= 500)
        # Mirrored (away) team slots stay inside the pitch too.
        mirrored = [(-x, y) for _, x, y in slots]
        check(f"{name}: mirrored away slots inside the pitch",
              all(abs(x) <= PITCH_LENGTH_CM / 2 and abs(y) <= PITCH_WIDTH_CM / 2
                  for x, y in mirrored))


# ---------------------------------------------------------------------------
# 4. Stamina math.
# ---------------------------------------------------------------------------
def test_stamina():
    check("10 s sprint from 100 stamina -> 20 (drain 8/s)",
          stamina_after(100.0, 10.0, True) == 20.0,
          f"got {stamina_after(100.0, 10.0, True)}")
    check("10 s rest from 0 stamina -> 40 (regen 4/s)",
          stamina_after(0.0, 10.0, False) == 40.0,
          f"got {stamina_after(0.0, 10.0, False)}")
    check("sprint cannot go below 0 (5 stamina, 1 s sprint -> 0)",
          stamina_after(5.0, 1.0, True) == 0.0)
    check("rest cannot exceed 100 (95 stamina, 10 s rest -> 100)",
          stamina_after(95.0, 10.0, False) == 100.0)
    check("sprinting stops at 0 stamina (SetSprinting(false) at 0)",
          stamina_after(5.0, 1.0, True) <= 0.0)


# ---------------------------------------------------------------------------
# 5. Shootout order: 5 kicks each + sudden death, early-win detection.
# ---------------------------------------------------------------------------
def test_shootout():
    cases = [
        # (kicks_home, goals_home, kicks_away, goals_away, expected, why)
        (0, 0, 0, 0, -1, "no kicks yet"),
        (3, 2, 3, 0, -1, "undecided: away can still draw 2-2 with its 2 remaining kicks"),
        (3, 3, 3, 0, 0, "home wins early: away can score at most 2 more, home already has 3"),
        (4, 4, 3, 0, 0, "home wins early: 4 > 0 + 2 remaining"),
        (3, 0, 4, 4, 1, "away wins early: 4 > 0 + 2 remaining"),
        (5, 5, 5, 3, 0, "5 each, home ahead"),
        (5, 3, 5, 5, 1, "5 each, away ahead"),
        (5, 4, 5, 4, -1, "5 each, tied -> sudden death"),
        (6, 5, 6, 4, 0, "sudden death pair complete, home ahead"),
        (6, 5, 6, 5, -1, "sudden death pair complete, still tied"),
        (6, 5, 5, 5, -1, "mid-pair in sudden death, wait for the reply"),
        (7, 6, 7, 5, 0, "second sudden-death pair, home ahead"),
    ]
    for kh, gh, ka, ga, expected, why in cases:
        got = shootout_winner(kh, gh, ka, ga)
        check(f"shootout {kh} kicks {gh}-{ga} ({ka} kicks): "
              f"{'undecided' if expected == -1 else 'home wins' if expected == 0 else 'away wins'}",
              got == expected, f"{why} — got {got}")

    # Full simulated shootout, teams alternating, stopping when decided.
    # Home scores 4 of 5, away scores 2 of 5: decided after away's 4th
    # kick (home 4 > away 2 + 1 remaining) — the 5th kicks never happen.
    kicks = [(True, True), (False, True), (True, True), (False, False),
             (True, True), (False, True), (True, True), (False, False)]
    kh = ka = gh = ga = 0
    winner = -1
    taken = 0
    for is_home, scored in kicks:
        if winner != -1:
            break
        if is_home:
            kh += 1
            gh += scored
        else:
            ka += 1
            ga += scored
        taken += 1
        winner = shootout_winner(kh, gh, ka, ga)
    check("simulated shootout ends early (home wins after 8 kicks, 4-2)",
          winner == 0 and taken == 8 and (kh, ka) == (4, 4),
          f"winner={winner} taken={taken} kicks={kh}-{ka} goals={gh}-{ga}")


# ---------------------------------------------------------------------------
# 6. Shot-charge scaling.
# ---------------------------------------------------------------------------
def test_shot_charge():
    check("tap (0 s hold) -> 600 power", shot_power(0.0) == 600.0,
          f"got {shot_power(0.0)}")
    check("half hold (0.75 s) -> 1500 power", shot_power(0.75) == 1500.0,
          f"got {shot_power(0.75)}")
    check("full hold (1.5 s) -> 2400 power", shot_power(1.5) == 2400.0,
          f"got {shot_power(1.5)}")
    check("over-hold (2.5 s) clamps to the full-hold 2400",
          shot_power(2.5) == 2400.0, f"got {shot_power(2.5)}")
    check("full-hold 2400 is inside ShootBall's 200..2500 clamp",
          SHOOT_BALL_MIN_POWER <= shot_power(1.5) <= SHOOT_BALL_MAX_POWER)
    check("charged shot is stronger than a through ball (2400 > 1100)",
          shot_power(1.5) > THROUGH_BALL_POWER)
    check("charged shot is within the ball's 0..3000 kick clamp",
          shot_power(1.5) <= BALL_KICK_MAX_POWER)


# ---------------------------------------------------------------------------
# 7. Substitution rules.
# ---------------------------------------------------------------------------
def test_substitutions():
    for phase in ("FirstHalf", "SecondHalf", "PreMatch", "FullTime",
                  "Shootout", "ExtraTimeFirstHalf", "ExtraTimeSecondHalf"):
        check(f"no subs during {phase}",
              not can_substitute(phase, 0))
    for phase in ("Restart", "HalfTime"):
        check(f"subs allowed during {phase} (0 used)",
              can_substitute(phase, 0))
        check(f"subs allowed during {phase} (4 used)",
              can_substitute(phase, 4))
        check(f"no subs during {phase} once 5 are used",
              not can_substitute(phase, 5))
        check(f"no 6th sub during {phase}",
              not can_substitute(phase, 6))

    on_pitch = [
        {"shirt": 2, "role": "DF", "stamina": 90.0},
        {"shirt": 6, "role": "MF", "stamina": 28.0},
        {"shirt": 9, "role": "FW", "stamina": 22.0},
        {"shirt": 1, "role": "GK", "stamina": 10.0},
    ]
    bench = [
        {"shirt": 12, "role": "GK", "stamina": 100.0},
        {"shirt": 15, "role": "MF", "stamina": 88.0},
        {"shirt": 16, "role": "MF", "stamina": 95.0},
        {"shirt": 17, "role": "FW", "stamina": 80.0},
    ]
    out_shirt, in_shirt = ai_sub_suggestion(on_pitch, bench)
    check("AI sub: lowest-stamina outfield player under 35 comes off (#9, 22 stamina)",
          out_shirt == 9, f"got #{out_shirt}")
    check("AI sub: fittest same-position sub goes on (#17 FW, 80 stamina)",
          in_shirt == 17, f"got #{in_shirt}")
    check("AI sub: tired GK is never suggested (GK excluded)",
          ai_sub_suggestion([{"shirt": 1, "role": "GK", "stamina": 10.0}], bench) == (None, None))
    check("AI sub: no suggestion when nobody is under 35 stamina",
          ai_sub_suggestion([{**p, "stamina": 60.0} for p in on_pitch], bench) == (None, None))
    check("AI sub: no suggestion when no same-position sub exists",
          ai_sub_suggestion(on_pitch, [b for b in bench if b["role"] != "FW"]) == (None, None))


# ---------------------------------------------------------------------------
# 8. Cross-constant sanity (values from different files must agree).
# ---------------------------------------------------------------------------
def test_constants():
    check("extra-time half (150 s) is shorter than a normal half (180 s)",
          EXTRA_TIME_HALF_LENGTH_SECONDS < HALF_LENGTH_SECONDS)
    check("restart pause (3 s) is positive and short", 0 < RESTART_PAUSE_SECONDS <= 5)
    check("pass (700) < through ball (1100) < full shot (2400)",
          PASS_POWER < THROUGH_BALL_POWER < SHOT_CHARGE_MAX_POWER)
    check("goal X (+-5250) is half the pitch length (10500)",
          GOAL_X_CM * 2 == PITCH_LENGTH_CM)
    check("dive trigger speed (600) is below a full shot's ball speed",
          DIVE_MIN_SPEED < SHOT_CHARGE_MAX_POWER)
    check("dive range (3000 cm) covers the penalty area and more",
          DIVE_MAX_RANGE >= 1650)


def main():
    print("StreetFootball logic harness — tests/verify_logic.py")
    print(f"Project root: {ROOT}")
    print()
    test_csv_struct_match()
    test_player_data()
    test_formations()
    test_stamina()
    test_shootout()
    test_shot_charge()
    test_substitutions()
    test_constants()
    print()
    if FAILURES:
        print(f"FAILED: {len(FAILURES)} check(s) failed:")
        for name in FAILURES:
            print(f"  - {name}")
        return 1
    print("All checks passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
