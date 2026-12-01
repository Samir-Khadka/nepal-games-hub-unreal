#!/usr/bin/env python3
"""Static checks for the StreetFootball UE 5.8 scaffold (no engine needed).

Runs the checks the GitHub Actions workflow runs:
  1. StreetFootball.uproject parses as JSON, EngineAssociation is 5.8.
  2. All Config/*.ini files parse; DefaultInput.ini action/axis names
     match AStreetFootballPlayerController bindings in BOTH directions.
  3. C++ static checks over every Source/**/*.h and *.cpp:
     - brace / paren balance, with comments and strings stripped
     - #pragma once in every header
     - own header first in every .cpp
     - GENERATED_BODY() after every UCLASS / USTRUCT
     - #includes resolve to a project header or a known UE header
     - banned patterns: ConstructorHelpers, LoadObject, /Game/ paths,
       .uasset / .umap references in code
  4. Targeted regression checks for fixed bugs (ball physics material
     applied in BeginPlay, not the constructor; no fixed 1200 shot).
  5. No .uasset / .umap files anywhere in the tree.
  6. The workflow file itself parses as YAML (PyYAML).

Usage: python3 tests/static_checks.py   (exit code 0 = all checks pass)
"""

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE_DIR = ROOT / "Source" / "StreetFootball"
CONFIG_DIR = ROOT / "Config"

FAILURES = []


def check(name, condition, detail=""):
    status = "PASS" if condition else "FAIL"
    line = f"[{status}] {name}"
    if detail:
        line += f" — {detail}"
    print(line)
    if not condition:
        FAILURES.append(name)
    return condition


# ---------------------------------------------------------------------------
# 1. uproject
# ---------------------------------------------------------------------------
def test_uproject():
    try:
        data = json.loads((ROOT / "StreetFootball.uproject").read_text())
    except Exception as exc:  # noqa: BLE001 - report the parse failure
        check("StreetFootball.uproject parses as JSON", False, str(exc))
        return
    check("StreetFootball.uproject parses as JSON", True)
    check("EngineAssociation is 5.8",
          data.get("EngineAssociation") == "5.8",
          f"got {data.get('EngineAssociation')}")
    check("uproject declares the StreetFootball module",
          any(m.get("Name") == "StreetFootball" for m in data.get("Modules", [])))


# ---------------------------------------------------------------------------
# 2. INI files + input cross-check
# ---------------------------------------------------------------------------
def parse_ini(path):
    """Minimal UE .ini reader: sections, key=value lines, duplicates kept.
    Raises ValueError on a malformed line."""
    sections = {}
    current = None
    for lineno, raw in enumerate(path.read_text().splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith(";") or line.startswith("#"):
            continue
        if line.startswith("[") and line.endswith("]"):
            current = line[1:-1]
            sections.setdefault(current, [])
            continue
        if "=" not in line or current is None:
            raise ValueError(f"{path}:{lineno}: malformed line: {raw!r}")
        key, value = line.split("=", 1)
        sections[current].append((key.strip(), value.strip()))
    return sections


def test_ini_and_inputs():
    for ini_name in ("DefaultEngine.ini", "DefaultGame.ini", "DefaultInput.ini"):
        try:
            parse_ini(CONFIG_DIR / ini_name)
            check(f"Config/{ini_name} parses", True)
        except ValueError as exc:
            check(f"Config/{ini_name} parses", False, str(exc))

    ini = parse_ini(CONFIG_DIR / "DefaultInput.ini")
    mappings = ini.get("/Script/Engine.InputSettings", [])
    ini_actions = set()
    ini_axes = set()
    for key, value in mappings:
        if key == "+ActionMappings":
            m = re.search(r'ActionName="([^"]+)"', value)
            if m:
                ini_actions.add(m.group(1))
        elif key == "+AxisMappings":
            m = re.search(r'AxisName="([^"]+)"', value)
            if m:
                ini_axes.add(m.group(1))
    check("DefaultInput.ini defines actions", bool(ini_actions), sorted(ini_actions))
    check("DefaultInput.ini defines axes", bool(ini_axes), sorted(ini_axes))

    cpp = (SOURCE_DIR / "StreetFootballPlayerController.cpp").read_text()
    bound_actions = set(re.findall(r'BindAction\(TEXT\("([^"]+)"\)', cpp))
    bound_axes = set(re.findall(r'BindAxis\(TEXT\("([^"]+)"\)', cpp))
    check("every ini action is bound in the controller",
          ini_actions <= bound_actions,
          f"unbound in C++: {sorted(ini_actions - bound_actions)}")
    check("every bound action exists in the ini",
          bound_actions <= ini_actions,
          f"missing from ini: {sorted(bound_actions - ini_actions)}")
    check("every ini axis is bound in the controller",
          ini_axes <= bound_axes,
          f"unbound in C++: {sorted(ini_axes - bound_axes)}")
    check("every bound axis exists in the ini",
          bound_axes <= ini_axes,
          f"missing from ini: {sorted(bound_axes - ini_axes)}")


# ---------------------------------------------------------------------------
# 3. C++ static checks
# ---------------------------------------------------------------------------
def strip_comments_and_strings(code):
    """Remove // and /* */ comments and "..." / '...' literals so brace
    counting and banned-pattern greps only see real code."""
    out = []
    i = 0
    n = len(code)
    while i < n:
        two = code[i:i + 2]
        if two == "//":
            end = code.find("\n", i)
            i = n if end == -1 else end
        elif two == "/*":
            end = code.find("*/", i + 2)
            i = n if end == -1 else end + 2
        elif code[i] == '"':
            i += 1
            while i < n and code[i] != '"':
                if code[i] == "\\":
                    i += 1
                i += 1
            i += 1
        elif code[i] == "'":
            i += 1
            while i < n and code[i] != "'":
                if code[i] == "\\":
                    i += 1
                i += 1
            i += 1
        else:
            out.append(code[i])
            i += 1
    return "".join(out)


# Quoted #includes that are real UE headers (not project files).
UE_INCLUDE_PREFIXES = (
    "CoreMinimal.h", "Modules/", "GameFramework/", "Engine/",
    "Components/", "Camera/", "AIController.h", "NavigationSystem.h",
    "Kismet/", "AIModule/", "InputCore/", "EnhancedInput/", "UMG/",
    "Slate/", "UObject/", "Containers/", "Math/", "Templates/",
    "Delegates/", "HAL/", "Misc/", "Internationalization/",
    "GameplayTasks/", "PhysicsEngine/", "Animation/", "Net/",
)
BANNED_PATTERNS = ("ConstructorHelpers", "LoadObject", "/Game/", ".uasset", ".umap")


def test_cpp_files():
    headers = sorted(SOURCE_DIR.glob("*.h"))
    sources = sorted(SOURCE_DIR.glob("*.cpp"))
    check("source files found", bool(headers) and bool(sources),
          f"{len(headers)} headers, {len(sources)} sources")

    project_headers = {h.name for h in headers}
    for path in headers + sources:
        rel = path.relative_to(ROOT)
        text = path.read_text()
        stripped = strip_comments_and_strings(text)

        # Brace / paren balance on real code only.
        depth_brace = depth_paren = 0
        balanced = True
        for ch in stripped:
            if ch == "{":
                depth_brace += 1
            elif ch == "}":
                depth_brace -= 1
            elif ch == "(":
                depth_paren += 1
            elif ch == ")":
                depth_paren -= 1
            if depth_brace < 0 or depth_paren < 0:
                balanced = False
                break
        check(f"{rel}: braces/parens balance",
              balanced and depth_brace == 0 and depth_paren == 0,
              f"brace depth {depth_brace}, paren depth {depth_paren}")

        # #pragma once in every header.
        if path.suffix == ".h":
            check(f"{rel}: #pragma once",
                  "#pragma once" in text)

        # Own header first in every .cpp.
        if path.suffix == ".cpp":
            includes = re.findall(r'#include\s+"([^"]+)"', text)
            own = path.with_suffix(".h").name
            check(f"{rel}: own header first",
                  bool(includes) and includes[0] == own,
                  f"first include: {includes[0] if includes else 'none'}")

        # GENERATED_BODY after every UCLASS / USTRUCT.
        lines = text.splitlines()
        for idx, line in enumerate(lines):
            if re.search(r"\bUCLASS\s*\(|USTRUCT\s*\(", line):
                window = "\n".join(lines[idx:idx + 6])
                check(f"{rel}:{idx + 1}: GENERATED_BODY() after "
                      f"{'UCLASS' if 'UCLASS' in line else 'USTRUCT'}",
                      "GENERATED_BODY()" in window)

        # Includes resolve to a project header or a known UE header.
        for inc in re.findall(r'#include\s+"([^"]+)"', text):
            ok = inc in project_headers or inc.endswith(".generated.h") \
                or inc.startswith(UE_INCLUDE_PREFIXES)
            check(f"{rel}: include \"{inc}\" resolves", ok)

        # Banned patterns in real code only (comments/strings stripped).
        for pattern in BANNED_PATTERNS:
            check(f"{rel}: no {pattern} in code", pattern not in stripped)


# ---------------------------------------------------------------------------
# 4. Targeted regression checks for the bugs fixed in this pass.
# ---------------------------------------------------------------------------
def test_regressions():
    ball_cpp = (SOURCE_DIR / "BallActor.cpp").read_text()
    begin_play_at = ball_cpp.find("ABallActor::BeginPlay")
    physmat_at = ball_cpp.find("SetPhysMaterialOverride")
    check("BallActor: physics material applied in BeginPlay, not the constructor",
          begin_play_at != -1 and physmat_at > begin_play_at,
          "SetPhysMaterialOverride must come after BeginPlay's definition")

    pc_cpp = (SOURCE_DIR / "StreetFootballPlayerController.cpp").read_text()
    check("PlayerController: fixed 1200.0f shot power is gone",
          "1200.0f" not in pc_cpp)
    check("PlayerController: Tick override accumulates the shot charge",
          "void AStreetFootballPlayerController::Tick" in pc_cpp
          and "ShootChargeTime + DeltaTime" in pc_cpp)
    check("PlayerController: shot power scales with charge (600 + 1800 * fraction)",
          "ShotChargeMinPower + (ShotChargeMaxPower - ShotChargeMinPower)" in pc_cpp)
    check("PlayerController: WideView action is bound",
          'BindAction(TEXT("WideView")' in pc_cpp)
    check("PlayerController: GetShotChargeFraction exists for the HUD",
          "GetShotChargeFraction" in pc_cpp)


# ---------------------------------------------------------------------------
# 5. No binary editor assets fabricated.
# ---------------------------------------------------------------------------
def test_no_binary_assets():
    bad = [str(p.relative_to(ROOT)) for p in ROOT.rglob("*")
           if p.suffix.lower() in (".uasset", ".umap") and ".git" not in p.parts]
    check("no .uasset / .umap files in the tree", not bad, f"found: {bad[:5]}")


# ---------------------------------------------------------------------------
# 6. Workflow YAML parses.
# ---------------------------------------------------------------------------
def test_workflow_yaml():
    workflow = ROOT / ".github" / "workflows" / "scaffold-check.yml"
    if not workflow.exists():
        check("workflow file exists", False, str(workflow))
        return
    try:
        import yaml
    except ImportError:
        check("workflow YAML parses (PyYAML not installed — skipped)", True,
              "PyYAML unavailable here; CI installs it")
        return
    try:
        data = yaml.safe_load(workflow.read_text())
    except Exception as exc:  # noqa: BLE001 - report the parse failure
        check("workflow YAML parses", False, str(exc))
        return
    check("workflow YAML parses", isinstance(data, dict))
    text = workflow.read_text()
    check("workflow runs tests/verify_logic.py", "tests/verify_logic.py" in text)
    check("workflow runs tests/static_checks.py", "tests/static_checks.py" in text)


def main():
    print("StreetFootball static checks — tests/static_checks.py")
    print(f"Project root: {ROOT}")
    print()
    test_uproject()
    test_ini_and_inputs()
    test_cpp_files()
    test_regressions()
    test_no_binary_assets()
    test_workflow_yaml()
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
