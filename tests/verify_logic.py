#!/usr/bin/env python3
"""Standalone verification harness for the StreetFootball UE 5.8 project.

Runs with no engine: it mirrors the pure game logic in the C++ sources
and validates the data files against the DataTable structs. Every
constant below is copied from the C++ file cited in its comment — if a
constant changes in C++, change it here too and say so in the commit.

Checks:
  1. CSV headers match the TeamData.h structs field-for-field, in order
     (players, teams, national teams, national squads, clubs, leagues,
     competitions, legends).
  2. Player data: 2,334 players, unique IDs and accent-folded unique
     names, 100 full squads of 18 (11 starters + 7 subs) found by
     PlayerID RANGE (see the squad-by-range rule below), 534 extra
     internationals, ratings 1-99.
  3. National teams and squads: 211 teams, 50 squads of 18, every
     squad PlayerID resolving to exactly one player.
  4. Clubs and leagues: 366 clubs (96 with squads), 20 leagues,
     per-league club counts matching leagues.csv.
  5. Competitions: 52 rows, the 12 named tournaments, league and cup
     rows matching leagues.csv.
  6. Legends: 62 rows, sequential LegendIDs, distinct names.
  7. VAR decision matrix (mirrors VARReview.cpp ResolveReview exactly).
  8. Goal-line maths (mirrors BallActor.cpp exactly: the whole ball
     is over when its centre is at least one radius past the line).
  9. Competition engine (mirrors CompetitionManager.cpp exactly):
     league tables, groups, knockout rounds, two-legged ties.
 10. Formation slots for 4-4-2 / 4-3-3 / 3-5-2 on a 105x68 m pitch.
 11. Stamina math (drain 8/s sprinting, regen 4/s resting).
 12. Shootout order: 5 kicks each + sudden death, early-win detection.
 13. Shot-charge scaling (power = 600 + 1800 * (charge / 1.5)).
 14. Substitution rules (max 5, only at a stoppage or halftime).

Usage: python3 tests/verify_logic.py   (exit code 0 = all checks pass)
"""

import csv
import re
import sys
import unicodedata
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA_DIR = ROOT / "Content" / "Data"
PLAYERS_CSV = DATA_DIR / "players.csv"
TEAMS_CSV = DATA_DIR / "teams.csv"
NATIONAL_TEAMS_CSV = DATA_DIR / "national_teams.csv"
NATIONAL_SQUADS_CSV = DATA_DIR / "national_squads.csv"
CLUBS_CSV = DATA_DIR / "clubs.csv"
LEAGUES_CSV = DATA_DIR / "leagues.csv"
COMPETITIONS_CSV = DATA_DIR / "competitions.csv"
LEGENDS_CSV = DATA_DIR / "legends.csv"
TEAM_DATA_H = ROOT / "Source" / "StreetFootball" / "TeamData.h"
VAR_REVIEW_CPP = ROOT / "Source" / "StreetFootball" / "VARReview.cpp"
BALL_ACTOR_CPP = ROOT / "Source" / "StreetFootball" / "BallActor.cpp"
COMPETITION_MANAGER_CPP = ROOT / "Source" / "StreetFootball" / "CompetitionManager.cpp"

# ---------------------------------------------------------------------------
# Constants mirrored from the C++ sources (cited per value).
# ---------------------------------------------------------------------------
PITCH_LENGTH_CM = 10500          # 105 m pitch (GAME_DESIGN.md; goal X +-5250)
PITCH_WIDTH_CM = 6800            # 68 m pitch (GAME_DESIGN.md)
GOAL_X_CM = 5250                 # FootballAIController.cpp PositionGoalkeeper
BALL_RADIUS_CM = 22.0            # BallActor.cpp: BallCollision InitSphereRadius(22.0f)
BALL_RADIUS_FALLBACK_CM = 11.0   # BallActor.cpp GetBallRadiusCm: no component -> 11.0f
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
VAR_REVIEW_DURATION_SECONDS = 4.0  # VARReview.cpp constructor (ReviewDurationSeconds)

# PlayerID ranges in players.csv (see Content/Data/README.md).
# Each range is fully packed: row count == range size, no gaps.
ID_RANGES = {
    "Fictional": (1, 72),
    "EPL": (101, 460),
    "La Liga": (501, 860),
    "Serie A": (901, 1260),
    "Bundesliga": (1301, 1624),
    "Ligue 1": (1701, 2024),
    "Extra internationals": (2101, 2634),
}
# The six squad ranges: a club's 18-man squad is the rows whose
# PlayerID falls in one of these. Extra internationals (P2101+) are
# never squad rows, even when they play for a top-5 club.
SQUAD_ID_RANGES = [v for k, v in ID_RANGES.items() if k != "Extra internationals"]

CONFEDERATIONS = {"AFC", "CAF", "CONCACAF", "CONMEBOL", "OFC", "UEFA"}

# The 12 named tournaments in competitions.csv (non-domestic rows).
NAMED_TOURNAMENTS = {
    "FIFA World Cup": "Groups of 4 + Knockout",
    "UEFA Euro": "Groups of 4 + Knockout",
    "Copa América": "Groups + Knockout",
    "AFCON": "Groups of 4 + Knockout",
    "Asian Cup": "Groups of 4 + Knockout",
    "Gold Cup": "Groups of 4 + Knockout",
    "UEFA Champions League": "League phase + Knockout",
    "UEFA Europa League": "League phase + Knockout",
    "UEFA Conference League": "League phase + Knockout",
    "Copa Libertadores": "Groups of 4 + Knockout",
    "Copa Sudamericana": "Groups of 4 + Knockout",
    "FIFA Club World Cup": "Groups of 4 + Knockout",
}
COMPETITION_FORMATS = {"League", "Knockout", "Groups of 4 + Knockout",
                       "League phase + Knockout", "Groups + Knockout"}
COMPETITION_SCOPES = {"Domestic League", "Domestic Cup", "Continental", "World"}
COMPETITION_FREQUENCIES = {"Annual", "Every 4 years", "Every 2 years"}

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


def fold_name(name):
    """Fold a player name for uniqueness: map the letters NFKD cannot
    decompose (this caught a real duplicate, 'Leo Østigård' twice, that
    a plain string check missed), then strip combining marks and
    lowercase. Both cases are mapped: 'Østigård' and 'Ostigard' must
    fold to the same string, so Ø/Æ/Đ/Ł/Þ are mapped too."""
    replacements = {"ø": "o", "Ø": "o", "æ": "ae", "Æ": "ae",
                    "đ": "d", "Đ": "d", "ł": "l", "Ł": "l",
                    "ß": "ss", "þ": "th", "Þ": "th"}
    folded = "".join(replacements.get(ch, ch) for ch in name)
    folded = unicodedata.normalize("NFKD", folded)
    folded = "".join(ch for ch in folded if not unicodedata.combining(ch))
    return folded.lower()


def player_id_number(player_id):
    return int(player_id[1:])


def in_id_range(player_id, ranges):
    number = player_id_number(player_id)
    return any(low <= number <= high for low, high in ranges)


def load_csv(path):
    with open(path, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def csv_header(path):
    with open(path, newline="", encoding="utf-8") as f:
        return next(csv.reader(f))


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


# --- VAR review: mirror of UStreetFootballVARReview (VARReview.cpp). ---
def var_decision(incident, offside, foul, handball, wrong_player):
    """Mirror UStreetFootballVARReview::ResolveReview, rule per case:
    Goal: offside || handball disallows, else stands (foul is ignored).
    PenaltyDecision: foul awards, else no penalty.
    RedCardOffence / MistakenIdentity: wrong player overturns, else upheld.
    Anything else: NoDecision."""
    if incident == "Goal":
        return "GoalDisallowed" if (offside or handball) else "GoalStands"
    if incident == "PenaltyDecision":
        return "PenaltyAwarded" if foul else "PenaltyNotAwarded"
    if incident in ("RedCardOffence", "MistakenIdentity"):
        return "CardOverturned" if wrong_player else "CardUpheld"
    return "NoDecision"


class VARReview:
    """Mirror of the UStreetFootballVARReview state machine: BeginReview
    refuses while Reviewing, TickReview counts the 4 s down and resolves
    at zero, ResetReview returns to Idle."""

    def __init__(self):
        self.state = "Idle"
        self.decision = "NoDecision"
        self.incident = "Goal"
        self.remaining = 0.0
        self.evidence = (False, False, False, False)

    def begin(self, incident, offside, foul, handball, wrong_player):
        if self.state == "Reviewing":
            return False
        self.incident = incident
        self.evidence = (offside, foul, handball, wrong_player)
        self.decision = "NoDecision"
        self.remaining = VAR_REVIEW_DURATION_SECONDS
        self.state = "Reviewing"
        return True

    def tick(self, delta):
        if self.state != "Reviewing":
            return
        self.remaining -= delta
        if self.remaining <= 0.0:
            self.remaining = 0.0
            self.resolve()

    def resolve(self):
        self.decision = var_decision(self.incident, *self.evidence)
        self.state = "Resolved"

    def reset(self):
        self.state = "Idle"
        self.decision = "NoDecision"
        self.remaining = 0.0
        self.evidence = (False, False, False, False)


# --- Goal-line technology: mirror of ABallActor (BallActor.cpp). ---
def whole_ball_crossed_line(ball_x, goal_line_x, radius, attacking_positive_x):
    """Mirror ABallActor::HasWholeBallCrossedLine: the whole ball is
    over when its centre is at least one ball radius past the line
    (>= / <=), matching the header comment."""
    if attacking_positive_x:
        return ball_x >= goal_line_x + radius
    return ball_x <= goal_line_x - radius


def check_goal_line(ball_x, goal_line_x, radius, attacking_positive_x):
    """Mirror ABallActor::CheckGoalLine: GoalConfirmed when the whole
    ball is over, NoGoal when the centre is more than one radius short
    of the line, CheckRequired when within one radius either way."""
    if whole_ball_crossed_line(ball_x, goal_line_x, radius, attacking_positive_x):
        return "GoalConfirmed"
    short_of_line = (goal_line_x - ball_x) if attacking_positive_x else (ball_x - goal_line_x)
    if short_of_line > radius:
        return "NoGoal"
    return "CheckRequired"


# --- Competition engine: mirror of UCompetitionManager. ---
class LeagueRow:
    def __init__(self, team):
        self.team = team
        self.played = 0
        self.won = 0
        self.drawn = 0
        self.lost = 0
        self.goals_for = 0
        self.goals_against = 0
        self.points = 0

    @property
    def goal_difference(self):
        return self.goals_for - self.goals_against


def _table_sort_key(row):
    # Mirror LeagueRowComesFirst / GroupRowComesFirst: points, then goal
    # difference, then goals for, then team name (A-Z).
    return (-row.points, -row.goal_difference, -row.goals_for, row.team)


class CompetitionManager:
    """Mirror of UCompetitionManager (CompetitionManager.cpp)."""

    def __init__(self):
        self.reset()

    def reset(self):
        self.league_rows = {}
        self.league_fixtures = []
        self.groups = []
        self.group_rows = {}
        self.knockout_ties = []

    def generate_round_robin_fixtures(self, team_names):
        # Every pair meets once; home is the earlier-listed team.
        # A second round with reversed home/away is a follow-up, not done here.
        self.league_fixtures = []
        self.league_rows = {}
        for first in range(len(team_names)):
            for second in range(first + 1, len(team_names)):
                self.league_fixtures.append((team_names[first], team_names[second]))
        for name in team_names:
            self.league_rows.setdefault(name, LeagueRow(name))
        return list(self.league_fixtures)

    def _apply_result(self, row, goals_for, goals_against):
        row.played += 1
        row.goals_for += goals_for
        row.goals_against += goals_against
        if goals_for > goals_against:
            row.won += 1
            row.points += 3
        elif goals_for == goals_against:
            row.drawn += 1
            row.points += 1
        else:
            row.lost += 1

    def record_league_result(self, team_a, team_b, goals_a, goals_b):
        self._apply_result(self.league_rows.setdefault(team_a, LeagueRow(team_a)), goals_a, goals_b)
        self._apply_result(self.league_rows.setdefault(team_b, LeagueRow(team_b)), goals_b, goals_a)

    def league_table(self):
        return sorted(self.league_rows.values(), key=_table_sort_key)

    def league_champion(self):
        table = self.league_table()
        if not table or table[0].played == 0:
            return ""
        return table[0].team

    def create_groups(self, team_names, num_groups):
        self.groups = []
        self.group_rows = {}
        if num_groups <= 0 or len(team_names) != num_groups * 4:
            return []
        for group_index in range(num_groups):
            name = "Group " + chr(ord("A") + group_index)
            members = team_names[group_index * 4:(group_index + 1) * 4]
            self.groups.append((name, list(members)))
            for team in members:
                self.group_rows[(name, team)] = LeagueRow(team)
        return list(self.groups)

    def record_group_result(self, group_name, team_a, team_b, goals_a, goals_b):
        self._apply_result(self.group_rows.setdefault((group_name, team_a), LeagueRow(team_a)), goals_a, goals_b)
        self._apply_result(self.group_rows.setdefault((group_name, team_b), LeagueRow(team_b)), goals_b, goals_a)

    def group_advancers(self, group_name):
        rows = [row for (group, _), row in self.group_rows.items() if group == group_name]
        rows.sort(key=_table_sort_key)
        return [row.team for row in rows[:2]]

    def generate_knockout_round(self, advancing_teams):
        # Pair in order (1v2, 3v4, ...); an odd count leaves the last
        # team unpaired.
        self.knockout_ties = []
        for index in range(0, len(advancing_teams) - 1, 2):
            self.knockout_ties.append({
                "home": advancing_teams[index], "away": advancing_teams[index + 1],
                "home_goals": 0, "away_goals": 0, "two_legged": False,
                "decided": False, "first_leg_home": -1, "first_leg_away": -1,
                "shootout_required": False, "winner": "",
            })
        return list(self.knockout_ties)

    def set_knockout_tie_two_legged(self, tie_index, two_legged):
        if 0 <= tie_index < len(self.knockout_ties):
            self.knockout_ties[tie_index]["two_legged"] = two_legged

    def record_knockout_result(self, tie_index, home_goals, away_goals):
        if not 0 <= tie_index < len(self.knockout_ties):
            return
        tie = self.knockout_ties[tie_index]
        if not tie["two_legged"]:
            tie["home_goals"] = home_goals
            tie["away_goals"] = away_goals
            if home_goals > away_goals:
                tie["winner"] = tie["home"]
                tie["decided"] = True
            elif away_goals > home_goals:
                tie["winner"] = tie["away"]
                tie["decided"] = True
            else:
                tie["shootout_required"] = True
                tie["decided"] = False
            return
        if tie["first_leg_home"] < 0:
            tie["first_leg_home"] = home_goals
            tie["first_leg_away"] = away_goals
            tie["decided"] = False
            return
        tie["home_goals"] = home_goals
        tie["away_goals"] = away_goals
        home_aggregate = tie["first_leg_home"] + home_goals
        away_aggregate = tie["first_leg_away"] + away_goals
        if home_aggregate > away_aggregate:
            tie["winner"] = tie["home"]
            tie["decided"] = True
            return
        if away_aggregate > home_aggregate:
            tie["winner"] = tie["away"]
            tie["decided"] = True
            return
        # Level on aggregate: away goals. The second leg swaps venue,
        # so the away team's away goals are its first-leg goals, and
        # the home team's away goals are its second-leg goals.
        away_team_away_goals = tie["first_leg_away"]
        home_team_away_goals = home_goals
        if away_team_away_goals > home_team_away_goals:
            tie["winner"] = tie["away"]
            tie["decided"] = True
            return
        if home_team_away_goals > away_team_away_goals:
            tie["winner"] = tie["home"]
            tie["decided"] = True
            return
        tie["shootout_required"] = True
        tie["decided"] = False

    def resolve_knockout_shootout(self, tie_index, home_team_wins):
        if not 0 <= tie_index < len(self.knockout_ties):
            return
        tie = self.knockout_ties[tie_index]
        if not tie["shootout_required"] or tie["decided"]:
            return
        tie["winner"] = tie["home"] if home_team_wins else tie["away"]
        tie["shootout_required"] = False
        tie["decided"] = True

    def round_winners(self):
        return [tie["winner"] for tie in self.knockout_ties if tie["decided"] and tie["winner"]]

    def is_tournament_complete(self):
        return bool(self.knockout_ties) and all(tie["decided"] for tie in self.knockout_ties)

    def tournament_winner(self):
        if not self.is_tournament_complete() or len(self.knockout_ties) != 1:
            return ""
        return self.knockout_ties[0]["winner"]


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

    table_structs = [
        (PLAYERS_CSV, "FTeamPlayerRow"),
        (TEAMS_CSV, "FTeamInfoRow"),
        (NATIONAL_TEAMS_CSV, "FNationalTeamRow"),
        (NATIONAL_SQUADS_CSV, "FNationalSquadRow"),
        (CLUBS_CSV, "FClubRow"),
        (LEAGUES_CSV, "FLeagueRow"),
        (COMPETITIONS_CSV, "FCompetitionRow"),
        (LEGENDS_CSV, "FLegendRow"),
    ]
    for csv_path, struct_name in table_structs:
        struct_fields = parse_struct_fields(header_text, struct_name)
        header = csv_header(csv_path)
        check(f"{csv_path.name} header matches {struct_name} field-for-field",
              header == struct_fields,
              f"csv={header} struct={struct_fields}")

    # The players.csv order changed with the expansion: PlayerID is now
    # FIRST and Nation LAST (SquadRole is second-to-last). The old
    # "SquadRole is the last field" assertion is wrong by design and
    # was removed — these checks pin the new order instead.
    player_fields = parse_struct_fields(header_text, "FTeamPlayerRow")
    check("FTeamPlayerRow: PlayerID is the first field",
          player_fields[0] == "PlayerID", f"first={player_fields[0]}")
    check("FTeamPlayerRow: Nation is the last field",
          player_fields[-1] == "Nation", f"last={player_fields[-1]}")
    check("FTeamPlayerRow: SquadRole is second-to-last (before Nation)",
          player_fields[-2] == "SquadRole", f"second-to-last={player_fields[-2]}")
    check("FTeamPlayerRow has exactly 14 fields", len(player_fields) == 14,
          f"got {len(player_fields)}: {player_fields}")


# ---------------------------------------------------------------------------
# 2. Player data validation.
#
# SQUAD-BY-ID-RANGE RULE (read this before touching the checks below):
# 76 of the 534 extra internationals play for top-5-league clubs WITHOUT
# being in that club's 18-man squad (e.g. a 4th-choice goalkeeper), so
# counting TeamName rows does NOT give a club's squad size — Lyon has 22
# rows, Manchester City 21. A club's squad is the rows whose PlayerID
# falls in a squad range (P0001-P0072 fictional, P0101-P0460 EPL,
# P0501-P0860 La Liga, P0901-P1260 Serie A, P1301-P1624 Bundesliga,
# P1701-P2024 Ligue 1). The extra range P2101-P2634 is never a squad row.
# ---------------------------------------------------------------------------
def test_player_data():
    rows = load_csv(PLAYERS_CSV)

    check("2,334 players total", len(rows) == 2334, f"got {len(rows)}")

    ids = [r["PlayerID"] for r in rows]
    check("player IDs are unique (2,334)", len(ids) == len(set(ids)))

    # Accent-folded name uniqueness: ø->o, æ->ae, đ->d, ł->l, ß->ss,
    # þ->th, then NFKD strip combining marks, lowercase. A plain
    # string check missed the real duplicate 'Leo Østigård' twice;
    # the fold catches it (the duplicate has since been fixed in the
    # data, so this now guards against a regression).
    folded = [fold_name(r["PlayerName"]) for r in rows]
    dup_folded = [name for name, count in Counter(folded).items() if count > 1]
    check("player names are unique after accent folding", not dup_folded,
          f"duplicates: {dup_folded[:5]}")
    check("fold_name maps ø->o, æ->ae, đ->d, ł->l, ß->ss, þ->th (both cases)",
          fold_name("Østigård Æsopović Đorđević Łukasz Weiß Þór") ==
          "ostigard aesopovic dordevic lukasz weiss thor",
          f"got {fold_name('Østigård Æsopović Đorđević Łukasz Weiß Þór')}")
    check("fold_name catches the Leo Østigård duplicate (accented == plain)",
          fold_name("Leo Østigård") == fold_name("Leo Ostigard") == "leo ostigard")
    check("fold_name strips accents (é->e, ü->u, ñ->n)",
          fold_name("Jesús Owono Mouriño Müller") == "jesus owono mourino muller")

    # Every ID range is fully packed: row count == range size, no gaps.
    for name, (low, high) in ID_RANGES.items():
        in_range = [r for r in rows if low <= player_id_number(r["PlayerID"]) <= high]
        check(f"ID range {name} P{low:04d}-P{high:04d} is fully packed "
              f"({high - low + 1} rows)", len(in_range) == high - low + 1,
              f"got {len(in_range)}")
    outside = [r["PlayerID"] for r in rows if not in_id_range(r["PlayerID"], ID_RANGES.values())]
    check("no PlayerID falls outside the known ranges", not outside, f"{outside[:5]}")

    rating_cols = ["Pace", "Shooting", "Passing", "Dribbling", "Defending", "Goalkeeping"]
    bad_ratings = [(r["PlayerName"], c, r[c]) for r in rows for c in rating_cols
                   if not (1 <= int(r[c]) <= 99)]
    check("all ratings are 1-99 on all 2,334 players", not bad_ratings,
          f"bad={bad_ratings[:3]}" if bad_ratings else "2,334 rows x 6 ratings")
    bad_positions = {r["Position"] for r in rows} - {"GK", "DF", "MF", "FW"}
    check("every Position is GK / DF / MF / FW", not bad_positions, f"{bad_positions}")
    bad_feet = {r["PreferredFoot"] for r in rows} - {"Left", "Right"}
    check("every PreferredFoot is Left / Right", not bad_feet, f"{bad_feet}")
    bad_roles = {r["SquadRole"] for r in rows} - {"Starter", "Substitute"}
    check("every SquadRole is Starter / Substitute", not bad_roles, f"{bad_roles}")
    check("every player has a non-empty Nation code",
          all(r["Nation"] for r in rows))

    def squad_rows(team_name):
        """A club's 18-man squad: rows with that TeamName AND a
        PlayerID in a squad range (see the rule above)."""
        return [r for r in rows if r["TeamName"] == team_name
                and in_id_range(r["PlayerID"], SQUAD_ID_RANGES)]

    clubs = load_csv(CLUBS_CSV)
    squad_club_names = [c["ClubName"] for c in clubs if c["HasSquad"] == "Yes"]
    fictional = load_csv(TEAMS_CSV)
    fictional_names = [t["TeamName"] for t in fictional]
    check("96 clubs have HasSquad=Yes", len(squad_club_names) == 96,
          f"got {len(squad_club_names)}")
    check("4 fictional teams", len(fictional_names) == 4, f"{fictional_names}")

    for team in squad_club_names + fictional_names:
        team_rows = squad_rows(team)
        check(f"{team}: exactly 18 squad players (by ID range)",
              len(team_rows) == 18, f"got {len(team_rows)}")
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

    # Real squads all start in a 4-4-2 shape (1 GK, 4 DF, 4 MF, 2 FW).
    for team in squad_club_names:
        starters = [r for r in squad_rows(team) if r["SquadRole"] == "Starter"]
        check(f"{team}: starters are 1 GK / 4 DF / 4 MF / 2 FW (4-4-2)",
              Counter(r["Position"] for r in starters) == {"GK": 1, "DF": 4, "MF": 4, "FW": 2},
              f"{Counter(r['Position'] for r in starters)}")

    # Fictional squads start in their team's formation from teams.csv.
    formation_counts = {"4-4-2": {"GK": 1, "DF": 4, "MF": 4, "FW": 2},
                        "4-3-3": {"GK": 1, "DF": 4, "MF": 3, "FW": 3},
                        "3-5-2": {"GK": 1, "DF": 3, "MF": 5, "FW": 2}}
    for team_row in fictional:
        team = team_row["TeamName"]
        starters = [r for r in squad_rows(team) if r["SquadRole"] == "Starter"]
        need = formation_counts[team_row["Formation"]]
        check(f"{team}: starters match its {team_row['Formation']} formation ({need})",
              Counter(r["Position"] for r in starters) == need,
              f"{Counter(r['Position'] for r in starters)}")

    # Sub ratings sit slightly below the starters in their key skill.
    # Fictional squads only: 35 real-club position groups break this
    # (e.g. a substitute rated above a starter), so it is not asserted
    # for the real squads.
    for team in fictional_names:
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

    # Extra internationals: 534 rows in P2101-P2634, and 76 of them
    # play for a top-5 club without being in its 18-man squad.
    extras = [r for r in rows if 2101 <= player_id_number(r["PlayerID"]) <= 2634]
    check("534 extra internationals (P2101-P2634)", len(extras) == 534,
          f"got {len(extras)}")
    extra_at_squad_clubs = [r for r in extras if r["TeamName"] in squad_club_names]
    check("76 extra internationals play for a top-5 club outside its squad",
          len(extra_at_squad_clubs) == 76, f"got {len(extra_at_squad_clubs)}")
    check("no extra international has a PlayerID in a squad range",
          all(not in_id_range(r["PlayerID"], SQUAD_ID_RANGES) for r in extras))

# ---------------------------------------------------------------------------
# 3. National teams and national squads.
# ---------------------------------------------------------------------------
def test_national_teams_and_squads():
    teams = load_csv(NATIONAL_TEAMS_CSV)
    check("211 national teams", len(teams) == 211, f"got {len(teams)}")
    codes = [t["TeamCode"] for t in teams]
    check("national team codes are unique", len(codes) == len(set(codes)))
    bad_confeds = {t["Confederation"] for t in teams} - CONFEDERATIONS
    check("every confederation is AFC / CAF / CONCACAF / CONMEBOL / OFC / UEFA",
          not bad_confeds, f"{bad_confeds}")
    check("confederation counts are UEFA 55, CAF 54, AFC 46, CONCACAF 35, OFC 11, CONMEBOL 10",
          Counter(t["Confederation"] for t in teams) ==
          {"UEFA": 55, "CAF": 54, "AFC": 46, "CONCACAF": 35, "OFC": 11, "CONMEBOL": 10},
          f"{dict(Counter(t['Confederation'] for t in teams))}")
    check("every national team has a non-empty name",
          all(t["TeamName"] for t in teams))
    check("Nepal (NEP) is among the 211 national teams", "NEP" in codes)

    squads = load_csv(NATIONAL_SQUADS_CSV)
    check("900 national-squad rows (50 teams x 18)", len(squads) == 900,
          f"got {len(squads)}")
    squad_codes = sorted({r["TeamCode"] for r in squads})
    check("50 national teams have squads", len(squad_codes) == 50,
          f"got {len(squad_codes)}")
    check("every squad TeamCode is a national team",
          set(squad_codes) <= set(codes),
          f"unknown: {sorted(set(squad_codes) - set(codes))}")
    check("Nepal (NEP) has no 18-man squad — the squads cover the top 50 only",
          "NEP" not in squad_codes)

    players = load_csv(PLAYERS_CSV)
    by_id = {r["PlayerID"]: r for r in players}
    squad_player_ids = [r["PlayerID"] for r in squads]
    check("every squad PlayerID resolves to exactly one players.csv row",
          all(pid in by_id for pid in squad_player_ids)
          and len(squad_player_ids) == len(set(squad_player_ids)),
          f"unresolved: {[pid for pid in squad_player_ids if pid not in by_id][:3]}")
    pid_teams = defaultdict(set)
    for r in squads:
        pid_teams[r["PlayerID"]].add(r["TeamCode"])
    double_nationals = {pid: team for pid, team in pid_teams.items() if len(team) > 1}
    check("no PlayerID is used for two national teams", not double_nationals,
          f"{dict(list(double_nationals.items())[:3])}")
    mismatched_nation = [r for r in squads if by_id[r["PlayerID"]]["Nation"] != r["TeamCode"]]
    check("every squad player's Nation matches the squad's TeamCode",
          not mismatched_nation, f"{mismatched_nation[:3]}")

    for code in squad_codes:
        team_rows = [r for r in squads if r["TeamCode"] == code]
        check(f"{code}: squad is 18 players", len(team_rows) == 18,
              f"got {len(team_rows)}")
        starters = [r for r in team_rows if r["SquadRole"] == "Starter"]
        subs = [r for r in team_rows if r["SquadRole"] == "Substitute"]
        check(f"{code}: 11 starters + 7 substitutes",
              len(starters) == 11 and len(subs) == 7,
              f"{len(starters)} starters, {len(subs)} subs")
        check(f"{code}: starters are 1 GK / 4 DF / 4 MF / 2 FW (4-4-2)",
              Counter(r["Position"] for r in starters) == {"GK": 1, "DF": 4, "MF": 4, "FW": 2},
              f"{Counter(r['Position'] for r in starters)}")
        check(f"{code}: bench is 1 GK / 2 DF / 2 MF / 2 FW",
              Counter(r["Position"] for r in subs) == {"GK": 1, "DF": 2, "MF": 2, "FW": 2},
              f"{Counter(r['Position'] for r in subs)}")
        shirts = [int(r["ShirtNumber"]) for r in team_rows]
        check(f"{code}: shirts are unique, 1-18",
              sorted(shirts) == list(range(1, 19)), f"{sorted(shirts)}")
        check(f"{code}: starter GK wears shirt 1, substitute GK wears shirt 12",
              [int(r["ShirtNumber"]) for r in starters if r["Position"] == "GK"] == [1]
              and [int(r["ShirtNumber"]) for r in subs if r["Position"] == "GK"] == [12])


# ---------------------------------------------------------------------------
# 4. Clubs and leagues.
# ---------------------------------------------------------------------------
def test_clubs_and_leagues():
    leagues = load_csv(LEAGUES_CSV)
    check("20 leagues", len(leagues) == 20, f"got {len(leagues)}")
    check("league names are unique",
          len({l["LeagueName"] for l in leagues}) == len(leagues))
    check("every league is tier 1 (top flight only in this version)",
          all(int(l["Tier"]) == 1 for l in leagues))
    # The FLeagueRow comment in TeamData.h describes PromotionRelegation
    # as a description ("3 up / 3 down", "No relegation", ...), matching
    # the CSV. Do not "fix" the CSV to Yes/No values.
    check("PromotionRelegation is a non-empty description, not blank",
          all(l["PromotionRelegation"] for l in leagues))
    check("PromotionRelegation values are the known descriptions",
          {l["PromotionRelegation"] for l in leagues} <=
          {"3 up / 3 down", "2 up / 2 down + 1 playoff",
           "1 up / 1 down + 1 playoff", "1 up / 1 down + playoffs",
           "2 up / 2 down", "4 up / 4 down", "No relegation"},
          f"{sorted({l['PromotionRelegation'] for l in leagues})}")
    check("4 leagues have no relegation (MLS, Liga MX, ISL, A-League)",
          sum(1 for l in leagues if l["PromotionRelegation"] == "No relegation") == 4)

    clubs = load_csv(CLUBS_CSV)
    check("366 clubs", len(clubs) == 366, f"got {len(clubs)}")
    check("club names are unique",
          len({c["ClubName"] for c in clubs}) == len(clubs))
    check("every club's LeagueName is one of the 20 leagues",
          {c["LeagueName"] for c in clubs} <= {l["LeagueName"] for l in leagues})
    check("HasSquad is Yes / No only",
          {c["HasSquad"] for c in clubs} <= {"Yes", "No"})
    has_squad = sum(1 for c in clubs if c["HasSquad"] == "Yes")
    check("96 clubs have squads, 270 are names only (366 - 96)",
          has_squad == 96 and len(clubs) - has_squad == 270,
          f"{has_squad} with squads, {len(clubs) - has_squad} without")

    # Per-league club counts in clubs.csv match leagues.csv NumClubs,
    # and the NumClubs column sums to the clubs.csv row count.
    total_num_clubs = 0
    for league in leagues:
        actual = sum(1 for c in clubs if c["LeagueName"] == league["LeagueName"])
        total_num_clubs += int(league["NumClubs"])
        check(f"{league['LeagueName']}: clubs.csv count matches NumClubs "
              f"({league['NumClubs']})", actual == int(league["NumClubs"]),
              f"got {actual}")
    check("leagues.csv NumClubs sums to 366 (the clubs.csv row count)",
          total_num_clubs == len(clubs), f"sum={total_num_clubs}")

    # Only the five top-5 leagues have full squads — and every club in
    # them does (20 + 20 + 20 + 18 + 18 = 96). Bundesliga and Ligue 1
    # have 18 clubs, not 20, so there are 96 full squads, not 100.
    top5 = {"England Premier League": 20, "Spain La Liga": 20,
            "Italy Serie A": 20, "Germany Bundesliga": 18, "France Ligue 1": 18}
    for league_name, expected in top5.items():
        actual = sum(1 for c in clubs
                     if c["LeagueName"] == league_name and c["HasSquad"] == "Yes")
        check(f"{league_name}: all {expected} clubs have squads",
              actual == expected, f"got {actual}")
    other_squads = sum(1 for c in clubs
                       if c["LeagueName"] not in top5 and c["HasSquad"] == "Yes")
    check("no club outside the top 5 leagues has a squad", other_squads == 0,
          f"got {other_squads}")


# ---------------------------------------------------------------------------
# 5. Competitions.
# ---------------------------------------------------------------------------
def test_competitions():
    competitions = load_csv(COMPETITIONS_CSV)
    check("52 competitions", len(competitions) == 52, f"got {len(competitions)}")
    names = [c["CompetitionName"] for c in competitions]
    check("competition names are unique", len(names) == len(set(names)))
    bad_formats = {c["Format"] for c in competitions} - COMPETITION_FORMATS
    check("every Format is a known format", not bad_formats, f"{bad_formats}")
    bad_scopes = {c["Scope"] for c in competitions} - COMPETITION_SCOPES
    check("every Scope is Domestic League / Domestic Cup / Continental / World",
          not bad_scopes, f"{bad_scopes}")
    bad_freq = {c["Frequency"] for c in competitions} - COMPETITION_FREQUENCIES
    check("every Frequency is Annual / Every 4 years / Every 2 years",
          not bad_freq, f"{bad_freq}")
    check("every competition has NumTeams > 0",
          all(int(c["NumTeams"]) > 0 for c in competitions))

    by_name = {c["CompetitionName"]: c for c in competitions}
    for name, expected_format in NAMED_TOURNAMENTS.items():
        check(f"named tournament present: {name}", name in by_name)
        if name in by_name:
            check(f"{name}: format is {expected_format}",
                  by_name[name]["Format"] == expected_format,
                  f"got {by_name[name]['Format']}")

    # The 20 league competitions mirror leagues.csv exactly.
    leagues = load_csv(LEAGUES_CSV)
    league_rows = [c for c in competitions if c["Scope"] == "Domestic League"]
    check("20 domestic-league competitions", len(league_rows) == 20,
          f"got {len(league_rows)}")
    for league in leagues:
        row = by_name.get(league["LeagueName"])
        check(f"league competition present: {league['LeagueName']}", row is not None)
        if row:
            check(f"{league['LeagueName']}: Format is League, "
                  f"NumTeams matches leagues.csv ({league['NumClubs']})",
                  row["Format"] == "League"
                  and int(row["NumTeams"]) == int(league["NumClubs"]),
                  f"format={row['Format']} num_teams={row['NumTeams']}")

    cup_rows = [c for c in competitions if c["Scope"] == "Domestic Cup"]
    check("20 domestic-cup competitions, all Knockout format",
          len(cup_rows) == 20 and all(c["Format"] == "Knockout" for c in cup_rows),
          f"got {len(cup_rows)}")
    world_rows = [c for c in competitions if c["Scope"] == "World"]
    check("2 world competitions (World Cup, Club World Cup)",
          len(world_rows) == 2, f"{[c['CompetitionName'] for c in world_rows]}")


# ---------------------------------------------------------------------------
# 6. Legends.
# ---------------------------------------------------------------------------
def test_legends():
    legends = load_csv(LEGENDS_CSV)
    check("62 legends", len(legends) == 62, f"got {len(legends)}")
    check("LegendIDs are sequential L001-L062",
          [r["LegendID"] for r in legends] == [f"L{i:03d}" for i in range(1, 63)],
          f"first={legends[0]['LegendID']} last={legends[-1]['LegendID']}")
    check("at least 50 legends", len(legends) >= 50)
    names = [r["PlayerName"] for r in legends]
    check("legend names are distinct", len(names) == len(set(names)))
    folded = [fold_name(n) for n in names]
    check("legend names are distinct after accent folding",
          len(folded) == len(set(folded)))
    bad_positions = {r["Position"] for r in legends} - {"GK", "DF", "MF", "FW"}
    check("every legend Position is GK / DF / MF / FW", not bad_positions,
          f"{bad_positions}")
    check("every legend has a Nation, EraYears, MainClubs and Note",
          all(r["Nation"] and r["EraYears"] and r["MainClubs"] and r["Note"]
              for r in legends))
    era_bad = [r for r in legends
               if not re.match(r"^\d{4}–(\d{4}|present)$", r["EraYears"])]
    check("every EraYears is YYYY–YYYY or YYYY–present", not era_bad,
          f"{era_bad[:3]}")
    check("Legends XI has a goalkeeper, defenders, midfielders and forwards",
          Counter(r["Position"] for r in legends)["GK"] >= 1
          and Counter(r["Position"] for r in legends)["DF"] >= 1
          and Counter(r["Position"] for r in legends)["MF"] >= 1
          and Counter(r["Position"] for r in legends)["FW"] >= 1,
          f"{dict(Counter(r['Position'] for r in legends))}")

# ---------------------------------------------------------------------------
# 7. VAR decision matrix (mirrors VARReview.cpp ResolveReview exactly).
#    Each check cites the C++ rule it mirrors.
# ---------------------------------------------------------------------------
def test_var_decisions():
    # Goal: offside || handball disallows (VARReview.cpp: Goal case).
    goal_cases = [
        # (offside, foul, handball, wrong_player, expected, why)
        (False, False, False, False, "GoalStands", "clean goal stands"),
        (True, False, False, False, "GoalDisallowed", "offside in the build-up disallows"),
        (False, False, True, False, "GoalDisallowed", "handball in the build-up disallows"),
        (True, False, True, False, "GoalDisallowed", "offside and handball disallow"),
        (False, True, False, False, "GoalStands", "a foul alone does NOT disallow a goal"),
        (False, False, False, True, "GoalStands", "wrong player is irrelevant to a goal"),
        (True, True, True, True, "GoalDisallowed", "all evidence flags set disallows"),
    ]
    for offside, foul, handball, wrong, expected, why in goal_cases:
        got = var_decision("Goal", offside, foul, handball, wrong)
        check(f"VAR Goal {why}: {expected}",
              got == expected,
              f"VARReview.cpp Goal: (offside || handball) ? Disallowed : Stands — got {got}")

    # PenaltyDecision: foul awards (VARReview.cpp: PenaltyDecision case).
    penalty_cases = [
        (False, True, False, False, "PenaltyAwarded", "foul awards the penalty"),
        (False, False, False, False, "PenaltyNotAwarded", "no foul, no penalty"),
        (True, False, False, False, "PenaltyNotAwarded", "offside alone does not award a penalty"),
        (False, False, True, False, "PenaltyNotAwarded", "handball alone does not award a penalty"),
        (True, True, True, True, "PenaltyAwarded", "foul among other flags still awards"),
    ]
    for offside, foul, handball, wrong, expected, why in penalty_cases:
        got = var_decision("PenaltyDecision", offside, foul, handball, wrong)
        check(f"VAR PenaltyDecision {why}: {expected}",
              got == expected,
              f"VARReview.cpp PenaltyDecision: foul ? Awarded : NotAwarded — got {got}")

    # RedCardOffence and MistakenIdentity: wrong player overturns
    # (VARReview.cpp: both cases share the wrong-player rule).
    for incident in ("RedCardOffence", "MistakenIdentity"):
        card_cases = [
            (False, False, False, True, "CardOverturned", "card shown to the wrong player is overturned"),
            (False, False, False, False, "CardUpheld", "no wrong-player evidence, card stands"),
            (True, False, False, False, "CardUpheld", "offside alone does not overturn a card"),
            (False, True, False, False, "CardUpheld", "foul alone does not overturn a card"),
        ]
        for offside, foul, handball, wrong, expected, why in card_cases:
            got = var_decision(incident, offside, foul, handball, wrong)
            check(f"VAR {incident} {why}: {expected}",
                  got == expected,
                  f"VARReview.cpp {incident}: wrongPlayer ? Overturned : Upheld — got {got}")

    check("VAR unknown incident type -> NoDecision",
          var_decision("Corner", True, True, True, True) == "NoDecision",
          "VARReview.cpp default case")

    # State machine: BeginReview / TickReview / ResetReview.
    review = VARReview()
    check("VAR starts Idle with NoDecision",
          review.state == "Idle" and review.decision == "NoDecision")
    check("VAR BeginReview starts a 4 s review",
          review.begin("Goal", True, False, False, False)
          and review.state == "Reviewing"
          and review.remaining == VAR_REVIEW_DURATION_SECONDS)
    check("VAR BeginReview refuses while a review is running",
          not review.begin("Goal", False, False, False, False))
    review.tick(2.0)
    check("VAR TickReview 2 s: 2 s remain, still Reviewing",
          review.remaining == 2.0 and review.state == "Reviewing")
    review.tick(1.5)
    check("VAR TickReview 1.5 s more: 0.5 s remain, still Reviewing",
          review.remaining == 0.5 and review.state == "Reviewing")
    review.tick(0.5)
    check("VAR TickReview to zero: Resolved, GoalDisallowed (offside)",
          review.state == "Resolved" and review.decision == "GoalDisallowed"
          and review.remaining == 0.0)
    check("VAR TickReview does nothing once Resolved",
          review.tick(5.0) is None and review.state == "Resolved")
    check("VAR a resolved review leaves the system ready for the next incident",
          review.begin("PenaltyDecision", False, True, False, False)
          and review.state == "Reviewing")
    review.tick(4.0)
    check("VAR second review resolves to PenaltyAwarded (foul)",
          review.state == "Resolved" and review.decision == "PenaltyAwarded")
    review.reset()
    check("VAR ResetReview returns to Idle with NoDecision and 0 s",
          review.state == "Idle" and review.decision == "NoDecision"
          and review.remaining == 0.0)
    check("VAR TickReview does nothing while Idle",
          review.tick(1.0) is None and review.state == "Idle")


# ---------------------------------------------------------------------------
# 8. Goal-line maths (mirrors BallActor.cpp exactly).
#    Goal line at X = +/-5250 cm; ball radius 22 cm (collision sphere).
# ---------------------------------------------------------------------------
def test_goal_line():
    line = GOAL_X_CM
    radius = BALL_RADIUS_CM
    check("goal line X (+-5250) is half the pitch length (10500)",
          GOAL_X_CM * 2 == PITCH_LENGTH_CM)
    check("ball radius is 22 cm (collision sphere), fallback 11 cm",
          BALL_RADIUS_CM == 22.0 and BALL_RADIUS_FALLBACK_CM == 11.0)

    # Attacking +X (home attacking the +X goal).
    plus_cases = [
        # (ball_x, expected, why)
        (line + 100, "GoalConfirmed", "clearly over: centre 100 cm past the line"),
        (line - 100, "NoGoal", "clearly not: centre 100 cm short of the line"),
        (line, "CheckRequired", "centre exactly on the line is NOT a goal"),
        (line - radius, "CheckRequired", "centre exactly one radius short: short == radius is not > radius"),
        (line + radius, "GoalConfirmed", "centre exactly one radius past: at least one radius means the whole ball is over"),
        (line + radius + 0.5, "GoalConfirmed", "centre half a cm past one radius is a goal"),
        (line - radius - 0.5, "NoGoal", "centre half a cm more than one radius short is no goal"),
        (line - radius + 0.5, "CheckRequired", "centre half a cm inside one radius short needs a check"),
        (line + radius - 0.5, "CheckRequired", "centre half a cm inside one radius past needs a check"),
    ]
    for ball_x, expected, why in plus_cases:
        got = check_goal_line(ball_x, line, radius, True)
        check(f"goal-line +X {why}: {expected}",
              got == expected,
              f"BallActor.cpp CheckGoalLine at X={ball_x} — got {got}")

    # Attacking -X (the other goal): the same cases mirrored.
    minus_cases = [
        (-(line + 100), "GoalConfirmed", "clearly over: centre 100 cm past the line"),
        (-(line - 100), "NoGoal", "clearly not: centre 100 cm short of the line"),
        (-line, "CheckRequired", "centre exactly on the line is NOT a goal"),
        (-(line - radius), "CheckRequired", "centre exactly one radius short"),
        (-(line + radius), "GoalConfirmed", "centre exactly one radius past"),
        (-(line + radius + 0.5), "GoalConfirmed", "centre half a cm past one radius is a goal"),
        (-(line - radius - 0.5), "NoGoal", "centre half a cm more than one radius short is no goal"),
    ]
    for ball_x, expected, why in minus_cases:
        got = check_goal_line(ball_x, -line, radius, False)
        check(f"goal-line -X {why}: {expected}",
              got == expected,
              f"BallActor.cpp CheckGoalLine at X={ball_x} — got {got}")

    # The 11 cm fallback radius (GetBallRadiusCm with no collision
    # component) uses the same rule, just a smaller radius.
    fallback = BALL_RADIUS_FALLBACK_CM
    check("goal-line fallback radius: centre exactly 11 cm past is GoalConfirmed",
          check_goal_line(line + fallback, line, fallback, True) == "GoalConfirmed")
    check("goal-line fallback radius: centre 11.5 cm past is GoalConfirmed",
          check_goal_line(line + fallback + 0.5, line, fallback, True) == "GoalConfirmed")
    check("goal-line fallback radius: centre exactly 11 cm short is CheckRequired",
          check_goal_line(line - fallback, line, fallback, True) == "CheckRequired")
    check("goal-line fallback radius: centre 11.5 cm short is NoGoal",
          check_goal_line(line - fallback - 0.5, line, fallback, True) == "NoGoal")


# ---------------------------------------------------------------------------
# 9. Competition engine (mirrors CompetitionManager.cpp exactly).
# ---------------------------------------------------------------------------
def test_competitions_engine():
    manager = CompetitionManager()

    # Round-robin fixture generation: every pair once, home first-listed.
    fixtures = manager.generate_round_robin_fixtures(["A", "B", "C", "D"])
    check("round-robin 4 teams -> 6 fixtures",
          len(fixtures) == 6, f"got {len(fixtures)}")
    check("round-robin 4 teams: every pair once, home is earlier-listed",
          fixtures == [("A", "B"), ("A", "C"), ("A", "D"),
                       ("B", "C"), ("B", "D"), ("C", "D")],
          f"got {fixtures}")
    check("round-robin seeds one league-table row per team",
          len(manager.league_rows) == 4)
    check("round-robin 20 teams -> 190 fixtures (20*19/2)",
          len(CompetitionManager().generate_round_robin_fixtures(
              [f"T{i}" for i in range(20)])) == 190)
    check("round-robin 2 teams -> 1 fixture",
          CompetitionManager().generate_round_robin_fixtures(["A", "B"]) == [("A", "B")])

    # League table ordering: points, then goal difference, then goals
    # for, then team name (A-Z). Each tiebreak gets its own scenario.
    manager = CompetitionManager()
    manager.generate_round_robin_fixtures(["Alpha", "Bravo", "Charlie"])
    manager.record_league_result("Alpha", "Bravo", 1, 0)
    manager.record_league_result("Bravo", "Charlie", 2, 0)
    manager.record_league_result("Charlie", "Alpha", 1, 0)
    table = [row.team for row in manager.league_table()]
    check("league table: equal points, goal difference decides (Bravo +1, Alpha 0, Charlie -1)",
          table == ["Bravo", "Alpha", "Charlie"], f"got {table}")

    manager = CompetitionManager()
    manager.generate_round_robin_fixtures(["Alpha", "Bravo", "Charlie", "Delta"])
    manager.record_league_result("Alpha", "Bravo", 2, 0)
    manager.record_league_result("Alpha", "Charlie", 1, 0)
    manager.record_league_result("Alpha", "Delta", 0, 1)
    manager.record_league_result("Bravo", "Charlie", 3, 0)
    manager.record_league_result("Bravo", "Delta", 1, 0)
    manager.record_league_result("Charlie", "Delta", 0, 0)
    # Alpha: 6 pts, GD +2 (3-1), GF 3. Bravo: 6 pts, GD +2 (4-2), GF 4.
    table = [(row.team, row.points, row.goal_difference, row.goals_for)
             for row in manager.league_table()]
    check("league table: equal points and GD, goals for decides (Bravo 4 > Alpha 3)",
          table[0][0] == "Bravo" and table[1][0] == "Alpha", f"got {table}")

    manager = CompetitionManager()
    manager.generate_round_robin_fixtures(["Zulu", "Alpha", "Mike"])
    manager.record_league_result("Zulu", "Alpha", 0, 0)
    manager.record_league_result("Zulu", "Mike", 0, 0)
    manager.record_league_result("Alpha", "Mike", 0, 0)
    table = [row.team for row in manager.league_table()]
    check("league table: everything equal, team name A-Z decides",
          table == ["Alpha", "Mike", "Zulu"], f"got {table}")

    # Points and W/D/L accounting.
    manager = CompetitionManager()
    manager.generate_round_robin_fixtures(["A", "B"])
    manager.record_league_result("A", "B", 2, 2)
    row_a, row_b = manager.league_table()
    check("league result: a draw is 1 point each, W/D/L counted",
          row_a.points == 1 and row_b.points == 1
          and row_a.drawn == 1 and row_b.drawn == 1
          and row_a.played == 1 and row_b.played == 1,
          f"A={row_a.points}pts B={row_b.points}pts")
    manager.record_league_result("A", "B", 3, 1)
    row_a = [r for r in manager.league_table() if r.team == "A"][0]
    check("league result: a win is 3 points (A now 4 pts, 1W 1D)",
          row_a.points == 4 and row_a.won == 1 and row_a.drawn == 1
          and row_a.goals_for == 5 and row_a.goals_against == 3)

    # Champion: empty before any game, top row after.
    manager = CompetitionManager()
    manager.generate_round_robin_fixtures(["A", "B", "C"])
    check("league champion is empty when no games have been played",
          manager.league_champion() == "")
    check("league champion is empty with no teams at all",
          CompetitionManager().league_champion() == "")
    manager.record_league_result("A", "B", 1, 0)
    manager.record_league_result("A", "C", 1, 0)
    manager.record_league_result("B", "C", 0, 0)
    check("league champion is the top row (A, 6 pts)",
          manager.league_champion() == "A")

    # Group stage: groups of 4, named Group A, B, ...; wrong counts fail.
    manager = CompetitionManager()
    groups = manager.create_groups(
        ["A", "B", "C", "D", "E", "F", "G", "H"], 2)
    check("groups: 8 teams -> 2 groups of 4, named Group A / Group B",
          groups == [("Group A", ["A", "B", "C", "D"]),
                     ("Group B", ["E", "F", "G", "H"])],
          f"got {groups}")
    check("groups: a team count that does not divide into 4s makes no groups",
          CompetitionManager().create_groups(["A", "B", "C", "D", "E", "F", "G"], 2) == [])
    check("groups: NumGroups <= 0 makes no groups",
          CompetitionManager().create_groups(["A", "B", "C", "D"], 0) == [])
    check("groups: 32 teams -> 8 groups (World Cup size)",
          len(CompetitionManager().create_groups([f"T{i}" for i in range(32)], 8)) == 8)

    # Group advancers: top 2 of 4, same ordering as the league table.
    manager = CompetitionManager()
    manager.create_groups(["A", "B", "C", "D"], 1)
    manager.record_group_result("Group A", "A", "B", 2, 0)
    manager.record_group_result("Group A", "A", "C", 2, 0)
    manager.record_group_result("Group A", "A", "D", 0, 0)
    manager.record_group_result("Group A", "B", "C", 1, 0)
    manager.record_group_result("Group A", "B", "D", 0, 0)
    manager.record_group_result("Group A", "C", "D", 3, 1)
    # A 7 pts, B 4 pts, C 3 pts, D 2 pts.
    check("group advancers are the top 2 (A, B)",
          manager.group_advancers("Group A") == ["A", "B"],
          f"got {manager.group_advancers('Group A')}")
    check("group advancers of an unknown group is empty",
          manager.group_advancers("Group Z") == [])
    fresh = CompetitionManager()
    fresh.create_groups(["D", "C", "B", "A"], 1)
    check("group advancers of a group with no results are the top 2 by name (A, B)",
          fresh.group_advancers("Group A") == ["A", "B"],
          f"got {fresh.group_advancers('Group A')}")

    # Knockout rounds: pairing, single-leg decisions, shootouts.
    manager = CompetitionManager()
    ties = manager.generate_knockout_round(["A", "B", "C", "D"])
    check("knockout round: 4 teams pair in order (A-B, C-D)",
          [(t["home"], t["away"]) for t in ties] == [("A", "B"), ("C", "D")])
    check("knockout round: an odd count leaves the last team unpaired",
          len(CompetitionManager().generate_knockout_round(["A", "B", "C"])) == 1)
    check("knockout round: no ties yet means the tournament is not complete",
          not manager.is_tournament_complete())
    check("knockout round: tournament winner is empty before the final",
          manager.tournament_winner() == "")

    manager.record_knockout_result(0, 2, 1)
    check("knockout single leg: home win decides the tie at once",
          manager.knockout_ties[0]["decided"]
          and manager.knockout_ties[0]["winner"] == "A")
    manager.record_knockout_result(1, 0, 0)
    check("knockout single leg: a draw needs a shootout, tie stays undecided",
          manager.knockout_ties[1]["shootout_required"]
          and not manager.knockout_ties[1]["decided"]
          and manager.knockout_ties[1]["winner"] == "")
    check("knockout: tournament is not complete while a tie is undecided",
          not manager.is_tournament_complete())
    check("knockout: resolving a shootout that is not required has no effect",
          manager.resolve_knockout_shootout(0, False) is None
          and manager.knockout_ties[0]["winner"] == "A")
    manager.resolve_knockout_shootout(1, False)
    check("knockout: shootout decides the tie (away team wins)",
          manager.knockout_ties[1]["decided"]
          and manager.knockout_ties[1]["winner"] == "D"
          and not manager.knockout_ties[1]["shootout_required"])
    check("knockout: winners come back in tie order (A, D)",
          manager.round_winners() == ["A", "D"])
    check("knockout: tournament is complete when every tie is decided",
          manager.is_tournament_complete())
    check("knockout: tournament winner is empty for a 2-tie round (not a final)",
          manager.tournament_winner() == "")

    # Two-legged ties: aggregate, then away goals, then shootout.
    manager = CompetitionManager()
    manager.generate_knockout_round(["A", "B"])
    manager.set_knockout_tie_two_legged(0, True)
    manager.record_knockout_result(0, 1, 1)
    check("two-legged tie: first leg stores the scores, nothing decided",
          manager.knockout_ties[0]["first_leg_home"] == 1
          and manager.knockout_ties[0]["first_leg_away"] == 1
          and not manager.knockout_ties[0]["decided"])
    manager.record_knockout_result(0, 2, 0)
    check("two-legged tie: aggregate 3-1 decides it for the home team",
          manager.knockout_ties[0]["decided"]
          and manager.knockout_ties[0]["winner"] == "A")

    manager = CompetitionManager()
    manager.generate_knockout_round(["A", "B"])
    manager.set_knockout_tie_two_legged(0, True)
    manager.record_knockout_result(0, 1, 1)   # leg 1: A 1-1 B
    manager.record_knockout_result(0, 0, 0)   # leg 2: A 0-0 B, aggregate 1-1
    check("two-legged tie: level on aggregate, away goals decide it (B scored away in leg 1)",
          manager.knockout_ties[0]["decided"]
          and manager.knockout_ties[0]["winner"] == "B")

    manager = CompetitionManager()
    manager.generate_knockout_round(["A", "B"])
    manager.set_knockout_tie_two_legged(0, True)
    manager.record_knockout_result(0, 0, 1)   # leg 1: A 0-1 B
    manager.record_knockout_result(0, 2, 1)   # leg 2: A 2-1 B, aggregate 2-2
    check("two-legged tie: level on aggregate, home team's second-leg goals are its away goals (A 2 > B 1)",
          manager.knockout_ties[0]["decided"]
          and manager.knockout_ties[0]["winner"] == "A")

    manager = CompetitionManager()
    manager.generate_knockout_round(["A", "B"])
    manager.set_knockout_tie_two_legged(0, True)
    manager.record_knockout_result(0, 1, 1)
    manager.record_knockout_result(0, 1, 1)
    check("two-legged tie: level on aggregate AND away goals needs a shootout",
          manager.knockout_ties[0]["shootout_required"]
          and not manager.knockout_ties[0]["decided"])
    manager.resolve_knockout_shootout(0, True)
    check("two-legged tie: shootout decides it (home team wins)",
          manager.knockout_ties[0]["decided"]
          and manager.knockout_ties[0]["winner"] == "A")

    # Full tournament: 8 teams, 2 groups, semi-finals, final, winner.
    manager = CompetitionManager()
    manager.create_groups(["A", "B", "C", "D", "E", "F", "G", "H"], 2)
    for group, members in (("Group A", ["A", "B", "C", "D"]),
                           ("Group B", ["E", "F", "G", "H"])):
        for i in range(4):
            for j in range(i + 1, 4):
                # Earlier-listed team always wins 1-0: group order is
                # decided by the table, not by insertion order alone.
                manager.record_group_result(group, members[i], members[j], 1, 0)
    advancers = manager.group_advancers("Group A") + manager.group_advancers("Group B")
    check("full tournament: group advancers are A, B, E, F",
          advancers == ["A", "B", "E", "F"], f"got {advancers}")
    manager.generate_knockout_round(advancers)
    manager.record_knockout_result(0, 2, 0)   # A beats B
    manager.record_knockout_result(1, 1, 2)   # F beats E
    check("full tournament: semi-final winners are A and F",
          manager.round_winners() == ["A", "F"])
    manager.generate_knockout_round(manager.round_winners())
    manager.record_knockout_result(0, 1, 1)   # final drawn
    check("full tournament: a drawn final needs a shootout",
          manager.knockout_ties[0]["shootout_required"])
    manager.resolve_knockout_shootout(0, True)
    check("full tournament: complete, winner is A",
          manager.is_tournament_complete()
          and manager.tournament_winner() == "A")

    # Reset clears everything.
    manager.reset()
    check("competition reset clears fixtures, tables, groups and ties",
          not manager.league_fixtures and not manager.league_rows
          and not manager.groups and not manager.knockout_ties
          and not manager.is_tournament_complete())

# ---------------------------------------------------------------------------
# 10. Formation slots on a 105x68 m pitch.
# ---------------------------------------------------------------------------
def test_formations():
    team_rows = load_csv(TEAMS_CSV)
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
# 11. Stamina math.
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
# 12. Shootout order: 5 kicks each + sudden death, early-win detection.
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
# 13. Shot-charge scaling.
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
# 14. Substitution rules.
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
# 15. Cross-constant sanity (values from different files must agree).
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
    check("VAR review (4 s) outlasts a restart pause (3 s) — fine, "
          "because VAR pauses the match clock",
          VAR_REVIEW_DURATION_SECONDS > RESTART_PAUSE_SECONDS)
    check("ball radius (22 cm) is far smaller than the goal line distance",
          BALL_RADIUS_CM < GOAL_X_CM)
    check("ball fallback radius (11 cm) is a real football's radius",
          BALL_RADIUS_FALLBACK_CM == 11.0)


def main():
    print("StreetFootball logic harness — tests/verify_logic.py")
    print(f"Project root: {ROOT}")
    print()
    test_csv_struct_match()
    test_player_data()
    test_national_teams_and_squads()
    test_clubs_and_leagues()
    test_competitions()
    test_legends()
    test_var_decisions()
    test_goal_line()
    test_competitions_engine()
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
