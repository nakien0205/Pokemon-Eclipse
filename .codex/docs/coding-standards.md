# Coding Standards

- All game code must include doc comments on public APIs
- ADRs live in `docs/architecture/adr/`; create one only under the triggers in `workflow-guide.md` → Architecture Decisions
- Gameplay values must be data-driven (external config), never hardcoded
- All public methods must be unit-testable (dependency injection over singletons)
- Commit only when the user asks. Prefer Conventional Commits prefixes (`feat:`, `fix:`, `docs:`, `test:`, `refactor:`, `chore:`)
- **Verification-driven development**: Write tests first when adding gameplay systems.
  For UI changes, verify rendered editor views (never PIE — that is the user's). Compare expected output to actual output
  before marking work complete. Every implementation should have a way to prove it works.

# Design Document Standards

- All design docs use Markdown
- Each mechanic has a dedicated document in `design/gdd/`
- Full system GDDs should cover these sections where relevant (existing GDDs
  use their own structure; do not reformat them):
  1. **Overview** -- one-paragraph summary
  2. **Player Fantasy** -- intended feeling and experience
  3. **Detailed Rules** -- unambiguous mechanics
  4. **Formulas** -- all math defined with variables
  5. **Edge Cases** -- unusual situations handled
  6. **Dependencies** -- other systems listed
  7. **Tuning Knobs** -- configurable values identified
  8. **Acceptance Criteria** -- testable success conditions
- Balance values must link to their source formula or rationale

# Testing Standards

## Test Evidence by Story Type

Work needs appropriate evidence before the user accepts it:

| Story Type | Required Evidence | Location | Gate Level |
|---|---|---|---|
| **Logic** (formulas, AI, state machines) | Automation test — must pass | `Game/Source/PokemonSolarus/Private/Tests/` | BLOCKING |
| **Integration** (multi-system) | Automation test OR owner PIE check | `Private/Tests/` or `production/evidence/` | BLOCKING |
| **Visual/Feel** (animation, VFX, feel) | Editor screenshots + owner PIE sign-off | `production/evidence/` | ADVISORY |
| **UI** (menus, HUD, screens) | Owner PIE walkthrough OR interaction test | `production/evidence/` | ADVISORY |
| **Config/Data** (balance tuning) | Data validation + focused tests | `production/evidence/` | ADVISORY |

## Automated Test Rules

- **Naming**: files `<Area><Feature>Tests.cpp`; test paths `PokemonSolarus.<Area>.<Feature>.<Scenario>`
- **Determinism**: Tests must produce the same result every run — no random seeds, no time-dependent assertions
- **Isolation**: Each test sets up and tears down its own state; tests must not depend on execution order
- **No hardcoded data**: Test fixtures use constant files or factory functions, not inline magic numbers
  (exception: boundary value tests where the exact number IS the point)
- **Independence**: Unit tests do not call external APIs, databases, or file I/O — use dependency injection

## What NOT to Automate

- Visual fidelity (shader output, VFX appearance, animation curves)
- "Feel" qualities (input responsiveness, perceived weight, timing)
- Platform-specific rendering (test on target hardware, not headlessly)
- Full gameplay sessions (covered by playtesting, not automation)

## CI/CD Rules

- Judge Automation by the exported `index.json` counters, not the exit code
- Never disable or skip failing tests to make CI pass — fix the underlying issue
- Unreal CI: headless Automation runner with the `-nullrhi` flag
