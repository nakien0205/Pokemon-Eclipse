# Pokémon Solarus

Pokémon Solarus is an Unreal Engine project whose current milestone is a
deterministic, data-driven, single-player Pokémon battle. The battle runtime is
implemented primarily in C++, with Unreal assets and Blueprints used for editor
integration and presentation.

## Project

- **Engine:** Unreal Engine 5.8.1, changelist 56057345
- **Authoritative project:** `Game/PokemonSolarus.uproject`
- **Primary language:** C++
- **Target platform:** Windows PC

Current package status and the next approved boundary are recorded in
[`production/session-state/active.md`](production/session-state/active.md).

## Repository map

- `Game/` — Unreal project, C++ source, tests, source data, configuration, and
  content assets.
- `docs/archive/completed-roadmaps/battle-mechanics/` — detailed Battle mechanics packages and completed implementation requirements; consult only when the current task depends on them.
- `docs/architecture/` — current Architecture Decision Records.
- `docs/engineering/unreal/` — project-scoped Unreal Engine 5.8.1 notes.
- `design/` — game-design documents and approved quick specifications.
- `production/` — current state, evidence gates, stories, and QA records.
- `.codex/` — local project workflows, skills, rules, and supporting guidance.

## Before working

Use the smallest relevant context set for the current task:

1. [`AGENTS.md`](AGENTS.md) for repository rules and development-mode behavior.
2. [`production/session-state/active.md`](production/session-state/active.md)
   for the current playable milestone, scope, exclusions, and next action.
3. [`index.md`](index.md) to locate the files and authorities relevant to the
   task.

Do not read the entire repository, all Battle plans, all ADRs, or historical
evidence by default.

Read [`docs/engineering/code-file-organization.md`](docs/engineering/code-file-organization.md) before
planning or changing hand-authored code or automated tests.

Read [`docs/asset-pipeline/external-assets.yaml`](docs/asset-pipeline/external-assets.yaml)
before importing or using third-party assets.

Live source, the active milestone, the worktree, and fresh relevant evidence
override historical status notes.

## Opening the project

Use the pinned Unreal Engine 5.8.1 installation and open:

```text
Game/PokemonSolarus.uproject
```

Do not silently retarget the project to another engine version. Build and test
commands are package-specific; use the validation contract in the active
roadmap package rather than a generic command copied from older evidence.

## Collaboration and ownership

Contributions and pull requests are welcome. Pokémon Solarus uses two-track
democratic governance: qualified contributors and maintainers may decide
player-facing work, while maintainers decide code and other internal work.
I remain responsible for the official project and may intervene for legal,
security, safety, release, or serious stability issues.

Pokémon Solarus is an AI-assisted Unreal Engine fangame. Coding agents may
assist with implementation, but contributors remain responsible for
understanding, reviewing, testing, and having the right to submit their work.

Original Solarus code is offered under the [MIT License](LICENSE) only to the
extent its contributors have the legal right to license it. Pokémon IP,
third-party material, Unreal Engine technology, and other excluded material are
not licensed by this repository.

This is an unofficial fan project and is not affiliated with or endorsed by
Nintendo, The Pokémon Company, Creatures Inc., or GAME FREAK.

Read [CONTRIBUTING.md](CONTRIBUTING.md), [GOVERNANCE.md](GOVERNANCE.md),
[LICENSE](LICENSE), [LEGAL.md](LEGAL.md), and
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) before contributing or
redistributing material.

Some local development assets are intentionally excluded from Git because their
redistribution rights are not established. See
[`docs/asset-pipeline/restricted-assets.md`](docs/asset-pipeline/restricted-assets.md).

- Solarus uses `SPIKE`, `PLAYABLE`, and `PRODUCTION` development modes.
- `PLAYABLE` is the default unless the active project state says otherwise.
- Ordinary playable work follows:
  **Goal -> Decision if needed -> Implement -> Focused Validation -> PIE ->
  Accept or Fix**.
- Future requirements may influence clean extension boundaries but must not
  create present work.
- Do not stage, commit, push, create branches, reset, checkout, or alter Git
  history without explicit task-specific authorization.
- Preserve unrelated dirty and untracked work.
- Player-facing gameplay, art, UI/UX, story, and other surface work follows the
  qualified-contributor decision track described in `GOVERNANCE.md`.
- Code-behind, mechanics, state, input routing, data contracts, adapters,
  validation, and automated tests follow the maintainer decision track unless a
  proposal explicitly assigns a different review group.
